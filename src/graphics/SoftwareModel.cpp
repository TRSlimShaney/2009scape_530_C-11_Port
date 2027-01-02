#include "graphics/SoftwareModel.h"

#include "client/Client.h"
#include "config/Preferences.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Arrays.h"
#include "core/ColorUtils.h"
#include "core/MathUtils.h"
#include "graphics/Rasteriser.h"
#include "graphics/SceneTaker.h"
#include "graphics/RawModel.h"
#include "graphics/Textures.h"
#include "graphics/ModelPicks.h"
#include "graphics/VertexLoops.h"

namespace rt4 {

struct SoftwareModel::CopyTarget {
    Ref<SoftwareModel> model = makeRef<SoftwareModel>();
    Array<int8_t> alpha;
    Array<int16_t> colors;
    Array<int> colorA, colorB, colorC;
};

namespace {

enum : int { NEAR_DEPTH = 50, MAX_DEPTHS = 1600 };

// Where the model that is being drawn has its vertices
struct DrawnVertex {
    int x, y, z;           // seen from the camera
    int screenX, screenY;  // if z >= NEAR_DEPTH
    int depth;             // from the middle of the model
    int distance;          // Rasteriser::Point::depth
};

// Its triangles that can be seen, from back to front
struct DrawnTriangle {
    int triangle;
    int depth;
};

// For sorting them: with a list for each depth
struct Depths {
    int first[MAX_DEPTHS], last[MAX_DEPTHS];
    std::vector<int> next;  // by the triangle
};
enum : int { LOW_GROUPS = 10, GROUPS = 12 };  // of triangles, by priority

} // namespace

struct SoftwareModelWork::Hidden {
    std::vector<DrawnVertex> vertices;
    bool clips;  // whether vertices can be behind the camera
    bool isInside = false;  // all of it is on the picture
    std::vector<DrawnTriangle> triangles;
    Depths depths;
    UniqueArray<int> keys, values;
    std::vector<int> groups[LOW_GROUPS];
    std::vector<DrawnTriangle> between;
    std::vector<int> lights;  // on the vertices of the one that is being made
    SoftwareModel::CopyTarget locCopy, entityCopy, animationCopy;
};

namespace {

typedef SoftwareModelWork::Hidden Hidden;

void makeRoom(Hidden& my, int vertexCount, int triangleCount) {
    if ((int)my.vertices.size() < vertexCount) my.vertices.resize(vertexCount + 100);
    if ((int)my.depths.next.size() < triangleCount) my.depths.next.resize(triangleCount + 100);
}

} // namespace

SoftwareModelWork::SoftwareModelWork() : hidden(new Hidden()) {}
SoftwareModelWork::~SoftwareModelWork() = default;

SoftwareModel::SoftwareModel(Client& client, RawModel& raw, int ambient, int contrast, int lightX, int lightY, int lightZ) : Model(false) {
    raw.calculateNormals();
    if (raw.vertexBones) boneVertices = BoneGroups(raw.vertexBones, raw.vertexCount);
    if (raw.triangleBones) boneTriangles = BoneGroups(raw.triangleBones, raw.triangleCount);
    vertexCount = raw.vertexCount;
    triangleCount = raw.triangleCount;
    vertexX = raw.vertexX;
    vertexY = raw.vertexY;
    vertexZ = raw.vertexZ;
    vertexSources = raw.vertexSources;
    triangleSources = raw.triangleSources;
    triangleA_ = raw.triangleA;
    triangleB_ = raw.triangleB;
    triangleC_ = raw.triangleC;
    triangleAlpha = raw.triangleAlpha;
    triangleColors = raw.triangleColors;
    priorities_ = raw.trianglePriorities;
    priority_ = raw.priority;

    if (raw.triangleTextures) {
        triangleTextures = Array<int16_t>(triangleCount);
        for (int i = 0; i < triangleCount; i++) {
            const int16_t texture = raw.triangleTextures[i];
            triangleTextures[i] = texture != -1 && client.rasteriser.textures->info(texture).repeating ? texture : (int16_t)-1;
        }
    }
    if (raw.mappings && raw.triangleMappings) {
        // Only the planes that are used
        std::vector<int> newNumbers(raw.mappings.length(), -1);
        for (int i = 0; i < triangleCount; i++) {
            if (raw.triangleMappings[i] != -1) newNumbers[raw.triangleMappings[i] & 0xFF] = 0;
        }
        int count = 0;
        for (int i = 0; i < raw.mappings.length(); i++) {
            if (raw.mappings[i].type != TextureMapping::FLAT) newNumbers[i] = -1;
            else if (newNumbers[i] == 0) newNumbers[i] = count++;
        }
        planes_ = Array<TexturePlane>(count);
        for (int i = 0; i < raw.mappings.length(); i++) {
            const TextureMapping& mapping = raw.mappings[i];
            if (newNumbers[i] != -1) planes_[newNumbers[i]] = {mapping.p & 0xFFFF, mapping.m & 0xFFFF, mapping.n & 0xFFFF};
        }
        trianglePlanes_ = Array<int8_t>(triangleCount);
        for (int i = 0; i < triangleCount; i++) {
            const int8_t old = raw.triangleMappings[i];
            trianglePlanes_[i] = old == -1 ? (int8_t)-1 : (int8_t)newNumbers[old & 0xFF];
            if (old != -1 && trianglePlanes_[i] == -1 && triangleTextures) triangleTextures[i] = -1;
        }
    }

    const int length = wholeRoot(lightX * lightX + lightY * lightY + lightZ * lightZ);
    const int strength = contrast * length >> 8;
    const Array<Normal>& normals = raw.mergedNormals ? raw.mergedNormals : raw.vertexNormals;
    const auto lightOn = [&](const Normal& normal, int divisor) {
        return ambient + divide(lightX * normal.x + lightY * normal.y + lightZ * normal.z, divisor);
    };
    // Most vertices are corners of several triangles
    const int NOT_YET = INT32_MIN;
    std::vector<int>& lights = client.softwareModelWork.hidden->lights;
    lights.assign((size_t)normals.length(), NOT_YET);
    const auto lightAt = [&](int vertex) {
        int& light = lights[(size_t)vertex];
        if (light == NOT_YET) light = lightOn(normals[vertex], strength * normals[vertex].faces);
        return light;
    };
    colorA_ = Array<int>(triangleCount);
    colorB_ = Array<int>(triangleCount);
    colorC_ = Array<int>(triangleCount);
    for (int i = 0; i < triangleCount; i++) {
        int type = raw.triangleTypes ? raw.triangleTypes[i] : RawModel::SMOOTH;
        const int8_t alpha = raw.triangleAlpha ? raw.triangleAlpha[i] : (int8_t)0;
        if (alpha == -2) type = RawModel::BLACK;
        if (alpha == -1) type = RawModel::HIDDEN;
        const bool textured = triangleTextures && triangleTextures[i] != -1;
        const int hsl = raw.triangleColors[i] & 0xFFFF;
        const auto shade = [&](int light) {
            if (textured) return colors::clampLightness(light);
            const int high = light << 17;
            return high | colors::shade(hsl, high >> 17);
        };
        if (type == RawModel::SMOOTH) {
            colorA_[i] = shade(lightAt(triangleA_[i]));
            colorB_[i] = shade(lightAt(triangleB_[i]));
            colorC_[i] = shade(lightAt(triangleC_[i]));
        } else if (type == RawModel::FLAT) {
            colorA_[i] = shade(lightOn(raw.triangleNormals[i], strength + strength / 2));
            colorC_[i] = FLAT;
        } else if (type == RawModel::BLACK && !textured) {
            colorA_[i] = 128;
            colorC_[i] = FLAT;
        } else {
            colorC_[i] = HIDDEN;
        }
    }
}

Ref<SoftwareModel> SoftwareModel::joinedWith(const Ref<Model>& other) const {
    const Ref<SoftwareModel> second = castRef<SoftwareModel>(other);
    needUnpacked();
    second->needUnpacked();
    needColors();
    second->needColors();
    const SoftwareModel* const parts[] = {this, second.get()};
    const Ref<SoftwareModel> joined = makeRef<SoftwareModel>();
    SoftwareModel& all = *joined;
    all.isForOnePicture_ = true;
    bool priorities = false, alpha = false, textures = false, planes = false;
    int planeCount = 0;
    all.priority_ = -1;
    for (const SoftwareModel* part : parts) {
        all.vertexCount += part->vertexCount;
        all.triangleCount += part->triangleCount;
        planeCount += part->planes_ ? part->planes_.length() : 0;
        if (part->priorities_) {
            priorities = true;
        } else {
            if (all.priority_ == -1) all.priority_ = part->priority_;
            if (all.priority_ != part->priority_) priorities = true;
        }
        alpha |= (bool)part->triangleAlpha;
        textures |= (bool)part->triangleTextures;
        planes |= (bool)part->trianglePlanes_;
    }
    all.vertexX = Array<int>(all.vertexCount);
    all.vertexY = Array<int>(all.vertexCount);
    all.vertexZ = Array<int>(all.vertexCount);
    all.triangleA_ = Array<uint16_t>(all.triangleCount);
    all.triangleB_ = Array<uint16_t>(all.triangleCount);
    all.triangleC_ = Array<uint16_t>(all.triangleCount);
    all.colorA_ = Array<int>(all.triangleCount);
    all.colorB_ = Array<int>(all.triangleCount);
    all.colorC_ = Array<int>(all.triangleCount);
    all.triangleColors = Array<int16_t>(all.triangleCount);
    if (priorities) all.priorities_ = Array<int8_t>(all.triangleCount);
    if (alpha) all.triangleAlpha = Array<int8_t>(all.triangleCount);
    if (textures) all.triangleTextures = Array<int16_t>(all.triangleCount);
    if (planes) all.trianglePlanes_ = Array<int8_t>(all.triangleCount);
    if (planeCount > 0) all.planes_ = Array<TexturePlane>(planeCount);
    int vertices = 0, triangles = 0;
    planeCount = 0;
    for (const SoftwareModel* part : parts) {
        const int count = part->triangleCount;
        part->needVertices();
        copyElements(part->vertexX, 0, all.vertexX, vertices, part->vertexCount);
        copyElements(part->vertexY, 0, all.vertexY, vertices, part->vertexCount);
        copyElements(part->vertexZ, 0, all.vertexZ, vertices, part->vertexCount);
        copyElements(part->colorA_, 0, all.colorA_, triangles, count);
        copyElements(part->colorB_, 0, all.colorB_, triangles, count);
        copyElements(part->colorC_, 0, all.colorC_, triangles, count);
        copyElements(part->triangleColors, 0, all.triangleColors, triangles, count);
        if (part->triangleAlpha) copyElements(part->triangleAlpha, 0, all.triangleAlpha, triangles, count);
        for (int i = 0; i < count; i++) {
            const int to = triangles + i;
            all.triangleA_[to] = (uint16_t)(part->triangleA_[i] + vertices);
            all.triangleB_[to] = (uint16_t)(part->triangleB_[i] + vertices);
            all.triangleC_[to] = (uint16_t)(part->triangleC_[i] + vertices);
            if (priorities) all.priorities_[to] = part->priorities_ ? part->priorities_[i] : part->priority_;
            if (textures) all.triangleTextures[to] = part->triangleTextures ? part->triangleTextures[i] : (int16_t)-1;
            if (planes) {
                const bool own = !part->trianglePlanes_ || part->trianglePlanes_[i] == -1;
                all.trianglePlanes_[to] = own ? (int8_t)-1 : (int8_t)(part->trianglePlanes_[i] + planeCount);
            }
        }
        for (int i = 0; part->planes_ && i < part->planes_.length(); i++) {
            const TexturePlane& plane = part->planes_[i];
            all.planes_[planeCount++] = {plane.p + vertices, plane.m + vertices, plane.n + vertices};
        }
        vertices += part->vertexCount;
        triangles += count;
    }
    return joined;
}

void SoftwareModel::needUnpacked() const {
    if (isPacked()) throw StateError("a packed model");
}

void SoftwareModel::pack(Packing& packing) {
    needVertices();
    if (isPacked() || vertexCount == 0 || boneVertices || boneTriangles) return;
    for (const Array<int>& places : {vertexX, vertexY, vertexZ})
        for (int i = 0; i < vertexCount; i++)
            if (places[i] != (int16_t)places[i]) return;
    bounds();
    Array<int16_t>& vertices = packing.vertices[{{vertexX.data(), vertexY.data(), vertexZ.data()}}];
    if (!vertices) {
        vertices = Array<int16_t>(vertexCount * 3);
        for (int i = 0; i < vertexCount; i++) {
            vertices[i * 3] = (int16_t)vertexX[i];
            vertices[i * 3 + 1] = (int16_t)vertexY[i];
            vertices[i * 3 + 2] = (int16_t)vertexZ[i];
        }
    }
    Array<uint16_t>& colors = packing.colors[{{colorA_.data(), colorB_.data(), colorC_.data()}}];
    if (!colors) {
        const int kinds = triangleCount * 3;
        bool isSmooth = true;
        for (int i = 0; i < triangleCount; i++) isSmooth &= colorC_[i] != FLAT && colorC_[i] != HIDDEN;
        colors = Array<uint16_t>(isSmooth ? kinds : kinds + (triangleCount + 7) / 8);
        for (int i = 0; i < triangleCount; i++) {
            colors[i * 3] = (uint16_t)colorA_[i];
            colors[i * 3 + 1] = (uint16_t)colorB_[i];
            colors[i * 3 + 2] = (uint16_t)colorC_[i];
            if (colorC_[i] == FLAT || colorC_[i] == HIDDEN) colors[kinds + i / 8] |= (uint16_t)(-colorC_[i] << i % 8 * 2);
        }
    }
    packedVertices_ = vertices;
    packedColors_ = colors;
    vertexX = vertexY = vertexZ = nullptr;
    colorA_ = colorB_ = colorC_ = nullptr;
    triangleColors = vertexSources = triangleSources = nullptr;
}

// The three corners of a triangle at a vertex have the same light, so that it is kept once.
void SoftwareModel::packToMove() {
    needVertices();
    if (isPacked() || vertexCount == 0) return;
    for (const Array<int>& places : {vertexX, vertexY, vertexZ})
        for (int i = 0; i < vertexCount; i++)
            if (places[i] != (int16_t)places[i]) return;
    const auto hasTexture = [this](int i) { return triangleTextures && triangleTextures[i] != -1; };
    bool isTextured = false, isSmooth = true;
    for (int i = 0; i < triangleCount; i++) {
        isTextured |= hasTexture(i);
        isSmooth &= colorC_[i] != FLAT && colorC_[i] != HIDDEN;
    }
    const Ref<PackedToMove> packed = makeRef<PackedToMove>();
    packed->vertices = Array<uint64_t>(vertexCount);
    vertexloops::pack(vertexX.data(), vertexY.data(), vertexZ.data(), vertexCount, packed->vertices.data());
    packed->lights = Array<int16_t>(vertexCount);
    if (!isSmooth) packed->flats = Array<int16_t>(triangleCount);
    // The light with a texture has been limited, so the other comes later
    for (const bool textured : {true, false}) {
        for (int i = 0; i < triangleCount; i++) {
            if (hasTexture(i) != textured) continue;
            const auto lightOf = [textured](int color) { return (int16_t)(textured ? color : color >> 17); };
            if (colorC_[i] == HIDDEN) {
                packed->flats[i] = PackedToMove::NOTHING;
            } else if (colorC_[i] == FLAT) {
                packed->flats[i] = !textured && colorA_[i] == 128 ? +PackedToMove::BLACK : lightOf(colorA_[i]);
            } else {
                if (packed->flats) packed->flats[i] = PackedToMove::OF_VERTICES;
                packed->lights[triangleA_[i]] = lightOf(colorA_[i]);
                packed->lights[triangleB_[i]] = lightOf(colorB_[i]);
                packed->lights[triangleC_[i]] = lightOf(colorC_[i]);
            }
        }
    }
    packedToMove_ = packed;
    std::vector<int> a(triangleCount), b(triangleCount), c(triangleCount);
    unpackColors(*packedToMove_, a.data(), b.data(), c.data());
    for (int i = 0; i < triangleCount; i++) {
        const bool isSame = c[i] == colorC_[i] && (c[i] == HIDDEN || (a[i] == colorA_[i] && (c[i] == FLAT || b[i] == colorB_[i])));
        if (isSame) continue;
        packedToMove_ = nullptr;  // it was lit in another way
        return;
    }
    vertexX = vertexY = vertexZ = nullptr;
    colorA_ = colorB_ = colorC_ = nullptr;
    if (isTextured) return;
    triangleTextures = nullptr;
    trianglePlanes_ = nullptr;
    planes_ = nullptr;
}

void SoftwareModel::unpackVertices(int* x, int* y, int* z) const { vertexloops::unpack(packedToMove_->vertices.data(), vertexCount, x, y, z); }

void SoftwareModel::unpackColors(const PackedToMove& from, int* a, int* b, int* c) const {
    const int16_t* const lights = from.lights.data();
    const int16_t* const flats = from.flats.data();
    for (int i = 0; i < triangleCount; i++) {
        const bool textured = triangleTextures && triangleTextures[i] != -1;
        const int hsl = triangleColors[i] & 0xFFFF;
        const auto shade = [=](int light) { return textured ? colors::clampLightness(light) : light * (1 << 17) | colors::shade(hsl, light); };
        const int flat = flats != nullptr ? flats[i] : +PackedToMove::OF_VERTICES;
        if (flat == PackedToMove::OF_VERTICES) {
            a[i] = shade(lights[triangleA_[i]]);
            b[i] = shade(lights[triangleB_[i]]);
            c[i] = shade(lights[triangleC_[i]]);
        } else {
            a[i] = flat == PackedToMove::NOTHING ? 0 : flat == PackedToMove::BLACK ? 128 : shade(flat);
            b[i] = 0;
            c[i] = flat == PackedToMove::NOTHING ? HIDDEN : FLAT;
        }
    }
}

Ref<SoftwareModel> SoftwareModel::unpacked() const {
    const Ref<SoftwareModel> copy = makeRef<SoftwareModel>(*this);
    if (!isPacked()) return copy;
    SoftwareModel& it = *copy;
    if (packedToMove_) {
        for (Array<int>* const places : {&it.vertexX, &it.vertexY, &it.vertexZ}) *places = Array<int>(vertexCount);
        for (Array<int>* const colors : {&it.colorA_, &it.colorB_, &it.colorC_}) *colors = Array<int>(triangleCount);
        unpackVertices(it.vertexX.data(), it.vertexY.data(), it.vertexZ.data());
        unpackColors(*packedToMove_, it.colorA_.data(), it.colorB_.data(), it.colorC_.data());
        it.packedToMove_ = nullptr;
        return copy;
    }
    it.vertexX = Array<int>(vertexCount);
    it.vertexY = Array<int>(vertexCount);
    it.vertexZ = Array<int>(vertexCount);
    for (int i = 0; i < vertexCount; i++) {
        it.vertexX[i] = packedVertices_[i * 3];
        it.vertexY[i] = packedVertices_[i * 3 + 1];
        it.vertexZ[i] = packedVertices_[i * 3 + 2];
    }
    it.colorA_ = Array<int>(triangleCount);
    it.colorB_ = Array<int>(triangleCount);
    it.colorC_ = Array<int>(triangleCount);
    it.triangleColors = Array<int16_t>(triangleCount);
    for (int i = 0; i < triangleCount; i++) {
        const int kind = kindOf(i);
        it.colorA_[i] = packedColors_[i * 3];
        it.colorB_[i] = packedColors_[i * 3 + 1];
        it.colorC_[i] = kind == FLAT || kind == HIDDEN ? kind : packedColors_[i * 3 + 2];
    }
    it.packedVertices_ = nullptr;
    it.packedColors_ = nullptr;
    return copy;
}

// Of the copy itself: works out the colors that it was made without.
void SoftwareModel::needColors() const {
    if (lateColors_ == nullptr) return;
    SoftwareModel& it = const_cast<SoftwareModel&>(*this);
    for (Array<int>* const colors : {&it.colorA_, &it.colorB_, &it.colorC_}) *colors = Array<int>(triangleCount);
    unpackColors(*lateColors_, it.colorA_.data(), it.colorB_.data(), it.colorC_.data());
    it.lateColors_ = nullptr;
}

Ref<Model> SoftwareModel::copyTo(CopyTarget& target, bool shareAlpha, bool shareColors, bool toShow) const {
    needColors();
    needVertices();
    if (!packedToMove_) needUnpacked();
    SoftwareModel& copy = *target.model;
    if (!copy.vertexX || copy.vertexX.length() < vertexCount) {
        copy.vertexX = Array<int>(vertexCount + 100);
        copy.vertexY = Array<int>(vertexCount + 100);
        copy.vertexZ = Array<int>(vertexCount + 100);
    }
    copy.vertexCount = vertexCount;
    copy.triangleCount = triangleCount;
    copy.isPackedToShow_ = packedToMove_ && toShow;
    if (copy.isPackedToShow_) {
        if (!copy.packedToShow_ || copy.packedToShow_.length() < vertexCount) copy.packedToShow_ = Array<uint64_t>(vertexCount + 100);
        copyElements(packedToMove_->vertices, 0, copy.packedToShow_, 0, vertexCount);
    } else if (packedToMove_) {
        unpackVertices(copy.vertexX.data(), copy.vertexY.data(), copy.vertexZ.data());
    } else {
        copyElements(vertexX, 0, copy.vertexX, 0, vertexCount);
        copyElements(vertexY, 0, copy.vertexY, 0, vertexCount);
        copyElements(vertexZ, 0, copy.vertexZ, 0, vertexCount);
    }
    if (shareAlpha) {
        copy.triangleAlpha = triangleAlpha;
    } else {
        if (!target.alpha || target.alpha.length() < triangleCount) target.alpha = Array<int8_t>(triangleCount + 100);
        copy.triangleAlpha = target.alpha;
        if (triangleAlpha) copyElements(triangleAlpha, 0, copy.triangleAlpha, 0, triangleCount);
        else fillSpan(copy.triangleAlpha, 0, triangleCount, (int8_t)0);
    }
    copy.lateColors_ = nullptr;
    if (shareColors && packedToMove_ && toShow) {
        copy.triangleColors = triangleColors;
        copy.colorA_ = copy.colorB_ = copy.colorC_ = nullptr;
        copy.lateColors_ = packedToMove_;
    } else if (shareColors && !packedToMove_) {
        copy.triangleColors = triangleColors;
        copy.colorA_ = colorA_;
        copy.colorB_ = colorB_;
        copy.colorC_ = colorC_;
    } else {
        if (!target.colors || target.colors.length() < triangleCount) {
            target.colors = Array<int16_t>(triangleCount + 100);
            target.colorA = Array<int>(triangleCount + 100);
            target.colorB = Array<int>(triangleCount + 100);
            target.colorC = Array<int>(triangleCount + 100);
        }
        copy.triangleColors = target.colors;
        copy.colorA_ = target.colorA;
        copy.colorB_ = target.colorB;
        copy.colorC_ = target.colorC;
        copyElements(triangleColors, 0, copy.triangleColors, 0, triangleCount);
        if (packedToMove_) {
            unpackColors(*packedToMove_, copy.colorA_.data(), copy.colorB_.data(), copy.colorC_.data());
        } else {
            copyElements(colorA_, 0, copy.colorA_, 0, triangleCount);
            copyElements(colorB_, 0, copy.colorB_, 0, triangleCount);
            copyElements(colorC_, 0, copy.colorC_, 0, triangleCount);
        }
    }
    copy.triangleA_ = triangleA_;
    copy.triangleB_ = triangleB_;
    copy.triangleC_ = triangleC_;
    copy.priorities_ = priorities_;
    copy.priority_ = priority_;
    copy.triangleTextures = triangleTextures;
    copy.trianglePlanes_ = trianglePlanes_;
    copy.planes_ = planes_;
    copy.boneVertices = boneVertices;
    copy.boneTriangles = boneTriangles;
    copy.vertexSources = vertexSources;
    copy.triangleSources = triangleSources;
    copy.pickable = pickable;
    copy.verticesChanged();
    return target.model;
}

Ref<Model> SoftwareModel::copyForLoc(Client& client, bool shareAlpha, bool shareColors, bool) {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    return copyTo(my.locCopy, shareAlpha, shareColors, client.rasteriser.takesModels());
}

Ref<Model> SoftwareModel::copyForEntity(Client& client, bool shareAlpha, bool shareColors, bool) {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    return copyTo(my.entityCopy, shareAlpha, shareColors, client.rasteriser.takesModels());
}

Ref<Model> SoftwareModel::copyForAnimation(Client& client, bool shareAlpha, bool shareColors, bool) {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    return copyTo(my.animationCopy, shareAlpha, shareColors, client.rasteriser.takesModels());
}

Ref<SoftwareModel> SoftwareModel::onTerrain(int skew, int amount, const HeightMap& heights, const HeightMap* above, int x, int y, int z, bool mayChange) {
    needUnpacked();
    needColors();
    needVertices();
    if (!isOnSlope(skew, bounds(), heights, above, x, y, z)) return Ref<SoftwareModel>(this);
    const Bounds box = bounds();
    const Array<int> fromY = vertexY;
    const Ref<SoftwareModel> result = mayChange ? Ref<SoftwareModel>(this) : makeRef<SoftwareModel>(*this);
    if (skew == hillskew::TILT) {
        if (!mayChange) {
            result->vertexX = vertexX.clone();
            result->vertexY = vertexY.clone();
            result->vertexZ = vertexZ.clone();
        }
        result->tiltToTerrain(heights, x, y, z, (amount & 0xFF) * 4, (amount >> 8 & 0xFF) * 4);
    } else {
        if (!mayChange) result->vertexY = Array<int>(vertexCount);
        result->skewToTerrain(skew, amount, box, fromY, heights, above, x, y, z);
    }
    return result;
}

// Colours that an animation changed get their light back.
void SoftwareModel::finishAnimation() {
    Model::finishAnimation();
    if (!shadesOutdated_) return;
    shadesOutdated_ = false;
    for (int i = 0; i < triangleCount; i++) {
        if ((triangleTextures && triangleTextures[i] != -1) || colorC_[i] == HIDDEN) continue;
        const int hsl = triangleColors[i] & 0xFFFF;
        const auto shadeAgain = [hsl](int& color) {
            const int light = color >> 17;
            color = light << 17 | colors::shade(hsl, light);
        };
        shadeAgain(colorA_[i]);
        if (colorC_[i] == FLAT) continue;
        shadeAgain(colorB_[i]);
        shadeAgain(colorC_[i]);
    }
}

// Where its vertices are on the picture
bool SoftwareModel::project(Client& client, const View& view) const {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    needVertices();
    makeRoom(my, vertexCount, triangleCount);
    const int centerX = client.rasteriser.centerX, centerY = client.rasteriser.centerY;
    DrawnVertex* const vertices = my.vertices.data();
    bool anyBehind = false;
    int left = 0, right = 0, top = 0, bottom = 0;  // of the picture, with what is outside
    const int16_t* const packed = packedVertices_.data();
    const bool usesDepth = client.rasteriser.usesDepth;
    for (int i = 0; i < vertexCount; i++) {
        DrawnVertex& vertex = vertices[i];
        if (packed != nullptr) {
            vertex.x = packed[i * 3];
            vertex.y = packed[i * 3 + 1];
            vertex.z = packed[i * 3 + 2];
        } else {
            vertex.x = vertexX[i];
            vertex.y = vertexY[i];
            vertex.z = vertexZ[i];
        }
        if (usesDepth) vertex.distance = std::min(std::max((int)(view.distance(vertex.x, vertex.y, vertex.z) * 16), 0), 65535);
        view.apply(vertex.x, vertex.y, vertex.z);
        vertex.depth = vertex.z - view.depth;
        if (vertex.z >= NEAR_DEPTH) {
            vertex.screenX = centerX + (vertex.x << 9) / vertex.z;
            vertex.screenY = centerY + (vertex.y << 9) / vertex.z;
            left = std::min(left, vertex.screenX);
            right = std::max(right, vertex.screenX);
            top = std::min(top, vertex.screenY);
            bottom = std::max(bottom, vertex.screenY);
        } else {
            anyBehind = true;
        }
    }
    my.isInside = !anyBehind && left == 0 && top == 0 && right <= client.rasteriser.width && bottom <= client.rasteriser.height;
    return anyBehind;
}

// Not in the original: gives the model to Rasteriser as a whole (see usesDepth).
void SoftwareModel::handOver(Client& client, const View& view, int64_t key, bool picks) {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    Rasteriser::Counts& counts = client.rasteriser.counts;
    SceneTaker* const taker = client.rasteriser.taker;
    const bool hasSeeThrough = taker == nullptr && triangleAlpha && std::any_of(triangleAlpha.data(), triangleAlpha.data() + triangleCount, [](int8_t alpha) { return alpha != 0; });
    if (picks) {  // only for what the mouse is on
        needColors();
        project(client, view);
        for (int i = 0; i < triangleCount; i++) {
            const DrawnVertex &a = my.vertices[triangleA_[i]], &b = my.vertices[triangleB_[i]], &c = my.vertices[triangleC_[i]];
            if (kindOf(i) == HIDDEN || a.z < NEAR_DEPTH || b.z < NEAR_DEPTH || c.z < NEAR_DEPTH) continue;
            if (!isNearTriangle(client.picks.x + client.rasteriser.centerX, client.picks.y + client.rasteriser.centerY, a.screenX, a.screenY, b.screenX, b.screenY, c.screenX, c.screenY)) continue;
            client.picks.keys.push_back(key);
            break;
        }
    }
    if (taker != nullptr) return taker->addModel(*this, view, client.rasteriser.depthBias);
    // What moves is in memory that the next one uses again.
    bool isShared = false;
    for (const CopyTarget* const target : {&my.locCopy, &my.entityCopy, &my.animationCopy}) {
        const SoftwareModel& other = *target->model;
        isShared |= (vertexY && vertexY == other.vertexY) || (vertexX && vertexX == other.vertexX) || (colorA_ && colorA_ == target->colorA);
    }
    if (!isShared) {
        client.rasteriser.addModel(Ref<SoftwareModel>(this), view, hasSeeThrough, false);
        return;
    }
    const Ref<SoftwareModel> kept = makeRef<SoftwareModel>(*this);
    if (!packedVertices_) {
        needVertices();
        kept->packedVertices_ = Array<int16_t>(vertexCount * 3);
        int16_t* to = kept->packedVertices_.data();
        for (int i = 0; i < vertexCount; i++) {
            *to++ = (int16_t)vertexX[i];
            *to++ = (int16_t)vertexY[i];
            *to++ = (int16_t)vertexZ[i];
        }
        counts.copied += vertexCount * 6;
    }
    kept->copyColorsForUnit();
    if (hasSeeThrough) {
        kept->triangleAlpha = Array<int8_t>(triangleCount);
        copyElements(triangleAlpha, 0, kept->triangleAlpha, 0, triangleCount);
    }
    client.rasteriser.addModel(kept, view, hasSeeThrough, true);
}

// The colors of a body are the same all the time. A console would keep them as its vector unit wants them; here they have
// been unpacked for this frame, and have to be copied.
void SoftwareModel::copyColorsForUnit() {
    if (!colorA_) return;
    for (Array<int>* const colors : {&colorA_, &colorB_, &colorC_}) {
        const Array<int> copy(triangleCount);
        copyElements(*colors, 0, copy, 0, triangleCount);
        *colors = copy;
    }
}

void SoftwareModel::getVertex(int vertex, int (&to)[3]) const {
    needVertices();
    const bool isPacked = (bool)packedVertices_;
    to[0] = isPacked ? packedVertices_[vertex * 3] : vertexX[vertex];
    to[1] = isPacked ? packedVertices_[vertex * 3 + 1] : vertexY[vertex];
    to[2] = isPacked ? packedVertices_[vertex * 3 + 2] : vertexZ[vertex];
}

void SoftwareModel::getVertices(uint64_t* to) const {
    if (!packedVertices_) {
        needVertices();
        vertexloops::pack(vertexX.data(), vertexY.data(), vertexZ.data(), vertexCount, to);
        return;
    }
    const int16_t* from = packedVertices_.data();
    for (int i = 0; i < vertexCount; i++, from += 3) to[i] = (uint64_t)(uint16_t)from[0] | (uint64_t)(uint16_t)from[1] << 16 | (uint64_t)(uint16_t)from[2] << 32;
}

bool SoftwareModel::getIdentity(Client& client, Identity& to) const {
    if (isForOnePicture_) return false;
    const SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    bool moves = false;
    const void* alpha = triangleAlpha.data();
    for (const CopyTarget* const target : {&my.locCopy, &my.entityCopy, &my.animationCopy}) {
        if (colorA_ && colorA_ == target->colorA) return false;
        if (triangleAlpha && triangleAlpha == target->alpha) alpha = nullptr;
        const SoftwareModel& other = *target->model;
        moves |= (vertexY && vertexY == other.vertexY) || (vertexX && vertexX == other.vertexX);
    }
    if (triangleAlpha && alpha == nullptr) {  // is written over for the next model, so what is in it counts
        uint32_t all = 2166136261u;
        for (int i = 0; i < triangleCount; i++) {
            const int one = triangleAlpha[i] & 0xFF;
            all = (all ^ (uint32_t)(!moves ? one : one == 0 ? 0 : one <= 10 ? 1 : 2)) * 16777619u;  // ten: see SceneShape
        }
        alpha = reinterpret_cast<const void*>((uintptr_t)(all | 1));  // no array is at an odd place
    }
    to = {triangleA_.data(), lateColors_ != nullptr ? static_cast<const void*>(lateColors_.get()) : packedColors_ ? static_cast<const void*>(packedColors_.data()) : colorA_.data(),
          moves ? nullptr : packedVertices_ ? static_cast<const void*>(packedVertices_.data()) : vertexY.data(), alpha, triangleTextures.data()};
    return true;
}

Ref<SoftwareModel> SoftwareModel::keptForIdentity() const {
    const Ref<SoftwareModel> kept = makeRef<SoftwareModel>(*this);
    kept->boneVertices = kept->boneTriangles = nullptr;
    if (triangleAlpha) {
        kept->triangleAlpha = Array<int8_t>(triangleCount);
        copyElements(triangleAlpha, 0, kept->triangleAlpha, 0, triangleCount);
    }
    return kept;
}

bool SoftwareModel::getShown(int i, ShownTriangle& to) const {
    needColors();
    const int kind = kindOf(i);
    if (kind == HIDDEN) return false;
    const int first = packedColors_ ? packedColors_[i * 3] : colorA_[i];
    const int second = kind == FLAT ? first : packedColors_ ? packedColors_[i * 3 + 1] : colorB_[i];
    const int third = kind == FLAT ? first : packedColors_ ? packedColors_[i * 3 + 2] : colorC_[i];
    to = {{triangleA_[i], triangleB_[i], triangleC_[i]}, {first & 0xFFFF, second & 0xFFFF, third & 0xFFFF}, triangleAlpha ? triangleAlpha[i] & 0xFF : 0, triangleTextures ? triangleTextures[i] : -1, 0, 0, 0};
    to.p = to.corners[0];
    to.m = to.corners[1];
    to.n = to.corners[2];
    if (to.texture != -1 && trianglePlanes_ && trianglePlanes_[i] != -1) {
        const TexturePlane& plane = planes_[trianglePlanes_[i] & 0xFF];
        to.p = plane.p;
        to.m = plane.m;
        to.n = plane.n;
    }
    return true;
}

void SoftwareModel::drawAsUnit(Client& client, const View& view, bool seeThrough) const {
    needColors();
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    my.clips = project(client, view);
    const DrawnVertex* const vertices = my.vertices.data();
    for (int i = 0; i < triangleCount; i++) {
        if (kindOf(i) == HIDDEN || (triangleAlpha && triangleAlpha[i] != 0) != seeThrough) continue;
        const DrawnVertex &a = vertices[triangleA_[i]], &b = vertices[triangleB_[i]], &c = vertices[triangleC_[i]];
        if (!my.clips || (a.z >= NEAR_DEPTH && b.z >= NEAR_DEPTH && c.z >= NEAR_DEPTH)) {
            if (Wrapping(a.screenX - b.screenX) * (c.screenY - b.screenY) - Wrapping(a.screenY - b.screenY) * (c.screenX - b.screenX) <= 0) continue;
        } else {
            const Wrapping abX = a.x - b.x, abY = a.y - b.y, abZ = a.z - b.z, cbX = c.x - b.x, cbY = c.y - b.y, cbZ = c.z - b.z;
            if (b.x * (abY * cbZ - abZ * cbY) + b.y * (abZ * cbX - abX * cbZ) + b.z * (abX * cbY - abY * cbX) <= 0) continue;
        }
        drawTriangle(client, i);
    }
}

void SoftwareModel::render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int) {
    renderLeaning(client, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, y, z, key, 0, 0);
}

void SoftwareModel::renderLeaning(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int leanX, int leanZ) {
    View view;
    view.leanX = leanX;
    view.leanZ = leanZ;
    bool mayPick;
    if (packedToMove_) needUnpacked();
    if (!client.rasteriser.takesModels()) needColors();
    if (!isVisible(client, view, mayPick, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, y, z, client.preferences.sdViewDistance(), key > 0)) return;
    if (mayPick && pickable) {
        client.picks.keys.push_back(key);
        mayPick = false;
    }
    if (client.rasteriser.takesModels()) return handOver(client, view, key, mayPick);
    const bool anyBehind = project(client, view);
    drawTriangles(client, key, mayPick, view.depth - view.nearest, view.farthest - view.nearest + 2, anyBehind);
}

// Sets the vertices seen from a camera that looks at x, y, z.
void SoftwareModel::turnForDrawing(Client& client, int yaw, int roll, int pitch, int x, int y, int z) const {
    needVertices();
    needColors();
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    needUnpacked();
    makeRoom(my, vertexCount, triangleCount);
    const int yawSin = MathUtils::sin.at(yaw), yawCos = MathUtils::cos.at(yaw);
    const int rollSin = MathUtils::sin.at(roll), rollCos = MathUtils::cos.at(roll);
    const int pitchSin = MathUtils::sin.at(pitch), pitchCos = MathUtils::cos.at(pitch);
    const int middle = (Wrapping(y) * pitchSin + Wrapping(z) * pitchCos) >> 16;
    DrawnVertex* const vertices = my.vertices.data();
    for (int i = 0; i < vertexCount; i++) {
        Wrapping atX = vertexX[i], atY = vertexY[i], atZ = vertexZ[i];
        if (roll != 0) {
            const Wrapping turned = (atY * rollSin + atX * rollCos) >> 16;
            atY = (atY * rollCos - atX * rollSin) >> 16;
            atX = turned;
        }
        if (yaw != 0) {
            const Wrapping turned = (atZ * yawSin + atX * yawCos) >> 16;
            atZ = (atZ * yawCos - atX * yawSin) >> 16;
            atX = turned;
        }
        atX += x;
        atY += y;
        atZ += z;
        DrawnVertex& vertex = vertices[i];
        vertex.x = atX;
        vertex.y = (atY * pitchCos - atZ * pitchSin) >> 16;
        vertex.z = (atY * pitchSin + atZ * pitchCos) >> 16;
        vertex.depth = vertex.z - middle;
    }
}

void SoftwareModel::draw(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int64_t key) {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    turnForDrawing(client, yaw, roll, pitch, x, y, z);
    my.isInside = false;
    DrawnVertex* const vertices = my.vertices.data();
    const int centerX = client.rasteriser.centerX, centerY = client.rasteriser.centerY;
    for (int i = 0; i < vertexCount; i++) {
        DrawnVertex& vertex = vertices[i];
        if (vertex.z == 0) return;  // the original game stopped here with a division by zero
        vertex.screenX = centerX + (vertex.x << 9) / vertex.z;
        vertex.screenY = centerY + (vertex.y << 9) / vertex.z;
    }
    const int reach = bounds().reach;
    drawTriangles(client, key, key >= 0, reach, reach * 2, false);
}

void SoftwareModel::drawWithoutPerspective(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int zoom) {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    if (zoom == 0) return;
    turnForDrawing(client, yaw, roll, pitch, x, y, z);
    my.isInside = false;
    DrawnVertex* const vertices = my.vertices.data();
    const int centerX = client.rasteriser.centerX, centerY = client.rasteriser.centerY;
    for (int i = 0; i < vertexCount; i++) {
        DrawnVertex& vertex = vertices[i];
        vertex.screenX = centerX + divide(vertex.x << 9, zoom);
        vertex.screenY = centerY + divide(vertex.y << 9, zoom);
    }
    const int reach = bounds().reach;
    drawTriangles(client, 0, false, reach, reach * 2, false);
}

// Draws those that face the camera. A triangle's depth plus depthOffset is from 0 up to maxDepth.
void SoftwareModel::drawTriangles(Client& client, int64_t key, bool picks, int depthOffset, int maxDepth, bool mayBeBehind) const {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    if (maxDepth >= MAX_DEPTHS) return;
    my.triangles.clear();
    my.clips = mayBeBehind;
    const bool sortsByQuicksort = client.rasteriser.sortsByQuicksort;
    const DrawnVertex* const vertices = my.vertices.data();
    int* const firsts = my.depths.first;
    int* const lasts = my.depths.last;
    int* const nexts = my.depths.next.data();
    if (!sortsByQuicksort) std::fill(firsts, firsts + std::max(maxDepth, 0), -1);
    // Without priorities no triangle counts for the order of the others, so those that are nowhere needn't be sorted.
    const bool leavesOut = !priorities_ && !sortsByQuicksort && !my.isInside;
    const auto pointOf = [](const DrawnVertex& vertex) -> Rasteriser::Point { return {vertex.screenX, vertex.screenY, 0, 0}; };
    const auto* const cornersA = triangleA_.data();
    const auto* const cornersB = triangleB_.data();
    const auto* const cornersC = triangleC_.data();
    const int pointX = client.picks.x + client.rasteriser.centerX, pointY = client.picks.y + client.rasteriser.centerY;
    for (int i = 0; i < triangleCount; i++) {
        if (kindOf(i) == HIDDEN) continue;
        const DrawnVertex& a = vertices[cornersA[i]];
        const DrawnVertex& b = vertices[cornersB[i]];
        const DrawnVertex& c = vertices[cornersC[i]];
        const bool isCut = mayBeBehind && (a.z < NEAR_DEPTH || b.z < NEAR_DEPTH || c.z < NEAR_DEPTH);
        if (isCut) {
            const Wrapping abX = a.x - b.x, abY = a.y - b.y, abZ = a.z - b.z;
            const Wrapping cbX = c.x - b.x, cbY = c.y - b.y, cbZ = c.z - b.z;
            const Wrapping normalX = abY * cbZ - abZ * cbY;
            const Wrapping normalY = abZ * cbX - abX * cbZ;
            const Wrapping normalZ = abX * cbY - abY * cbX;
            if (b.x * normalX + b.y * normalY + b.z * normalZ <= 0) continue;
        } else {
            if (picks && isNearTriangle(pointX, pointY, a.screenX, a.screenY, b.screenX, b.screenY, c.screenX, c.screenY)) {
                client.picks.keys.push_back(key);
                picks = false;
            }
            if (Wrapping(a.screenX - b.screenX) * (c.screenY - b.screenY) - Wrapping(a.screenY - b.screenY) * (c.screenX - b.screenX) <= 0) continue;
        }
        const int depth = (a.depth + b.depth + c.depth) / 3;
        if (sortsByQuicksort) {
            my.triangles.push_back({i, depth});
            continue;
        }
        const int index = depth + depthOffset;
        if (index < 0 || index >= MAX_DEPTHS) return;
        if (index >= maxDepth) continue;
        if (leavesOut && !isCut && client.rasteriser.isNowhere(pointOf(a), pointOf(b), pointOf(c))) {
            client.rasteriser.counts.leftOut++;
            continue;
        }
        if (firsts[index] == -1) firsts[index] = i;
        else nexts[lasts[index]] = i;
        lasts[index] = i;
        nexts[i] = -1;
    }
    if (sortsByQuicksort) {
        const int count = (int)my.triangles.size();
        if (my.keys.length() < count) {
            my.keys = UniqueArray<int>(count + 1000);
            my.values = UniqueArray<int>(count + 1000);
        }
        for (int i = 0; i < count; i++) {
            my.keys[i] = my.triangles[i].depth;
            my.values[i] = my.triangles[i].triangle;
        }
        sortByKeyDescending(my.keys, my.values, count);
        for (int i = 0; i < count; i++) my.triangles[i] = {my.values[i], my.keys[i]};
    } else if (!priorities_) {
        for (int depth = maxDepth - 1; depth >= 0; depth--) {
            for (int i = firsts[depth]; i != -1; i = nexts[i]) drawTriangle(client, i);
        }
        return;
    } else {
        for (int depth = maxDepth - 1; depth >= 0; depth--) {
            for (int i = firsts[depth]; i != -1; i = nexts[i]) my.triangles.push_back({i, depth});
        }
    }
    drawSorted(client);
}

// Those with a higher priority come over the others, even if they are farther away: what a player holds
// is in front of the body. Priorities 10 and 11 are different: they come at the depth they have among
// the others, which is told by the average of a few of the groups.
void SoftwareModel::drawSorted(Client& client) const {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    if (!priorities_) {
        for (const DrawnTriangle& each : my.triangles) drawTriangle(client, each.triangle);
        return;
    }
    int depths[LOW_GROUPS] = {};
    for (std::vector<int>& group : my.groups) group.clear();
    my.between.clear();
    for (const DrawnTriangle& each : my.triangles) {
        const int priority = priorities_[each.triangle];
        if (priority == LOW_GROUPS) my.between.push_back(each);
        if (priority < 0 || priority >= LOW_GROUPS) continue;
        my.groups[priority].push_back(each.triangle);
        depths[priority] += each.depth;
    }
    for (const DrawnTriangle& each : my.triangles) {
        if (priorities_[each.triangle] == GROUPS - 1) my.between.push_back(each);
    }
    const auto averageDepth = [&](int one, int other) {
        const int count = (int)(my.groups[one].size() + my.groups[other].size());
        return count == 0 ? 0 : (depths[one] + depths[other]) / count;
    };
    size_t next = 0;
    const auto drawBetweenBehind = [&](int depth) {
        while (next < my.between.size() && my.between[next].depth > depth) drawTriangle(client, my.between[next++].triangle);
    };
    for (int priority = 0; priority < LOW_GROUPS; priority++) {
        if (priority == 0) drawBetweenBehind(averageDepth(1, 2));
        else if (priority == 3) drawBetweenBehind(averageDepth(3, 4));
        else if (priority == 5) drawBetweenBehind(averageDepth(6, 8));
        for (const int triangle : my.groups[priority]) drawTriangle(client, triangle);
    }
    while (next < my.between.size()) drawTriangle(client, my.between[next++].triangle);
}

void SoftwareModel::drawTriangle(Client& client, int i) const {
    SoftwareModelWork::Hidden& my = *client.softwareModelWork.hidden;
    Rasteriser& rasteriser = client.rasteriser;
    const DrawnVertex* const all = my.vertices.data();
    rasteriser.alpha = triangleAlpha ? triangleAlpha[i] & 0xFF : 0;
    const DrawnVertex* const vertices[] = {&all[triangleA_[i]], &all[triangleB_[i]], &all[triangleC_[i]]};
    const bool flat = kindOf(i) == FLAT;
    const uint16_t* const packed = packedColors_ ? &packedColors_[i * 3] : nullptr;
    const int first = packed ? packed[0] : colorA_[i];
    const int colors[] = {first, flat ? first : packed ? packed[1] : colorB_[i], flat ? first : packed ? packed[2] : colorC_[i]};

    const int16_t texture = triangleTextures ? triangleTextures[i] : (int16_t)-1;
    if (!my.clips && texture == -1) {  // most of them
        const auto corner = [&](int at) -> Rasteriser::Point { return {vertices[at]->screenX, vertices[at]->screenY, colors[at] & 0xFFFF, vertices[at]->distance}; };
        if (flat) rasteriser.fillTriangle(corner(0), corner(1), corner(2), rasteriser.palette[first & 0xFFFF], my.isInside);
        else rasteriser.fillGouraudTriangle(corner(0), corner(1), corner(2), my.isInside);
        return;
    }

    // What is too close to the camera is cut off, which can leave four corners.
    Rasteriser::Point corners[4];
    int count = 0;
    const bool clips = my.clips && (vertices[0]->z < NEAR_DEPTH || vertices[1]->z < NEAR_DEPTH || vertices[2]->z < NEAR_DEPTH);
    for (int at = 0; at < 3; at++) {
        const DrawnVertex& vertex = *vertices[at];
        if (!clips || vertex.z >= NEAR_DEPTH) {
            corners[count++] = {vertex.screenX, vertex.screenY, colors[at] & 0xFFFF, vertex.distance};
            continue;
        }
        const auto cut = [&](int other) {
            const DrawnVertex& end = *vertices[other];
            if (end.z < NEAR_DEPTH) return;
            const int color = colors[at] & 0xFFFF;
            const Wrapping part = (NEAR_DEPTH - vertex.z) * MathUtils::reciprocal16[end.z - vertex.z];
            const int x = vertex.x + (((end.x - vertex.x) * part) >> 16);
            const int y = vertex.y + (((end.y - vertex.y) * part) >> 16);
            corners[count++] = {rasteriser.centerX + (x << 9) / NEAR_DEPTH, rasteriser.centerY + (y << 9) / NEAR_DEPTH, color + ((((colors[other] & 0xFFFF) - color) * part) >> 16), NEAR_DEPTH * 16};
        };
        cut((at + 2) % 3);
        cut((at + 1) % 3);
    }
    if (count < 3) return;

    const DrawnVertex* p = vertices[0];
    const DrawnVertex* m = vertices[1];
    const DrawnVertex* n = vertices[2];
    if (texture != -1 && trianglePlanes_ && trianglePlanes_[i] != -1) {
        const TexturePlane& plane = planes_[trianglePlanes_[i] & 0xFF];
        p = &all[plane.p];
        m = &all[plane.m];
        n = &all[plane.n];
    }
    const auto place = [](const DrawnVertex& vertex) -> Rasteriser::Place { return {vertex.x, vertex.y, vertex.z}; };
    for (int last = 2; last < count; last++) {
        const Rasteriser::Point& a = corners[0];
        const Rasteriser::Point& b = corners[last - 1];
        const Rasteriser::Point& c = corners[last];
        if (texture != -1) rasteriser.fillModelTexture(a, b, c, place(*p), place(*m), place(*n), texture);
        else if (flat) rasteriser.fillTriangle(a, b, c, rasteriser.palette[first & 0xFFFF]);
        else rasteriser.fillGouraudTriangle(a, b, c);
    }
}

} // namespace rt4
