#include "graphics/GlModel.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Arrays.h"
#include "core/ColorUtils.h"
#include "core/MathUtils.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlVertexBufferObject.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/RawModel.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/TextureCoordinates.h"
#include "graphics/Textures.h"
#include "platform/OpenGL.h"
#include "world/NearModels.h"
#include "graphics/ModelPicks.h"

namespace rt4 {

GlModel::CopyTarget::CopyTarget(Client& client) : model(makeRef<GlModel>(client)), vertexBuffer(makeRef<GlBuffer>()), colorBuffer(makeRef<GlBuffer>()), normalBuffer(makeRef<GlBuffer>()) {}

namespace {

// Of each corner, in bytes
const int VERTEX_SIZE = 12, COLOR_SIZE = 4, NORMAL_SIZE = 12, TEXTURE_COORDINATE_SIZE = 8;

const float DEGREES = 360.0f / 2048.0f;

struct ScreenPoint {
    int x, y;
};

template <typename T>
Array<T> toArray(const std::vector<T>& values) {
    Array<T> array((int)values.size());
    std::copy(values.begin(), values.end(), array.begin());
    return array;
}

void putFloats(uint8_t* bytes, float a, float b, float c) {
    const float values[3] = {a, b, c};
    std::memcpy(bytes, values, sizeof values);
}

// A colour of the game in this light, on a texture (or -1).
void putColor(Client& client, uint8_t* bytes, int hsl, int16_t texture, int light, int8_t alpha) {
    const int rgb = client.rasteriser.palette[colors::shade(hsl, light)];
    int channels[3] = {rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF};
    if (texture != -1) {
        const TextureInfo& info = client.rasteriser.textures->info(texture & 0xFFFF);
        const int gray = light < 0 ? 0 : light > 127 ? 255 : light * 2;
        for (int& channel : channels) {
            if (info.grayness != 0) channel = (gray * info.grayness + channel * (256 - info.grayness)) >> 8;
            if (info.light != 0) channel = std::min(channel * (info.light + 256), 65535) >> 8;
        }
    }
    for (int i = 0; i < 3; i++) bytes[i] = (uint8_t)channels[i];
    bytes[3] = (uint8_t)(255 - (alpha & 0xFF));
}

} // namespace

GlModel::Normals GlModel::Normals::clone() const { return {copyOf(x), copyOf(y), copyOf(z), copyOf(faces)}; }

void GlModel::Normals::add(int corner, const Normals& other, int otherCorner) {
    x[corner] += other.x[otherCorner];
    y[corner] += other.y[otherCorner];
    z[corner] += other.z[otherCorner];
    faces[corner] += other.faces[otherCorner];
}

GlModel::GlModel(Client& client) : Model(true), arrays_(client) {}
GlModel::~GlModel() = default;

GlModelCopies::GlModelCopies(Client& client) : loc(client), entity(client), animation(client) {}

void GlModel::resetCopyTargets(Client& client) {
    client.glModelCopies.loc = CopyTarget(client);
    client.glModelCopies.entity = CopyTarget(client);
    client.glModelCopies.animation = CopyTarget(client);
}

template <typename Function>
void GlModel::forCorners(int vertex, Function function) const {
    const int end = vertexStarts_[vertex + 1];
    for (int i = vertexStarts_[vertex]; i < end && vertexCorners_[i] != 0; i++) function(vertexCorners_[i] - 1);
}

GlModel::GlModel(Client& client, RawModel& raw, int ambient, int contrast, bool sortsByPriority) : Model(true), ambient_((int16_t)ambient), contrast_((int16_t)contrast), arrays_(client) {
    const auto textureOf = [&raw](int triangle) -> int16_t { return raw.triangleTextures ? raw.triangleTextures[triangle] : (int16_t)-1; };

    // The triangles to draw, sorted so that the ones that can be drawn together are.
    std::vector<int> seen;
    std::vector<int> starts(raw.vertexCount + 1);
    for (int i = 0; i < raw.triangleCount; i++) {
        if (raw.triangleTypes && raw.triangleTypes[i] == RawModel::HIDDEN) continue;
        if (textureOf(i) != -1 && client.rasteriser.textures->info(textureOf(i) & 0xFFFF).flipped) continue;
        seen.push_back(i);
        for (const int vertex : {raw.triangleA[i], raw.triangleB[i], raw.triangleC[i]}) starts[vertex]++;
    }
    triangleCount = (int)seen.size();
    std::vector<int64_t> keys(triangleCount);
    for (int i = 0; i < triangleCount; i++) {
        const int triangle = seen[i];
        const int16_t texture = textureOf(triangle);
        const TextureInfo* const info = texture == -1 ? nullptr : &client.rasteriser.textures->info(texture & 0xFFFF);
        const bool transparent = (raw.triangleAlpha && raw.triangleAlpha[triangle] != 0) || (info && !info->opaque);
        int first = transparent ? 1 << 16 : 0;
        if ((sortsByPriority || transparent) && raw.trianglePriorities) first += raw.trianglePriorities[triangle] << 17;
        if (info) first += (info->material & 0xFF) << 8 | (info->materialArgument & 0xFF);
        const int then = ((texture & 0xFFFF) << 16) + (i & 0xFFFF);
        keys[i] = ((int64_t)first << 32) + then;
    }
    std::sort(keys.begin(), keys.end());
    std::vector<int> triangles(triangleCount);
    for (int i = 0; i < triangleCount; i++) triangles[i] = seen[(int)(keys[i] & 0xFFFF)];

    vertexCount = raw.vertexCount;
    vertexX = raw.vertexX;
    vertexY = raw.vertexY;
    vertexZ = raw.vertexZ;
    vertexSources = raw.vertexSources;
    vertexBones_ = raw.vertexBones;
    int cornerPlaces = 0;
    for (int& start : starts) {
        const int count = start;
        start = cornerPlaces;
        cornerPlaces += count;
    }
    std::vector<int16_t> corners(cornerPlaces);
    triangleA_ = Array<int16_t>(triangleCount);
    triangleB_ = Array<int16_t>(triangleCount);
    triangleC_ = Array<int16_t>(triangleCount);
    triangleColors = Array<int16_t>(triangleCount);
    triangleAlpha = Array<int8_t>(triangleCount);
    triangleTextures = Array<int16_t>(triangleCount);
    if (raw.triangleBones) triangleBones_ = Array<int>(triangleCount);
    if (raw.triangleSources) triangleSources = Array<int16_t>(triangleCount);
    vertexBuffer_ = makeRef<GlBuffer>();
    colorBuffer_ = makeRef<GlBuffer>();
    textureBuffer_ = makeRef<GlBuffer>();
    indexBuffer_ = makeRef<GlBuffer>();
    if (client.preferences.highDetailLighting) normalBuffer_ = makeRef<GlBuffer>();

    raw.calculateNormals();
    const TextureCoordinates coordinates(raw, triangles);
    std::vector<int64_t> kinds(cornerPlaces);
    std::vector<int16_t> normalX, normalY, normalZ, faces;
    std::vector<float> cornerU, cornerV;
    std::vector<int> textureStarts;
    for (int i = 0; i < triangleCount; i++) {
        const int triangle = triangles[i];
        const int16_t texture = triangleTextures[i] = textureOf(triangle);
        if (i == 0 || texture != triangleTextures[i - 1]) textureStarts.push_back(i);
        triangleColors[i] = raw.triangleColors[triangle];
        if (raw.triangleAlpha) triangleAlpha[i] = raw.triangleAlpha[triangle];
        if (triangleBones_) triangleBones_[i] = raw.triangleBones[triangle];
        if (triangleSources) triangleSources[i] = raw.triangleSources[triangle];

        const int8_t type = raw.triangleTypes ? raw.triangleTypes[triangle] : (int8_t)RawModel::SMOOTH;
        if (type != RawModel::SMOOTH && type != RawModel::FLAT) continue;
        const bool flat = type == RawModel::FLAT;
        TextureCoordinates::Corners at;
        int mapping = raw.triangleMappings ? raw.triangleMappings[triangle] : -1;
        if (texture != -1) {
            at = coordinates.of(triangle);
            if (mapping != -1) mapping &= 0xFF;
        }
        // Corners of the same kind on one vertex are the same corner.
        const int colorKind = (at.side << 24) + ((triangleColors[i] & 0xFFFF) << 8) + (triangleAlpha[i] & 0xFF);
        int placeKind = mapping << 2;
        if (flat) {
            const Normal& normal = raw.triangleNormals[triangle];
            placeKind += (normal.x > 0 ? 1024 : 2048) + ((normal.y + 256) << 12) + ((normal.z + 256) << 22);
        }
        const int64_t kind = ((int64_t)colorKind << 32) + placeKind;
        const int vertices[3] = {raw.triangleA[triangle], raw.triangleB[triangle], raw.triangleC[triangle]};
        int16_t* const cornersOf[3] = {&triangleA_[i], &triangleB_[i], &triangleC_[i]};
        for (int j = 0; j < 3; j++) {
            const int corner = addCorner(starts[vertices[j]], kind + at.moved[j], corners, kinds);
            *cornersOf[j] = (int16_t)corner;
            if (corner < (int)faces.size()) continue;
            const Normal& normal = flat ? raw.triangleNormals[triangle] : raw.vertexNormals[vertices[j]];
            normalX.push_back((int16_t)normal.x);
            normalY.push_back((int16_t)normal.y);
            normalZ.push_back((int16_t)normal.z);
            faces.push_back((int16_t)(flat ? 0 : normal.faces));
            cornerU.push_back(at.u[j]);
            cornerV.push_back(at.v[j]);
        }
    }
    textureStarts.push_back(triangleCount);
    textureStarts_ = toArray(textureStarts);
    normals_ = {toArray(normalX), toArray(normalY), toArray(normalZ), toArray(faces)};
    cornerU_ = toArray(cornerU);
    cornerV_ = toArray(cornerV);

    // Not in the original, which keeps a place for each triangle at a vertex: only the ones that are used, and the 0 after them.
    vertexStarts_ = Array<uint16_t>(vertexCount + 1);
    int kept = 0;
    for (int i = 0; i < vertexCount; i++) {
        vertexStarts_[i] = (uint16_t)kept;
        for (int from = starts[i]; from < starts[i + 1]; from++) {
            corners[kept++] = corners[from];
            if (corners[kept - 1] == 0) break;
        }
    }
    vertexStarts_[vertexCount] = (uint16_t)kept;
    corners.resize(kept);
    vertexCorners_ = toArray(corners);
}

// The corner of this kind; a new one if the vertex has none yet.
int GlModel::addCorner(int start, int64_t kind, std::vector<int16_t>& corners, std::vector<int64_t>& kinds) {
    int i = start;
    while (corners[i] != 0) {
        if (kinds[i] == kind) return corners[i] - 1;
        i++;
    }
    kinds[i] = kind;
    corners[i] = (int16_t)++cornerCount_;
    return cornerCount_ - 1;
}

Ref<GlModel> GlModel::copyWith(Client& client, const Changes& changes) const {
    const bool lit = client.preferences.highDetailLighting;
    const Ref<GlModel> result = makeRef<GlModel>(client);
    GlModel& copy = *result;
    copy.vertexCount = vertexCount;
    copy.triangleCount = triangleCount;
    copy.cornerCount_ = cornerCount_;
    copy.vertexX = changes.horizontal ? copyOf(vertexX) : vertexX;
    copy.vertexZ = changes.horizontal ? copyOf(vertexZ) : vertexZ;
    copy.vertexY = changes.vertical ? copyOf(vertexY) : vertexY;
    if (!changes.horizontal && !changes.vertical) {
        copy.vertexBuffer_ = vertexBuffer_;
        copy.bounds_ = bounds_;
    } else {
        copy.vertexBuffer_ = makeRef<GlBuffer>();
    }
    copy.triangleColors = changes.colors ? copyOf(triangleColors) : triangleColors;
    copy.triangleAlpha = triangleAlpha;
    const bool sharesColors = !changes.colors && !changes.ambient && (lit || (!changes.contrast && !changes.normals));
    copy.colorBuffer_ = sharesColors ? colorBuffer_ : makeRef<GlBuffer>();
    copy.normals_ = changes.normals ? normals_.clone() : normals_;
    if (lit) copy.normalBuffer_ = changes.normals || changes.merges || changes.contrast ? makeRef<GlBuffer>() : normalBuffer_;
    copy.cornerU_ = cornerU_;
    copy.cornerV_ = cornerV_;
    copy.textureBuffer_ = textureBuffer_;
    copy.triangleA_ = changes.triangles ? copyOf(triangleA_) : triangleA_;
    copy.triangleB_ = changes.triangles ? copyOf(triangleB_) : triangleB_;
    copy.triangleC_ = changes.triangles ? copyOf(triangleC_) : triangleC_;
    copy.indexBuffer_ = changes.triangles ? makeRef<GlBuffer>() : indexBuffer_;
    copy.triangleTextures = changes.textures ? copyOf(triangleTextures) : triangleTextures;
    copy.textureStarts_ = textureStarts_;
    copy.vertexBones_ = vertexBones_;
    copy.triangleBones_ = triangleBones_;
    copy.boneVertices = boneVertices;
    copy.boneTriangles = boneTriangles;
    copy.vertexCorners_ = vertexCorners_;
    copy.vertexStarts_ = vertexStarts_;
    copy.vertexSources = vertexSources;
    copy.triangleSources = triangleSources;
    copy.ambient_ = ambient_;
    copy.contrast_ = contrast_;
    return result;
}

Ref<Model> GlModel::copyTo(Client& client, CopyTarget& target, bool shareAlpha, bool shareColors, bool shareNormals) const {
    GlModel& copy = *target.model;
    copy.vertexCount = vertexCount;
    copy.triangleCount = triangleCount;
    copy.cornerCount_ = cornerCount_;
    copy.ambient_ = ambient_;
    copy.contrast_ = contrast_;
    copy.streamedParts_ = VERTICES | (shareAlpha && shareColors ? 0 : COLORS) | (shareNormals ? 0 : NORMALS);
    if (!copy.vertexX || copy.vertexX.length() < vertexCount) {
        copy.vertexX = Array<int>(vertexCount + 100);
        copy.vertexY = Array<int>(vertexCount + 100);
        copy.vertexZ = Array<int>(vertexCount + 100);
    }
    if (packedVertices_) {
        const int16_t* from = packedVertices_.data();
        for (int i = 0; i < vertexCount; i++) {
            copy.vertexX[i] = *from++;
            copy.vertexY[i] = *from++;
            copy.vertexZ[i] = *from++;
        }
    } else {
        copyElements(vertexX, 0, copy.vertexX, 0, vertexCount);
        copyElements(vertexY, 0, copy.vertexY, 0, vertexCount);
        copyElements(vertexZ, 0, copy.vertexZ, 0, vertexCount);
    }
    copy.vertexBuffer_ = target.vertexBuffer;
    copy.verticesChanged();
    if (shareAlpha) {
        copy.triangleAlpha = triangleAlpha;
    } else {
        if (!target.alpha || target.alpha.length() < triangleCount) target.alpha = Array<int8_t>(triangleCount + 100);
        copy.triangleAlpha = target.alpha;
        copyElements(triangleAlpha, 0, copy.triangleAlpha, 0, triangleCount);
    }
    if (shareColors) {
        copy.triangleColors = triangleColors;
    } else {
        if (!target.colors || target.colors.length() < triangleCount) target.colors = Array<int16_t>(triangleCount + 100);
        copy.triangleColors = target.colors;
        copyElements(triangleColors, 0, copy.triangleColors, 0, triangleCount);
    }
    if (shareAlpha && shareColors) {
        copy.colorBuffer_ = colorBuffer_;
    } else {
        copy.colorBuffer_ = target.colorBuffer;
        copy.colorBuffer_->valid = false;
    }
    if (shareNormals || !normals_.x) {
        copy.normals_ = normals_;
        copy.normalBuffer_ = normalBuffer_;
    } else {
        Normals& to = target.normals;
        if (!to.x || to.x.length() < cornerCount_) {
            const int length = cornerCount_ + 100;
            to = {Array<int16_t>(length), Array<int16_t>(length), Array<int16_t>(length), Array<int16_t>(length)};
        }
        copyElements(normals_.x, 0, to.x, 0, cornerCount_);
        copyElements(normals_.y, 0, to.y, 0, cornerCount_);
        copyElements(normals_.z, 0, to.z, 0, cornerCount_);
        copyElements(normals_.faces, 0, to.faces, 0, cornerCount_);
        copy.normals_ = to;
        copy.normalBuffer_ = client.preferences.highDetailLighting ? target.normalBuffer : nullptr;
        copy.normalsChanged();
    }
    copy.cornerU_ = cornerU_;
    copy.cornerV_ = cornerV_;
    copy.textureBuffer_ = textureBuffer_;
    copy.triangleA_ = triangleA_;
    copy.triangleB_ = triangleB_;
    copy.triangleC_ = triangleC_;
    copy.indexBuffer_ = indexBuffer_;
    copy.triangleTextures = triangleTextures;
    copy.textureStarts_ = textureStarts_;
    copy.vertexBones_ = vertexBones_;
    copy.triangleBones_ = triangleBones_;
    copy.boneVertices = boneVertices;
    copy.boneTriangles = boneTriangles;
    copy.vertexCorners_ = vertexCorners_;
    copy.vertexStarts_ = vertexStarts_;
    copy.vertexSources = vertexSources;
    copy.triangleSources = triangleSources;
    copy.pickable = pickable;
    return target.model;
}

Ref<Model> GlModel::copyForLoc(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) {
    return copyTo(client, client.glModelCopies.loc, shareAlpha, shareColors, shareNormals);
}

Ref<Model> GlModel::copyForEntity(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) {
    return copyTo(client, client.glModelCopies.entity, shareAlpha, shareColors, shareNormals);
}

Ref<Model> GlModel::copyForAnimation(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) {
    return copyTo(client, client.glModelCopies.animation, shareAlpha, shareColors, shareNormals);
}

void GlModel::verticesChanged() {
    Mesh::verticesChanged();
    if (vertexBuffer_) vertexBuffer_->valid = false;
}

void GlModel::normalsChanged() {
    if (normalBuffer_) normalBuffer_->valid = false;
}

void GlModel::alphaChanged() { colorBuffer_->valid = false; }
void GlModel::colorsChanged() { colorBuffer_->valid = false; }

void GlModel::turnQuarters(int clockwise, bool turnNormals) {
    Model::turnQuarters(clockwise, turnNormals);
    if (!turnNormals || !normals_.x || clockwise == 0) return;
    for (int i = 0; i < cornerCount_; i++) {
        const int16_t x = normals_.x[i], z = normals_.z[i];
        normals_.x[i] = clockwise == 1 ? (int16_t)-z : clockwise == 2 ? (int16_t)-x : z;
        normals_.z[i] = clockwise == 1 ? x : clockwise == 2 ? (int16_t)-z : (int16_t)-x;
    }
    normalsChanged();
}

void GlModel::rotateEighth() {
    rotateY(256);
    if (!normals_.x) return;
    const int sin = MathUtils::sin[256], cos = MathUtils::cos[256];
    for (int i = 0; i < cornerCount_; i++) {
        const int x = normals_.x[i], z = normals_.z[i];
        normals_.x[i] = (int16_t)((z * sin + x * cos) >> 16);
        normals_.z[i] = (int16_t)((z * cos - x * sin) >> 16);
    }
    normalsChanged();
}

void GlModel::mirrorZ() {
    for (int i = 0; i < vertexCount; i++) vertexZ[i] = -vertexZ[i];
    if (normals_.z) {
        for (int i = 0; i < cornerCount_; i++) normals_.z[i] = (int16_t)-normals_.z[i];
    }
    for (int i = 0; i < triangleCount; i++) std::swap(triangleA_[i], triangleC_[i]);
    verticesChanged();
    normalsChanged();
    indexBuffer_->valid = false;
}

void GlModel::resize(int scaleX, int scaleY, int scaleZ) {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] = vertexX[i] * scaleX >> 7;
        vertexY[i] = vertexY[i] * scaleY >> 7;
        vertexZ[i] = vertexZ[i] * scaleZ >> 7;
    }
    verticesChanged();
}

void GlModel::recolor(int16_t from, int16_t to) {
    std::replace(triangleColors.begin(), triangleColors.begin() + triangleCount, from, to);
    colorBuffer_->valid = false;
}

void GlModel::retexture(Client& client, int16_t from, int16_t to) {
    std::replace(triangleTextures.begin(), triangleTextures.begin() + triangleCount, from, to);
    static const TextureInfo none = TextureInfo();
    const TextureInfo& before = from == -1 ? none : client.rasteriser.textures->info(from & 0xFFFF);
    const TextureInfo& after = to == -1 ? none : client.rasteriser.textures->info(to & 0xFFFF);
    if (before.grayness != after.grayness || before.light != after.light) colorBuffer_->valid = false;
}

void GlModel::setAmbient(int ambient) {
    ambient_ = (int16_t)ambient;
    colorBuffer_->valid = false;
}

void GlModel::setContrast(int contrast) {
    contrast_ = (int16_t)contrast;
    normalsChanged();
}

void GlModel::putOnTerrain(int skew, int amount, const Bounds& original, const HeightMap& heights, const HeightMap* above, int x, int y, int z) {
    if (!isOnSlope(skew, original, heights, above, x, y, z)) return;
    if (skew == hillskew::TILT) tiltToTerrain(heights, x, y, z, (amount & 0xFF) * 4, (amount >> 8 & 0xFF) * 4);
    else skewToTerrain(skew, amount, original, vertexY, heights, above, x, y, z);
}

void GlModel::createBones() {
    if (vertexBones_) boneVertices = BoneGroups(vertexBones_, vertexCount);
    if (triangleBones_) boneTriangles = BoneGroups(triangleBones_, triangleCount);
    vertexBones_ = nullptr;
    triangleBones_ = nullptr;
}

void GlModel::turnNormals(ArrayView<const uint8_t> bones, int mask, const Rotation& rotation) {
    if (!normals_.x) return;
    forVertices(bones, mask, [&](int vertex) {
        forCorners(vertex, [&](int corner) { rotation.apply(normals_.x[corner], normals_.y[corner], normals_.z[corner]); });
    });
    normalsChanged();
}

bool GlModel::canMerge() { return isMergeable && vertexX && normals_.x; }

// The first with a normal of more than one face; or the last if none has; -1 without corners.
int GlModel::cornerWithNormal(int vertex) const {
    int found = -1;
    const int end = vertexStarts_[vertex + 1];
    for (int i = vertexStarts_[vertex]; i < end; i++) {
        found = vertexCorners_[i] - 1;
        if (found == -1 || normals_.faces[found] != 0) break;
    }
    return found;
}

// Where vertices of the two are at the same place, they are lit as if they were one model.
void GlModel::mergeNormals(Client& client, Ref<Entity> entity, int offsetX, int offsetY, int offsetZ, bool) {
    const Ref<GlModel> kept = castRef<GlModel>(entity);
    GlModel& other = *kept;
    if (triangleCount == 0 || other.triangleCount == 0) return;
    const Bounds& box = other.bounds();
    const int* const otherX = other.vertexX.data();
    const int* const otherY = other.vertexY.data();
    const int* const otherZ = other.vertexZ.data();
    const auto addTo = [](GlModel& model, int vertex, const Normals& normals, int from) {
        if (!model.mergedNormals_.x) model.mergedNormals_ = model.normals_.clone();
        model.forCorners(vertex, [&](int corner) {
            if (model.mergedNormals_.faces[corner] != 0) model.mergedNormals_.add(corner, normals, from);
        });
    };
    for (int i = 0; i < vertexCount; i++) {
        const int x = vertexX[i] - offsetX, y = vertexY[i] - offsetY, z = vertexZ[i] - offsetZ;
        if (y < box.minY || y > box.maxY || x < box.minX || x > box.maxX || z < box.minZ || z > box.maxZ) continue;
        const int corner = cornerWithNormal(i);
        if (corner == -1) continue;
        for (int j = 0; j < other.vertexCount; j++) {
            if (otherX[j] != x || otherZ[j] != z || otherY[j] != y) continue;
            const int otherCorner = other.cornerWithNormal(j);
            if (otherCorner == -1) continue;
            addTo(other, j, normals_, corner);
            addTo(*this, i, other.normals_, otherCorner);
        }
    }
}

Ref<Entity> GlModel::createModel(Client& client) {
    isMergeable = false;
    if (mergedNormals_.x) {
        normals_ = mergedNormals_;
        mergedNormals_ = Normals();
    }
    return Ref<Entity>(this);
}

void GlModel::forget(int parts) {
    if (parts & VERTICES) {
        vertexX = vertexY = vertexZ = nullptr;
        vertexCorners_ = nullptr;
        vertexStarts_ = nullptr;
    }
    if (parts & COLORS) {
        triangleColors = nullptr;
        triangleAlpha = nullptr;
    }
    if (parts & NORMALS) normals_ = Normals();
    if (parts & TEXTURE_COORDINATES) cornerU_ = cornerV_ = nullptr;
    if (parts & TRIANGLES) triangleA_ = triangleB_ = triangleC_ = nullptr;
}

int GlModel::invalidParts() const {
    return (vertexBuffer_->valid ? 0 : VERTICES) | (colorBuffer_->valid ? 0 : COLORS) | (!normalBuffer_ || normalBuffer_->valid ? 0 : NORMALS) |
           (textureBuffer_->valid ? 0 : TEXTURE_COORDINATES) | (indexBuffer_->valid ? 0 : TRIANGLES);
}

void GlModel::release(Client& client, int parts, bool now) {
    if (cornerCount_ == 0) return;
    const bool lit = client.preferences.highDetailLighting;
    parts |= TEXTURE_COORDINATES;
    if (now) {
        // The colours need the normals, unless OpenGL does the lighting.
        const int needed = parts | (parts & NORMALS && !lit ? COLORS : 0);
        pack(client, needed & invalidParts() & ~TRIANGLES, false);
        if (needed & invalidParts() & TRIANGLES) packTriangles(client);
    }
    if (!lit) parts &= ~NORMALS;
    int waiting = invalidParts();
    if (waiting & COLORS) waiting |= TRIANGLES;  // they tell which corner has which colour
    if (parts & VERTICES & ~waiting) bounds();
    forget(parts & ~waiting);
    releasedParts_ |= parts & waiting & ~BONES;
    if (parts & BONES) {
        vertexBones_ = nullptr;
        triangleBones_ = nullptr;
        boneVertices = nullptr;
        boneTriangles = nullptr;
    }
}

void GlModel::packToMove() {
    if (!vertexX) return;
    for (const Array<int>& places : {vertexX, vertexY, vertexZ})
        for (int i = 0; i < vertexCount; i++)
            if (places[i] != (int16_t)places[i]) return;
    packedVertices_ = Array<int16_t>(vertexCount * 3);
    for (int i = 0; i < vertexCount; i++) {
        packedVertices_[i * 3] = (int16_t)vertexX[i];
        packedVertices_[i * 3 + 1] = (int16_t)vertexY[i];
        packedVertices_[i * 3 + 2] = (int16_t)vertexZ[i];
    }
    vertexX = vertexY = vertexZ = nullptr;
}

struct GlModelWork::Hidden {
    std::vector<uint8_t> bytes;     // vertices on their way to a buffer
    Array<int8_t> streamedBytes;    // or that are drawn from here
    std::vector<ScreenPoint> points;  // of each corner, for picking and shadows
};

namespace {

typedef GlModelWork::Hidden Hidden;

} // namespace

GlModelWork::GlModelWork() : hidden(new Hidden()) {}
GlModelWork::~GlModelWork() = default;

// Puts these parts, one after the other, in a buffer; stream: one that is used again.
void GlModel::pack(Client& client, int parts, bool stream) {
    GlModelWork::Hidden& my = *client.glModelWork.hidden;
    int size = 0;
    const bool isCompact = client.nearModels.isOn() && !stream;
    const auto isShort = [](const Array<int>& places, int count) { return std::all_of(places.data(), places.data() + count, [](int at) { return at == (int16_t)at; }); };
    const bool shortVertices = isCompact && parts & VERTICES && isShort(vertexX, vertexCount) && isShort(vertexY, vertexCount) && isShort(vertexZ, vertexCount);
    const int vertexSize = shortVertices ? GlBuffer::SHORT_VERTEX : VERTEX_SIZE;
    const auto isTextured = [this] { return std::any_of(triangleTextures.data(), triangleTextures.data() + triangleCount, [](int16_t texture) { return texture != -1; }); };
    if (isCompact && parts & TEXTURE_COORDINATES && !isTextured()) {
        parts &= ~TEXTURE_COORDINATES;
        textureBuffer_->set(nullptr, nullptr, GlBuffer::NO_COORDINATES);
    }
    const auto place = [&](int part, const Ref<GlBuffer>& buffer, int stride) {
        if (!(parts & part)) return;
        buffer->pointer = size;
        size += cornerCount_ * stride;
    };
    place(VERTICES, vertexBuffer_, vertexSize);
    place(COLORS, colorBuffer_, COLOR_SIZE);
    place(NORMALS, normalBuffer_, NORMAL_SIZE);
    place(TEXTURE_COORDINATES, textureBuffer_, TEXTURE_COORDINATE_SIZE);
    if (size == 0) return;
    if ((int)my.bytes.size() < size) my.bytes.resize(size + 4000);
    if (parts & VERTICES) {
        uint8_t* const bytes = &my.bytes[vertexBuffer_->pointer];
        for (int i = 0; i < vertexCount; i++) {
            if (shortVertices) {
                const int16_t values[4] = {(int16_t)vertexX[i], (int16_t)vertexY[i], (int16_t)vertexZ[i], 0};
                forCorners(i, [&](int corner) { std::memcpy(bytes + corner * vertexSize, values, sizeof values); });
                continue;
            }
            const float x = (float)vertexX[i], y = (float)vertexY[i], z = (float)vertexZ[i];
            forCorners(i, [&](int corner) { putFloats(bytes + corner * VERTEX_SIZE, x, y, z); });
        }
    }
    if (parts & COLORS) packColors(client, &my.bytes[colorBuffer_->pointer]);
    if (parts & NORMALS) {
        const float scale = 3.0f / (float)contrast_;
        const float flatScale = 3.0f / (float)(contrast_ + contrast_ / 2);
        uint8_t* bytes = &my.bytes[normalBuffer_->pointer];
        for (int i = 0; i < cornerCount_; i++, bytes += NORMAL_SIZE) {
            const int faces = normals_.faces[i];
            const float by = faces == 0 ? flatScale : scale / (float)faces;
            putFloats(bytes, (float)normals_.x[i] * by, (float)normals_.y[i] * by, (float)normals_.z[i] * by);
        }
    }
    if (parts & TEXTURE_COORDINATES) {
        uint8_t* bytes = &my.bytes[textureBuffer_->pointer];
        for (int i = 0; i < cornerCount_; i++, bytes += TEXTURE_COORDINATE_SIZE) {
            const float values[2] = {cornerU_[i], cornerV_[i]};
            std::memcpy(bytes, values, sizeof values);
        }
    }

    Ref<GlVertexBufferObject> card;
    Array<int8_t> bytes;
    if (stream && client.gl.streamsFromCard) {
        if (!streamed_) streamed_ = makeRef<GlVertexBufferObject>(client, true);
        streamed_->update(my.bytes.data(), size);
        card = streamed_;
    } else if (stream) {
        if (!my.streamedBytes || my.streamedBytes.length() < size) my.streamedBytes = Array<int8_t>(size + 4000);
        std::memcpy(my.streamedBytes.data(), my.bytes.data(), size);
        bytes = my.streamedBytes;
    } else if (client.gl.arbVboSupported) {
        card = makeRef<GlVertexBufferObject>(client);
        card->set(my.bytes.data(), size);
    } else {
        bytes = Array<int8_t>(size);
        std::memcpy(bytes.data(), my.bytes.data(), size);
    }
    if (parts & VERTICES) vertexBuffer_->set(card, bytes, vertexSize);
    if (parts & COLORS) colorBuffer_->set(card, bytes, COLOR_SIZE);
    if (parts & NORMALS) normalBuffer_->set(card, bytes, NORMAL_SIZE);
    if (parts & TEXTURE_COORDINATES) textureBuffer_->set(card, bytes, TEXTURE_COORDINATE_SIZE);
}

void GlModel::packColors(Client& client, uint8_t* bytes) {
    if (client.preferences.highDetailLighting) {
        for (int i = 0; i < triangleCount; i++) {
            uint8_t* const first = bytes + triangleA_[i] * COLOR_SIZE;
            putColor(client, first, triangleColors[i], triangleTextures[i], ambient_, triangleAlpha[i]);
            for (const int corner : {triangleB_[i], triangleC_[i]}) std::memcpy(bytes + corner * COLOR_SIZE, first, COLOR_SIZE);
        }
        return;
    }
    const int lightX = truncToInt(client.atmosphere.lightPosition[0]);
    const int lightY = truncToInt(client.atmosphere.lightPosition[1]);
    const int lightZ = truncToInt(client.atmosphere.lightPosition[2]);
    const int length = truncToInt(std::sqrt((double)(lightX * lightX + lightY * lightY + lightZ * lightZ)));
    const int ambient = truncToInt((float)ambient_ * 1.3f);
    const int strength = contrast_ * length >> 8;
    for (int i = 0; i < triangleCount; i++) {
        for (const int corner : {triangleA_[i], triangleB_[i], triangleC_[i]}) {
            const int light = lightOn(corner, lightX, lightY, lightZ, ambient, strength);
            putColor(client, bytes + corner * COLOR_SIZE, triangleColors[i], triangleTextures[i], light, triangleAlpha[i]);
        }
    }
    normals_.x = normals_.y = normals_.z = nullptr;
}

int GlModel::lightOn(int corner, int lightX, int lightY, int lightZ, int ambient, int strength) {
    int16_t& faces = normals_.faces[corner];
    if (faces >= 0) {
        const int divisor = faces == 0 ? strength + strength / 2 : strength * faces;
        const int light = ambient + divide(lightX * normals_.x[corner] + lightY * normals_.y[corner] + lightZ * normals_.z[corner], divisor);
        faces = (int16_t)(-1 - std::min(std::max(light, 0), 16384));
    }
    return -1 - faces;
}

void GlModel::packTriangles(Client& client) {
    if (client.nearModels.isOn() && cornerCount_ <= 32768) {
        const Array<int8_t> bytes(triangleCount * GlBuffer::SHORT_TRIANGLE);
        for (int i = 0; i < triangleCount; i++) {
            const int16_t corners[3] = {triangleA_[i], triangleB_[i], triangleC_[i]};
            std::memcpy(bytes.data() + i * GlBuffer::SHORT_TRIANGLE, corners, sizeof corners);
        }
        indexBuffer_->stride = GlBuffer::SHORT_TRIANGLE;
        indexBuffer_->upload(client, bytes, bytes.length());
        return;
    }
    indexBuffer_->stride = 0;
    const Array<int8_t> bytes(triangleCount * 12);
    int32_t* const numbers = reinterpret_cast<int32_t*>(bytes.data());
    for (int i = 0; i < triangleCount; i++) {
        numbers[i * 3] = triangleA_[i];
        numbers[i * 3 + 1] = triangleB_[i];
        numbers[i * 3 + 2] = triangleC_[i];
    }
    indexBuffer_->upload(client, bytes, triangleCount * 12);
}

void GlModel::drawBuffers(Client& client) {
    if (triangleCount == 0) return;
    pack(client, invalidParts() & streamedParts_, true);
    pack(client, invalidParts() & ~TRIANGLES, false);
    if (!indexBuffer_->valid) packTriangles(client);
    forget(releasedParts_);
    releasedParts_ = 0;

    const GlModelArrays::Buffers buffers = {*vertexBuffer_, *colorBuffer_, client.preferences.highDetailLighting ? normalBuffer_.get() : nullptr,
                                            *textureBuffer_, *indexBuffer_, cornerCount_, triangleCount};
    arrays_.use(buffers);
    for (int i = 0; i + 1 < textureStarts_.length(); i++) {
        const int start = textureStarts_[i], end = textureStarts_[i + 1];
        const int16_t texture = triangleTextures[start];
        if (texture == -1) {
            client.gl.setTextureId(-1);
            client.materials.clear();
        } else {
            client.rasteriser.textures->bind(texture & 0xFFFF);
        }
        arrays_.draw(buffers, start, end - start);
    }
}

// The key counts if the pointer is near a triangle; not if part of the model is behind the camera.
void GlModel::pickTriangles(Client& client, const View& view, int64_t key) const {
    GlModelWork::Hidden& my = *client.glModelWork.hidden;
    if (!vertexX || !vertexStarts_ || !triangleA_) return;
    if ((int)my.points.size() < cornerCount_) my.points.resize(cornerCount_ + 100);
    for (int i = 0; i < vertexCount; i++) {
        int x = vertexX[i], y = vertexY[i], z = vertexZ[i];
        view.apply(x, y, z);
        if (z < 50) return;
        const ScreenPoint point = {(x << 9) / z, (y << 9) / z};
        forCorners(i, [&point, &my](int corner) { my.points[corner] = point; });
    }
    for (int i = 0; i < triangleCount; i++) {
        const ScreenPoint& a = my.points[triangleA_[i]];
        const ScreenPoint& b = my.points[triangleB_[i]];
        const ScreenPoint& c = my.points[triangleC_[i]];
        if (!isNearTriangle(client.picks.x, client.picks.y, a.x, a.y, b.x, b.y, c.x, c.y)) continue;
        client.picks.keys.push_back(key);
        return;
    }
}

void GlModel::render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int) {
    if (cornerCount_ == 0) return;
    View view = {};
    bool mayPick;
    if (!isVisible(client, view, mayPick, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, y, z, client.preferences.viewDistance(), key > 0)) return;
    if (mayPick) {
        if (pickable) client.picks.keys.push_back(key);
        else pickTriangles(client, view, key);
    }
    glPushMatrix();
    glTranslatef((float)x, (float)y, (float)z);
    if (yaw != 0) glRotatef((float)yaw * DEGREES, 0.0f, 1.0f, 0.0f);
    drawBuffers(client);
    glPopMatrix();
}

void GlModel::draw(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int64_t) {
    if (cornerCount_ == 0) return;
    glPushMatrix();
    if (pitch != 0) glRotatef((float)pitch * DEGREES, 1.0f, 0.0f, 0.0f);
    glTranslatef((float)x, (float)y, (float)z);
    if (yaw != 0) glRotatef((float)yaw * DEGREES, 0.0f, 1.0f, 0.0f);
    if (roll != 0) glRotatef((float)-roll * DEGREES, 0.0f, 0.0f, 1.0f);
    drawBuffers(client);
    glPopMatrix();
}

Ref<SoftwareIndexedSprite> GlModel::createShadow(Client& client, const Ref<SoftwareIndexedSprite>& reusable) {
    GlModelWork::Hidden& my = *client.glModelWork.hidden;
    if (cornerCount_ == 0) return nullptr;
    const Bounds& box = bounds();
    const int lightX = client.atmosphere.lightX, lightZ = client.atmosphere.lightZ;
    // The higher up (the lower y), the farther it falls.
    const auto edge = [](int at, int y, int light) { return (at - (y * light >> 8)) >> 3; };
    const int minX = edge(box.minX, lightX > 0 ? box.maxY : box.minY, lightX);
    const int maxX = edge(box.maxX, lightX > 0 ? box.minY : box.maxY, lightX);
    const int minZ = edge(box.minZ, lightZ > 0 ? box.maxY : box.minY, lightZ);
    const int maxZ = edge(box.maxZ, lightZ > 0 ? box.minY : box.maxY, lightZ);
    const int width = maxX + 1 - minX, height = maxZ + 1 - minZ;
    Ref<SoftwareIndexedSprite> shadow = reusable;
    if (!shadow || shadow->pixels.length() < width * height) {
        shadow = makeRef<SoftwareIndexedSprite>(width, height);
    } else {
        shadow->innerWidth = shadow->width = width;
        shadow->innerHeight = shadow->height = height;
        shadow->clear();
    }
    shadow->xOffset = minX;
    shadow->yOffset = minZ;
    if ((int)my.points.size() < cornerCount_) my.points.resize(cornerCount_ + 100);
    for (int i = 0; i < vertexCount; i++) {
        const ScreenPoint point = {edge(vertexX[i], vertexY[i], lightX) - minX, edge(vertexZ[i], vertexY[i], lightZ) - minZ};
        forCorners(i, [&point, &my](int corner) { my.points[corner] = point; });
    }
    for (int i = 0; i < triangleCount; i++) {
        const ScreenPoint& a = my.points[triangleA_[i]];
        const ScreenPoint& b = my.points[triangleB_[i]];
        const ScreenPoint& c = my.points[triangleC_[i]];
        if ((a.x - b.x) * (b.y - c.y) - (b.y - a.y) * (c.x - b.x) <= 0) continue;
        Rasteriser::fillMask(shadow->pixels, width, {a.x, a.y, 0}, {b.x, b.y, 0}, {c.x, c.y, 0});
    }
    return shadow;
}

} // namespace rt4
