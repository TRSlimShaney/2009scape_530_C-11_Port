#include "world/LocModels.h"

#include <cstdint>

#include "client/client.h"
#include "config/Animation.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/ObjectCache.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/RawModel.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareModel.h"
#include "world/MapLocs.h"

namespace rt4 {

namespace {

struct StillModel : Object {
    explicit StillModel(const LocModel& model) : model(model) {}
    const LocModel model;
};

ObjectCache<Ref<Entity>> s_sources(500);  // by what they are made of; for SD each is a RawModel, for HD a GlModel
ObjectCache<Ref<Object>> s_still(30);     // by keyOf; on level ground
ObjectCache<Ref<Entity>> s_moving(50);    // the same, before they move

int64_t keyOf(const LocType& type, int shape, int rotation) { return (int64_t)((type.id << 10) + rotation + (type.shapes == nullptr ? 0 : shape << 3)); }

// These have a turn of an eighth, too.
bool isDiagonalScenery(int shape, int rotation) { return shape == LocType::CENTREPIECE_STRAIGHT && rotation > 3; }
bool isDiagonalDecor(int shape, int rotation) { return shape == LocType::WALLDECOR_STRAIGHT_XOFFSET && rotation > 3; }
bool isMirrored(const LocType& type, int shape, int rotation) { return type.mirror != (shape == LocType::WALL_L && rotation > 3); }

int ambientOf(const LocType& type) { return type.ambient + 64; }
int contrastOf(const LocType& type) { return type.contrast * 5 + 768; }

// The models it is made of; none if it doesn't have this shape
Array<int> modelsOf(const LocType& type, int shape) {
    if (type.shapes == nullptr) return shape == LocType::CENTREPIECE_STRAIGHT && type.models != nullptr ? type.models : Array<int>(0);
    for (int i = 0; i < type.shapes.length(); i++) {
        if (type.shapes[i] == shape) return Array<int>{type.models[i]};
    }
    return Array<int>(0);
}

// load(id) may return null, and then there is no model.
template <typename Load>
Ref<RawModel> putTogether(const Array<int>& ids, Load load) {
    const int count = ids.length();
    Array<Ref<RawModel>> parts(count);
    for (int i = 0; i < count; i++) {
        parts[i] = load(ids[i]);
        if (parts[i] == nullptr) return nullptr;
    }
    return count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
}

bool isResized(const LocType& type) { return type.resizex != 128 || type.resizey != 128 || type.resizez != 128; }
bool isMoved(const LocType& type) { return type.xoff != 0 || type.yoff != 0 || type.zoff != 0; }

Ref<RawModel> makeRawModel(const LocType& type, int shape, int rotation) {
    const Array<int> ids = modelsOf(type, shape);
    if (ids.length() == 0) return nullptr;
    const bool isMirror = isMirrored(type, shape, rotation);
    const Ref<RawModel> source = putTogether(ids, [&](int id) {
        const int64_t key = id + (isMirror ? 65536 : 0);
        Ref<RawModel> part = castRef<RawModel>(s_sources.get(key));
        if (part == nullptr) {
            part = RawModel::create(LocTypeList::modelsArchive, id & 0xFFFF);
            if (part == nullptr) return part;
            if (isMirror) part->mirrorZ();
            s_sources.put(part, key);
        }
        return part;
    });
    if (source == nullptr) return nullptr;

    const Ref<RawModel> model = source->copy(rotation == 0 && !isResized(type) && !isMoved(type), type.recol_s == nullptr, type.retex_s == nullptr);
    if (isDiagonalDecor(shape, rotation)) {
        model->rotateY(256);
        model->translate(45, 0, -45);
    }
    switch (rotation & 3) {
        case 1: model->rotateCounterClockwise(); break;
        case 2: model->rotate180(); break;
        case 3: model->rotateClockwise(); break;
        default: break;
    }
    for (int i = 0; type.recol_s != nullptr && i < type.recol_s.length(); i++) {
        const bool usesPalette = type.recol_p != nullptr && i < type.recol_p.length();
        model->recolor(type.recol_s[i], usesPalette ? client::locRecolorPalette[type.recol_p[i] & 0xFF] : type.recol_d[i]);
    }
    for (int i = 0; type.retex_s != nullptr && i < type.retex_s.length(); i++) model->retexture(type.retex_s[i], type.retex_d[i]);
    if (isResized(type)) model->resize(type.resizex, type.resizey, type.resizez);
    if (isMoved(type)) model->translate(type.xoff, type.yoff, type.zoff);
    return model;
}

Ref<GlModel> makeGlModel(const LocType& type, int shape, int rotation, bool moves) {
    const Array<int> ids = modelsOf(type, shape);
    if (ids.length() == 0) return nullptr;
    const int ambient = ambientOf(type), contrast = contrastOf(type);
    int64_t key = 0;
    for (const int id : ids) key = key * INT64_C(67783) + id;
    if (moves) key = type.shapes == nullptr ? ~key : key + 65536;
    Ref<GlModel> source = castRef<GlModel>(s_sources.get(key));
    if (source == nullptr) {
        const Ref<RawModel> raw = putTogether(ids, [](int id) { return RawModel::create(LocTypeList::modelsArchive, id & 0xFFFF); });
        if (raw == nullptr) return nullptr;
        source = makeRef<GlModel>(*raw, ambient, contrast, moves);
        s_sources.put(source, key);
    }

    const bool isMirror = isMirrored(type, shape, rotation);
    GlModel::Changes changes;
    changes.horizontal = rotation != 0 || type.resizex != 128 || type.resizez != 128 || type.xoff != 0 || type.zoff != 0 || isMirror;
    changes.vertical = type.resizey != 128 || type.yoff != 0;
    changes.colors = type.recol_s != nullptr;
    changes.textures = type.retex_s != nullptr;
    changes.triangles = isMirror;
    changes.normals = rotation != 0 || isMirror;
    changes.ambient = source->ambient() != ambient;
    changes.contrast = source->contrast() != contrast;
    const Ref<GlModel> model = source->copyWith(changes);
    if (isMirror) model->mirrorZ();
    if (isDiagonalDecor(shape, rotation)) {
        model->rotateEighth();
        model->translate(45, 0, -45);
    }
    model->turnQuarters(-rotation & 3, true);
    // Without the palette, as in the original
    for (int i = 0; type.recol_s != nullptr && i < type.recol_s.length(); i++) model->recolor(type.recol_s[i], type.recol_d[i]);
    for (int i = 0; type.retex_s != nullptr && i < type.retex_s.length(); i++) model->retexture(type.retex_s[i], type.retex_d[i]);
    if (isResized(type)) model->resize(type.resizex, type.resizey, type.resizez);
    if (isMoved(type)) model->translate(type.xoff, type.yoff, type.zoff);
    if (changes.ambient) model->setAmbient(ambient);
    if (changes.contrast) model->setContrast(contrast);
    return model;
}

LocModel getStillGl(const LocType& type, int shape, int rotation, const LocSite& site, const Array<Array<int>>& heightsAbove, bool merges, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow) {
    const int64_t key = keyOf(type, shape, rotation);
    Ref<StillModel> still = castRef<StillModel>(s_still.get(key));
    if (still == nullptr) {
        const Ref<GlModel> made = makeGlModel(type, shape, rotation, false);
        if (made == nullptr) return LocModel();
        if (isDiagonalScenery(shape, rotation)) made->rotateY(256);
        still = makeRef<StillModel>(LocModel{made, castsShadow ? made->createShadow(spareShadow) : Ref<SoftwareIndexedSprite>()});
        s_still.put(still, key);
    }
    const Ref<GlModel> level = castRef<GlModel>(still->model.entity);
    const bool isSkewed = type.hillskewType != hillskew::NONE;
    GlModel::Changes changes;
    changes.horizontal = type.hillskewType == hillskew::TILT;
    changes.vertical = isSkewed;
    changes.merges = merges;
    const Ref<GlModel> model = level->copyWith(changes);
    if (isSkewed) model->putOnTerrain(type.hillskewType, type.hillskewAmount, level->bounds(), site.heights, heightsAbove, site.fineX, site.height, site.fineY);
    int unneeded = GlModel::COLORS | GlModel::NORMALS | GlModel::BONES;
    if (type.interactable == 0) unneeded |= GlModel::TRIANGLES;
    if (type.interactable == 0 && !type.dynamic) unneeded |= GlModel::VERTICES;
    model->release(unneeded, false);
    model->isMergeable = merges;
    return {model, still->model.shadow};
}

Ref<Entity> getStillSoftware(const LocType& type, int shape, int rotation, const LocSite& site, const Array<Array<int>>& heightsAbove, bool merges) {
    const int64_t key = keyOf(type, shape, rotation) | (merges ? INT64_MIN : 0);
    Ref<Entity> level = castRef<Entity>(s_still.get(key));
    if (level == nullptr) {
        const Ref<RawModel> raw = makeRawModel(type, shape, rotation);
        if (raw == nullptr) return nullptr;
        raw->removeBones();
        if (isDiagonalScenery(shape, rotation)) raw->rotateY(256);
        if (merges) {
            raw->ambient = (int16_t)ambientOf(type);
            raw->contrast = (int16_t)contrastOf(type);
            raw->calculateNormals();
            level = raw;
        } else {
            level = makeRef<SoftwareModel>(*raw, ambientOf(type), contrastOf(type), -50, -10, -50);
        }
        s_still.put(level, key);
    }
    const bool isSkewed = type.hillskewType != hillskew::NONE;
    if (merges) {
        const Ref<RawModel> model = castRef<RawModel>(level)->copyForMerging();
        return isSkewed ? model->copyOnTerrain(type.hillskewType, type.hillskewAmount, site.heights, heightsAbove, site.fineX, site.height, site.fineY) : model;
    }
    if (!isSkewed) return level;
    return castRef<SoftwareModel>(level)->onTerrain(type.hillskewType, type.hillskewAmount, site.heights, heightsAbove, site.fineX, site.height, site.fineY, false);
}

} // namespace

LocModel LocModels::getStill(const LocType& type, int shape, int rotation, const LocSite& site, const Array<Array<int>>& heightsAbove, bool merges, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow) {
    merges &= type.computeVertexColors;
    if (GlRenderer::enabled) return getStillGl(type, shape, rotation, site, heightsAbove, merges, castsShadow, spareShadow);
    return {getStillSoftware(type, shape, rotation, site, heightsAbove, merges), nullptr};
}

LocModel LocModels::getMoving(const LocType& type, int shape, int rotation, const LocSite& site, const Array<Array<int>>& heightsAbove, const AnimationFrame& at, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow) {
    const bool isGl = GlRenderer::enabled;
    const int64_t key = keyOf(type, shape, rotation);
    Ref<Model> still = castRef<Model>(s_moving.get(key));
    if (still == nullptr) {
        if (isGl) {
            const Ref<GlModel> made = makeGlModel(type, shape, rotation, true);
            if (made == nullptr) return LocModel();
            made->createBones();
            made->release(0, true);
            still = made;
        } else {
            const Ref<RawModel> raw = makeRawModel(type, shape, rotation);
            if (raw == nullptr) return LocModel();
            still = makeRef<SoftwareModel>(*raw, ambientOf(type), contrastOf(type), -50, -10, -50);
        }
        s_moving.put(still, key);
    }
    Ref<Model> model = at.seq->animateLoc(still, at.frame, at.nextFrame, at.time, rotation);
    if (isDiagonalScenery(shape, rotation)) model->rotateY(256);
    LocModel result;
    if (isGl && castsShadow) result.shadow = castRef<GlModel>(model)->createShadow(spareShadow);
    if (type.hillskewType != hillskew::NONE) {
        if (isGl) castRef<GlModel>(model)->putOnTerrain(type.hillskewType, type.hillskewAmount, still->bounds(), site.heights, heightsAbove, site.fineX, site.height, site.fineY);
        else model = castRef<SoftwareModel>(model)->onTerrain(type.hillskewType, type.hillskewAmount, site.heights, heightsAbove, site.fineX, site.height, site.fineY, true);
    }
    result.entity = model;
    return result;
}

void LocModels::clear() {
    s_sources.clear();
    s_still.clear();
    s_moving.clear();
}

void LocModels::clean(int maxAge) {
    s_sources.clean(maxAge);
    s_still.clean(maxAge);
    s_moving.clean(maxAge);
}

void LocModels::removeOld() {
    s_sources.removeOld();
    s_still.removeOld();
    s_moving.removeOld();
}

} // namespace rt4
