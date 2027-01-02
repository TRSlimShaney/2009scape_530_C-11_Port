#include "graphics/RawModel.h"

#include "client/Client.h"
#include "graphics/Rasteriser.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "cache/Js5.h"
#include "cache/MediaFiles.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Arrays.h"
#include "core/Buffer.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareModel.h"

namespace rt4 {

namespace {

// The part of a file that starts at "offset", which then moves on past it.
Buffer takePart(const Array<int8_t>& bytes, int& offset, int size) {
    Buffer part(bytes);
    part.offset = offset;
    offset += size;
    return part;
}

void decodeVertices(RawModel& model, Buffer& flags, Buffer& xs, Buffer& ys, Buffer& zs) {
    int x = 0, y = 0, z = 0;
    for (int i = 0; i < model.vertexCount; i++) {
        const int changed = flags.g1();
        if (changed & 1) x += xs.gsmart();
        if (changed & 2) y += ys.gsmart();
        if (changed & 4) z += zs.gsmart();
        model.vertexX.at(i) = x;
        model.vertexY.at(i) = y;
        model.vertexZ.at(i) = z;
    }
}

// Most triangles share an edge with the one before.
void decodeTriangles(RawModel& model, Buffer& types, Buffer& corners) {
    int a = 0, b = 0, c = 0;
    int last = 0;
    for (int i = 0; i < model.triangleCount; i++) {
        const int type = types.g1();
        if (type < 1 || type > 4) continue;
        if (type == 1) {
            a = last += corners.gsmart();
            b = last += corners.gsmart();
        } else if (type == 2) {
            b = c;
        } else if (type == 3) {
            a = c;
        } else {
            std::swap(a, b);
        }
        c = last += corners.gsmart();
        model.triangleA.at(i) = (uint16_t)a;
        model.triangleB.at(i) = (uint16_t)b;
        model.triangleC.at(i) = (uint16_t)c;
    }
}

void decodeCorners(TextureMapping& mapping, Buffer& in) {
    mapping.p = (int16_t)in.g2();
    mapping.m = (int16_t)in.g2();
    mapping.n = (int16_t)in.g2();
}

// What draws a model trusts it from here on.
void checkCorners(const RawModel& model) {
    const auto isVertex = [&](int vertex) { return vertex >= 0 && vertex < model.vertexCount; };
    for (int i = 0; i < model.triangleCount; i++) {
        if (!isVertex(model.triangleA.at(i)) || !isVertex(model.triangleB.at(i)) || !isVertex(model.triangleC.at(i))) throw Error("Bad corner of a triangle");
    }
    const int mappings = model.mappings ? model.mappings.length() : 0;
    for (int i = 0; i < mappings; i++) {
        const TextureMapping& mapping = model.mappings.at(i);
        if (mapping.type == TextureMapping::FLAT && (!isVertex(mapping.p) || !isVertex(mapping.m) || !isVertex(mapping.n))) throw Error("Bad corner of a texture");
    }
    if (!model.triangleMappings) return;
    for (const int8_t mapping : model.triangleMappings) {
        if (mapping != -1 && (mapping & 0xFF) >= mappings) throw Error("Bad texture mapping");
    }
}

void makeArrays(RawModel& model) {
    model.vertexX = Array<int>(model.vertexCount);
    model.vertexY = Array<int>(model.vertexCount);
    model.vertexZ = Array<int>(model.vertexCount);
    model.triangleA = Array<uint16_t>(model.triangleCount);
    model.triangleB = Array<uint16_t>(model.triangleCount);
    model.triangleC = Array<uint16_t>(model.triangleCount);
    model.triangleColors = Array<int16_t>(model.triangleCount);
}

} // namespace

RawModel::RawModel(const Array<int8_t>& bytes) {
    const int size = bytes.length();
    if (bytes.at(size - 1) == -1 && bytes.at(size - 2) == -1) decode(bytes);
    else decodeOld(bytes);
    checkCorners(*this);
}

RawModel::RawModel(int maxVertices, int maxTriangles) {
    vertexX = Array<int>(maxVertices);
    vertexY = Array<int>(maxVertices);
    vertexZ = Array<int>(maxVertices);
    triangleA = Array<uint16_t>(maxTriangles);
    triangleB = Array<uint16_t>(maxTriangles);
    triangleC = Array<uint16_t>(maxTriangles);
    triangleTypes = Array<int8_t>(maxTriangles);
    trianglePriorities = Array<int8_t>(maxTriangles);
    triangleAlpha = Array<int8_t>(maxTriangles);
    triangleColors = Array<int16_t>(maxTriangles);
    triangleTextures = Array<int16_t>(maxTriangles);
    triangleMappings = Array<int8_t>(maxTriangles);
    vertexBones = Array<int>(maxVertices);
    triangleBones = Array<int>(maxTriangles);
}

// Where the vertices of the joined model are. Not in the original, which looks through all of them for each corner.
class RawModel::Places {
public:
    explicit Places(int count) : next_((size_t)count) {
        size_t size = 16;
        while (size < (size_t)count) size *= 2;
        first_.assign(size, -1);
    }

    int& first(int x, int y, int z) { return first_[((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u) >> 7 & (first_.size() - 1)]; }
    int& next(int vertex) { return next_[(size_t)vertex]; }

private:
    std::vector<int> first_, next_;  // of those with the same hash; -1 after the last
};

RawModel::RawModel(ArrayView<const Ref<RawModel>> models, int count) {
    bool types = false, priorities = false, alpha = false, bones = false, textures = false, mapped = false;
    int mappingCount = 0;
    priority = -1;
    for (int i = 0; i < count; i++) {
        const RawModel* const model = models.at(i).get();
        if (!model) continue;
        vertexCount += model->vertexCount;
        triangleCount += model->triangleCount;
        mappingCount += model->mappings ? model->mappings.length() : 0;
        if (model->trianglePriorities) {
            priorities = true;
        } else {
            if (priority == -1) priority = model->priority;
            if (priority != model->priority) priorities = true;
        }
        types |= (bool)model->triangleTypes;
        alpha |= (bool)model->triangleAlpha;
        bones |= (bool)model->triangleBones;
        textures |= (bool)model->triangleTextures;
        mapped |= (bool)model->triangleMappings;
    }
    makeArrays(*this);
    vertexBones = Array<int>(vertexCount);
    vertexSources = Array<int16_t>(vertexCount);
    triangleSources = Array<int16_t>(triangleCount);
    if (types) triangleTypes = Array<int8_t>(triangleCount);
    if (priorities) trianglePriorities = Array<int8_t>(triangleCount);
    if (alpha) triangleAlpha = Array<int8_t>(triangleCount);
    if (bones) triangleBones = Array<int>(triangleCount);
    if (textures) triangleTextures = Array<int16_t>(triangleCount);
    if (mapped) triangleMappings = Array<int8_t>(triangleCount);
    if (mappingCount > 0) mappings = Array<TextureMapping>(mappingCount);

    Places places(vertexCount);
    vertexCount = 0;
    triangleCount = 0;
    mappingCount = 0;
    for (int i = 0; i < count; i++) {
        if (!models.at(i)) continue;
        const RawModel& model = *models.at(i);
        const int16_t source = (int16_t)shl(1, i);
        for (int j = 0; j < model.triangleCount; j++) {
            const int t = triangleCount++;
            if (model.triangleTypes) triangleTypes.at(t) = model.triangleTypes.at(j);
            if (priorities) trianglePriorities.at(t) = model.trianglePriorities ? model.trianglePriorities.at(j) : model.priority;
            if (model.triangleAlpha) triangleAlpha.at(t) = model.triangleAlpha.at(j);
            if (model.triangleBones) triangleBones.at(t) = model.triangleBones.at(j);
            if (textures) triangleTextures.at(t) = model.triangleTextures ? model.triangleTextures.at(j) : (int16_t)-1;
            if (mapped) {
                const bool own = !model.triangleMappings || model.triangleMappings.at(j) == -1;
                triangleMappings.at(t) = own ? (int8_t)-1 : (int8_t)(model.triangleMappings.at(j) + mappingCount);
            }
            triangleColors.at(t) = model.triangleColors.at(j);
            triangleSources.at(t) = source;
            triangleA.at(t) = (uint16_t)addVertex(places, model, model.triangleA.at(j), source);
            triangleB.at(t) = (uint16_t)addVertex(places, model, model.triangleB.at(j), source);
            triangleC.at(t) = (uint16_t)addVertex(places, model, model.triangleC.at(j), source);
        }
        for (int j = 0; model.mappings && j < model.mappings.length(); j++) {
            TextureMapping& mapping = mappings[mappingCount++];
            mapping = model.mappings[j];
            if (mapping.type == TextureMapping::FLAT) {
                mapping.p = (int16_t)addVertex(places, model, mapping.p, source);
                mapping.m = (int16_t)addVertex(places, model, mapping.m, source);
                mapping.n = (int16_t)addVertex(places, model, mapping.n, source);
            }
            mapping.shiftU = mapping.shiftV = 0;  // the game loses these
        }
    }
    // Not in the original: gives back the room for the vertices that several triangles share.
    if (vertexCount == vertexX.length()) return;
    for (Array<int>* const values : {&vertexX, &vertexY, &vertexZ, &vertexBones}) *values = copyOf(*values, vertexCount);
    vertexSources = copyOf(vertexSources, vertexCount);
}

int RawModel::addVertex(Places& places, const RawModel& from, int vertex, int16_t source) {
    const int x = from.vertexX.at(vertex), y = from.vertexY.at(vertex), z = from.vertexZ.at(vertex);
    int& first = places.first(x, y, z);
    for (int i = first; i != -1; i = places.next(i)) {
        if (vertexX.at(i) == x && vertexY.at(i) == y && vertexZ.at(i) == z) {
            vertexSources.at(i) |= source;
            return i;
        }
    }
    const int added = vertexCount++;
    places.next(added) = first;
    first = added;
    vertexX.at(added) = x;
    vertexY.at(added) = y;
    vertexZ.at(added) = z;
    vertexSources.at(added) = source;
    if (from.vertexBones) vertexBones.at(added) = from.vertexBones.at(vertex);
    return added;
}

Ref<RawModel> RawModel::create(Js5& archive, int id) {
    MediaFiles* const media = archive.media();
    const int source = media == nullptr ? 0 : archive.getGroupChecksum(id);
    if (media != nullptr) {
        const Array<int8_t> kept = media->read(MediaFiles::MODEL, id, source);
        if (kept) {
            MediaBytes from(kept);
            return makeRef<RawModel>(from);
        }
    }
    const Array<int8_t> bytes = archive.fetchFile(id, 0);
    if (!bytes) return nullptr;
    const Ref<RawModel> model = makeRef<RawModel>(bytes);
    if (media != nullptr && model->canBeKept()) {
        MediaBytes out;
        model->exchange(out);
        media->write(MediaFiles::MODEL, id, source, out.bytes.data(), (int)out.bytes.size());
    }
    return model;
}

bool RawModel::canBeKept() const {
    const auto isShort = [](int value) { return value == (int16_t)value; };
    for (const Array<int>* const values : {&vertexX, &vertexY, &vertexZ, &vertexBones, &triangleBones})
        if (*values && !std::all_of(values->begin(), values->end(), isShort)) return false;
    return true;
}

// Reads or writes, so that the two can't differ.
void RawModel::exchange(MediaBytes& with) {
    enum { TYPES = 1, PRIORITIES = 2, ALPHA = 4, TEXTURES = 8, MAPPINGS = 16, TRIANGLE_BONES = 32, VERTEX_BONES = 64 };
    int32_t counts[5] = {vertexCount, triangleCount, mappings ? mappings.length() : 0, priority,
                         (triangleTypes ? TYPES : 0) | (trianglePriorities ? PRIORITIES : 0) | (triangleAlpha ? ALPHA : 0) | (triangleTextures ? TEXTURES : 0) |
                         (triangleMappings ? MAPPINGS : 0) | (triangleBones ? TRIANGLE_BONES : 0) | (vertexBones ? VERTEX_BONES : 0)};
    with.all(counts, 5);
    vertexCount = counts[0];
    triangleCount = counts[1];
    priority = (int8_t)counts[3];
    const int has = counts[4];
    with.allAs<int16_t>(vertexX, vertexCount);
    with.allAs<int16_t>(vertexY, vertexCount);
    with.allAs<int16_t>(vertexZ, vertexCount);
    if (has & VERTEX_BONES) with.allAs<int16_t>(vertexBones, vertexCount);
    for (Array<uint16_t>* const values : {&triangleA, &triangleB, &triangleC}) with.all(*values, triangleCount);
    with.all(triangleColors, triangleCount);
    if (has & TYPES) with.all(triangleTypes, triangleCount);
    if (has & PRIORITIES) with.all(trianglePriorities, triangleCount);
    if (has & ALPHA) with.all(triangleAlpha, triangleCount);
    if (has & TEXTURES) with.all(triangleTextures, triangleCount);
    if (has & MAPPINGS) with.all(triangleMappings, triangleCount);
    if (has & TRIANGLE_BONES) with.allAs<int16_t>(triangleBones, triangleCount);
    if (counts[2] > 0) with.all(mappings, counts[2]);
}

// The size of each part follows from the numbers at the end of the file.
void RawModel::decode(const Array<int8_t>& bytes) {
    Buffer sizes(bytes);
    sizes.offset = bytes.length() - 23;
    vertexCount = sizes.g2();
    triangleCount = sizes.g2();
    const int mappingCount = sizes.g1();
    const bool hasTypes = sizes.g1() & 1;  // 2: particles follow, which this client has none of
    const int allPriority = sizes.g1();    // 255: each has its own
    const bool hasAlpha = sizes.g1() == 1;
    const bool hasTriangleBones = sizes.g1() == 1;
    const bool hasTextures = sizes.g1() == 1;
    const bool hasVertexBones = sizes.g1() == 1;
    const int xSize = sizes.g2();
    const int ySize = sizes.g2();
    const int zSize = sizes.g2();
    const int cornersSize = sizes.g2();
    const int triangleMappingsSize = sizes.g2();

    makeArrays(*this);
    int offset = 0;
    int flatCount = 0, shapedCount = 0, cubeCount = 0;
    if (mappingCount > 0) {
        mappings = Array<TextureMapping>(mappingCount);
        Buffer types = takePart(bytes, offset, mappingCount);
        for (TextureMapping& mapping : mappings) {
            mapping.type = types.g1b();
            if (mapping.type == TextureMapping::FLAT) flatCount++;
            else if (mapping.type >= TextureMapping::CYLINDER && mapping.type <= TextureMapping::SPHERE) shapedCount++;
            if (mapping.type == TextureMapping::CUBE) cubeCount++;
        }
    }
    Buffer vertexFlags = takePart(bytes, offset, vertexCount);
    Buffer types = takePart(bytes, offset, hasTypes ? triangleCount : 0);
    Buffer cornerTypes = takePart(bytes, offset, triangleCount);
    Buffer priorities = takePart(bytes, offset, allPriority == 255 ? triangleCount : 0);
    Buffer bones = takePart(bytes, offset, hasTriangleBones ? triangleCount : 0);
    Buffer ofVertices = takePart(bytes, offset, hasVertexBones ? vertexCount : 0);
    Buffer alphas = takePart(bytes, offset, hasAlpha ? triangleCount : 0);
    Buffer corners = takePart(bytes, offset, cornersSize);
    Buffer textures = takePart(bytes, offset, hasTextures ? triangleCount * 2 : 0);
    Buffer textureMappings = takePart(bytes, offset, triangleMappingsSize);
    Buffer colors = takePart(bytes, offset, triangleCount * 2);
    Buffer xs = takePart(bytes, offset, xSize);
    Buffer ys = takePart(bytes, offset, ySize);
    Buffer zs = takePart(bytes, offset, zSize);
    Buffer flatCorners = takePart(bytes, offset, flatCount * 6);
    Buffer axes = takePart(bytes, offset, shapedCount * 6);
    Buffer scales = takePart(bytes, offset, shapedCount * 6);
    Buffer rotations = takePart(bytes, offset, shapedCount);
    Buffer directions = takePart(bytes, offset, shapedCount);
    Buffer shifts = takePart(bytes, offset, shapedCount + cubeCount * 2);

    decodeVertices(*this, vertexFlags, xs, ys, zs);
    if (hasVertexBones) {
        vertexBones = Array<int>(vertexCount);
        for (int& bone : vertexBones) bone = ofVertices.g1();
    }
    for (int16_t& color : triangleColors) color = (int16_t)colors.g2();
    if (hasTypes) {
        triangleTypes = Array<int8_t>(triangleCount);
        for (int8_t& type : triangleTypes) type = types.g1b();
    }
    if (allPriority == 255) {
        trianglePriorities = Array<int8_t>(triangleCount);
        for (int8_t& each : trianglePriorities) each = priorities.g1b();
    } else {
        priority = (int8_t)allPriority;
    }
    if (hasAlpha) {
        triangleAlpha = Array<int8_t>(triangleCount);
        for (int8_t& alpha : triangleAlpha) alpha = alphas.g1b();
    }
    if (hasTriangleBones) {
        triangleBones = Array<int>(triangleCount);
        for (int& bone : triangleBones) bone = bones.g1();
    }
    if (hasTextures) {
        triangleTextures = Array<int16_t>(triangleCount);
        for (int16_t& texture : triangleTextures) texture = (int16_t)(textures.g2() - 1);
        if (mappingCount > 0) {
            triangleMappings = Array<int8_t>(triangleCount);
            for (int i = 0; i < triangleCount; i++) {
                triangleMappings.at(i) = triangleTextures.at(i) == -1 ? (int8_t)-1 : (int8_t)(textureMappings.g1() - 1);
            }
        }
    }
    decodeTriangles(*this, cornerTypes, corners);
    for (int i = 0; i < mappingCount; i++) {
        TextureMapping& mapping = mappings[i];
        if (mapping.type == TextureMapping::FLAT) {
            decodeCorners(mapping, flatCorners);
        } else if (mapping.type >= TextureMapping::CYLINDER && mapping.type <= TextureMapping::SPHERE) {
            decodeCorners(mapping, axes);
            mapping.scaleX = (int16_t)scales.g2();
            mapping.scaleY = (int16_t)scales.g2();
            mapping.scaleZ = (int16_t)scales.g2();
            mapping.rotation = rotations.g1b();
            mapping.direction = directions.g1b();
            mapping.shift = shifts.g1b();
            if (mapping.type == TextureMapping::CUBE) {
                mapping.shiftU = shifts.g1b();
                mapping.shiftV = shifts.g1b();
            }
        }
    }
}

void RawModel::decodeOld(const Array<int8_t>& bytes) {
    Buffer sizes(bytes);
    sizes.offset = bytes.length() - 18;
    vertexCount = sizes.g2();
    triangleCount = sizes.g2();
    const int mappingCount = sizes.g1();
    const bool hasFlags = sizes.g1() == 1;
    const int allPriority = sizes.g1();
    const bool hasAlpha = sizes.g1() == 1;
    const bool hasTriangleBones = sizes.g1() == 1;
    const bool hasVertexBones = sizes.g1() == 1;
    const int xSize = sizes.g2();
    const int ySize = sizes.g2();
    const int zSize = sizes.g2();
    const int cornersSize = sizes.g2();

    int offset = 0;
    Buffer vertexFlags = takePart(bytes, offset, vertexCount);
    Buffer cornerTypes = takePart(bytes, offset, triangleCount);
    Buffer priorities = takePart(bytes, offset, allPriority == 255 ? triangleCount : 0);
    Buffer bones = takePart(bytes, offset, hasTriangleBones ? triangleCount : 0);
    Buffer flags = takePart(bytes, offset, hasFlags ? triangleCount : 0);
    Buffer ofVertices = takePart(bytes, offset, hasVertexBones ? vertexCount : 0);
    Buffer alphas = takePart(bytes, offset, hasAlpha ? triangleCount : 0);
    Buffer corners = takePart(bytes, offset, cornersSize);
    Buffer colors = takePart(bytes, offset, triangleCount * 2);
    Buffer flatCorners = takePart(bytes, offset, mappingCount * 6);
    Buffer xs = takePart(bytes, offset, xSize);
    Buffer ys = takePart(bytes, offset, ySize);
    Buffer zs = takePart(bytes, offset, zSize);

    makeArrays(*this);
    decodeVertices(*this, vertexFlags, xs, ys, zs);
    if (hasVertexBones) {
        vertexBones = Array<int>(vertexCount);
        for (int& bone : vertexBones) bone = ofVertices.g1();
    }
    for (int16_t& color : triangleColors) color = (int16_t)colors.g2();
    bool anyFlat = false, anyTexture = false;
    if (hasFlags) {
        triangleTypes = Array<int8_t>(triangleCount);
        triangleMappings = Array<int8_t>(triangleCount);
        triangleTextures = Array<int16_t>(triangleCount);
        for (int i = 0; i < triangleCount; i++) {
            const int flag = flags.g1();
            triangleTypes.at(i) = flag & 1 ? FLAT : SMOOTH;
            anyFlat |= (flag & 1) != 0;
            if (flag & 2) {
                triangleMappings.at(i) = (int8_t)(flag >> 2);
                triangleTextures.at(i) = triangleColors.at(i);
                triangleColors.at(i) = 127;
                anyTexture |= triangleTextures.at(i) != -1;
            } else {
                triangleMappings.at(i) = -1;
                triangleTextures.at(i) = -1;
            }
        }
    }
    if (allPriority == 255) {
        trianglePriorities = Array<int8_t>(triangleCount);
        for (int8_t& each : trianglePriorities) each = priorities.g1b();
    } else {
        priority = (int8_t)allPriority;
    }
    if (hasAlpha) {
        triangleAlpha = Array<int8_t>(triangleCount);
        for (int8_t& alpha : triangleAlpha) alpha = alphas.g1b();
    }
    if (hasTriangleBones) {
        triangleBones = Array<int>(triangleCount);
        for (int& bone : triangleBones) bone = bones.g1();
    }
    decodeTriangles(*this, cornerTypes, corners);
    if (mappingCount > 0) {
        mappings = Array<TextureMapping>(mappingCount);
        for (TextureMapping& mapping : mappings) decodeCorners(mapping, flatCorners);
    }
    if (hasFlags) {
        // A mapping by the triangle's own corners needn't be one.
        bool anyMapping = false;
        for (int i = 0; i < triangleCount; i++) {
            if (triangleMappings.at(i) == -1) continue;
            const TextureMapping& mapping = mappings.at(triangleMappings.at(i) & 0xFF);
            if ((mapping.p & 0xFFFF) == triangleA.at(i) && (mapping.m & 0xFFFF) == triangleB.at(i) && (mapping.n & 0xFFFF) == triangleC.at(i)) {
                triangleMappings.at(i) = -1;
            } else {
                anyMapping = true;
            }
        }
        if (!anyMapping) triangleMappings = nullptr;
    }
    if (!anyTexture) triangleTextures = nullptr;
    if (!anyFlat) triangleTypes = nullptr;
}

Ref<RawModel> RawModel::copy(bool shareVertices, bool shareColors, bool shareTextures) const {
    const Ref<RawModel> copy = makeRef<RawModel>(*this);
    if (!shareVertices) {
        copy->vertexX = vertexX.clone();
        copy->vertexY = vertexY.clone();
        copy->vertexZ = vertexZ.clone();
    }
    if (!shareColors) copy->triangleColors = triangleColors.clone();
    if (!shareTextures) copy->triangleTextures = copyOf(triangleTextures);
    return copy;
}

Ref<RawModel> RawModel::copyForMerging() const {
    const Ref<RawModel> copy = makeRef<RawModel>(*this);
    copy->triangleTypes = copyOf(triangleTypes);  // some become HIDDEN
    copy->mergedNormals = nullptr;
    return copy;
}

Ref<RawModel> RawModel::copyOnTerrain(int skew, int amount, const HeightMap& heights, const HeightMap* above, int x, int y, int z) {
    if (!isOnSlope(skew, bounds(), heights, above, x, y, z)) return Ref<RawModel>(this);
    const Ref<RawModel> copy = makeRef<RawModel>(*this);
    if (skew == hillskew::TILT) {
        copy->vertexX = vertexX.clone();
        copy->vertexY = vertexY.clone();
        copy->vertexZ = vertexZ.clone();
        // The original game tilts this model and not the copy, so it stands straight; kept as it was.
        tiltToTerrain(heights, x, y, z, (amount & 0xFF) * 4, (amount >> 8 & 0xFF) * 4);
        return copy;
    }
    copy->vertexY = Array<int>(vertexCount);
    copy->skewToTerrain(skew, amount, bounds(), vertexY, heights, above, x, y, z);
    copy->vertexNormals = vertexNormals;  // still those of level ground
    copy->mergedNormals = mergedNormals;
    copy->triangleNormals = triangleNormals;
    return copy;
}

int RawModel::addGroundVertex(int x, int z) {
    for (int i = 0; i < vertexCount; i++) {
        if (vertexX.at(i) == x && vertexY.at(i) == 0 && vertexZ.at(i) == z) return i;
    }
    vertexX.at(vertexCount) = x;
    vertexZ.at(vertexCount) = z;
    return vertexCount++;
}

void RawModel::addTriangle(int a, int b, int c, int16_t color, int8_t alpha) {
    triangleA.at(triangleCount) = (uint16_t)a;
    triangleB.at(triangleCount) = (uint16_t)b;
    triangleC.at(triangleCount) = (uint16_t)c;
    triangleTypes.at(triangleCount) = FLAT;
    triangleMappings.at(triangleCount) = -1;
    triangleColors.at(triangleCount) = color;
    triangleTextures.at(triangleCount) = -1;
    triangleAlpha.at(triangleCount) = alpha;
    triangleCount++;
}

void RawModel::mirrorZ() {
    for (int i = 0; i < vertexCount; i++) vertexZ.at(i) = -vertexZ.at(i);
    for (int i = 0; i < triangleCount; i++) std::swap(triangleA.at(i), triangleC.at(i));
    verticesChanged();
}

void RawModel::recolor(int16_t from, int16_t to) {
    std::replace(triangleColors.begin(), triangleColors.begin() + triangleCount, from, to);
}

void RawModel::retexture(int16_t from, int16_t to) {
    if (triangleTextures) std::replace(triangleTextures.begin(), triangleTextures.begin() + triangleCount, from, to);
}

void RawModel::removeBones() {
    vertexBones = nullptr;
    triangleBones = nullptr;
}

void RawModel::verticesChanged() {
    Mesh::verticesChanged();
    vertexNormals = nullptr;
    mergedNormals = nullptr;
    triangleNormals = nullptr;
}

void RawModel::calculateNormals() {
    if (vertexNormals) return;
    vertexNormals = Array<Normal>(vertexCount);
    if (triangleCount <= 0) return;
    for (const Array<uint16_t>& corners : {triangleA, triangleB, triangleC}) corners.at(triangleCount - 1);  // throws if there are fewer
    if (triangleTypes) triangleTypes.at(triangleCount - 1);
    const uint16_t *const cornersA = triangleA.data(), *const cornersB = triangleB.data(), *const cornersC = triangleC.data();
    const int *const allX = vertexX.data(), *const allY = vertexY.data(), *const allZ = vertexZ.data();
    const int8_t* const types = triangleTypes.data();
    Normal* const normals = vertexNormals.data();
    const int vertices = std::min(std::min(vertexX.length(), vertexY.length()), vertexZ.length());
    for (int i = 0; i < triangleCount; i++) {
        const int a = cornersA[i], b = cornersB[i], c = cornersC[i], last = std::max(std::max(a, b), c);
        if (last >= vertices) throwIndexOutOfBounds(last);
        const Wrapping abX = allX[b] - allX[a], abY = allY[b] - allY[a], abZ = allZ[b] - allZ[a];
        const Wrapping acX = allX[c] - allX[a], acY = allY[c] - allY[a], acZ = allZ[c] - allZ[a];
        int x = abY * acZ - acY * abZ;
        int y = abZ * acX - acZ * abX;
        int z = abX * acY - acX * abY;
        while (x > 8192 || y > 8192 || z > 8192 || x < -8192 || y < -8192 || z < -8192) {
            x >>= 1;
            y >>= 1;
            z >>= 1;
        }
        const int8_t type = types != nullptr ? types[i] : SMOOTH;
        if (type != SMOOTH && type != FLAT) continue;
        const Divider byLength(std::max(1, wholeRoot(x * x + y * y + z * z)));
        Normal normal;
        normal.x = byLength(x * 256);
        normal.y = byLength(y * 256);
        normal.z = byLength(z * 256);
        if (type == SMOOTH) {
            if (last >= vertexCount) throwIndexOutOfBounds(last);
            normal.faces = 1;
            normals[a].add(normal);
            normals[b].add(normal);
            normals[c].add(normal);
        } else if (type == FLAT) {
            if (!triangleNormals) triangleNormals = Array<Normal>(triangleCount);
            triangleNormals.at(i) = normal;
        }
    }
}

void RawModel::mergeNormals(Client& client, Ref<Entity> entity, int offsetX, int offsetY, int offsetZ, bool hideShared) {
    const Ref<RawModel> kept = castRef<RawModel>(entity);
    RawModel& other = *kept;
    const Bounds &box = other.bounds(), &own = bounds();
    // Most only stand beside each other.
    if (own.minX - offsetX > box.maxX || own.maxX - offsetX < box.minX || own.minY - offsetY > box.maxY || own.maxY - offsetY < box.minY || own.minZ - offsetZ > box.maxZ || own.maxZ - offsetZ < box.minZ) return;
    other.calculateNormals();
    std::vector<char>& shared = client.rasteriser.sharedVertices;
    std::vector<char>& otherShared = client.rasteriser.otherSharedVertices;
    shared.assign(vertexCount, 0);
    otherShared.assign(other.vertexCount, 0);
    int count = 0;
    const int* const otherX = other.vertexX.data();
    const int* const otherY = other.vertexY.data();
    const int* const otherZ = other.vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        const Normal& normal = vertexNormals.at(i);
        if (normal.faces == 0) continue;
        const int x = vertexX.at(i) - offsetX, y = vertexY.at(i) - offsetY, z = vertexZ.at(i) - offsetZ;
        if (y < box.minY || y > box.maxY || x < box.minX || x > box.maxX || z < box.minZ || z > box.maxZ) continue;
        for (int j = 0; j < other.vertexCount; j++) {
            if (otherX[j] != x || otherZ[j] != z || otherY[j] != y) continue;
            const Normal& otherNormal = other.vertexNormals.at(j);
            if (otherNormal.faces == 0) continue;
            if (!mergedNormals) mergedNormals = vertexNormals.clone();
            if (!other.mergedNormals) other.mergedNormals = other.vertexNormals.clone();
            mergedNormals.at(i).add(otherNormal);
            other.mergedNormals.at(j).add(normal);
            shared[i] = 1;
            otherShared[j] = 1;
            count++;
        }
    }
    if (count < 3 || !hideShared) return;
    // What lies between two models can't be seen.
    const auto hide = [](RawModel& model, const std::vector<char>& isShared) {
        for (int i = 0; i < model.triangleCount; i++) {
            if (!isShared[model.triangleA.at(i)] || !isShared[model.triangleB.at(i)] || !isShared[model.triangleC.at(i)]) continue;
            if (!model.triangleTypes) model.triangleTypes = Array<int8_t>(model.triangleCount);
            model.triangleTypes.at(i) = HIDDEN;
        }
    };
    hide(*this, shared);
    hide(other, otherShared);
}

Ref<Model> RawModel::createModel(Client& client, int ambient, int contrast, int lightX, int lightY, int lightZ) {
    if (!client.gl.enabled) return makeRef<SoftwareModel>(client, *this, ambient, contrast, lightX, lightY, lightZ);
    const Ref<GlModel> model = makeRef<GlModel>(client, *this, ambient, contrast, true);
    model->createBones();
    return model;
}

Ref<Entity> RawModel::createModel(Client& client) { return createModel(client, ambient, contrast, -50, -10, -50); }

Ref<SoftwareModel> RawModel::createSoftwareModel(Client& client, int ambient, int contrast) {
    return makeRef<SoftwareModel>(client, *this, ambient, contrast, -50, -10, -50);
}

} // namespace rt4
