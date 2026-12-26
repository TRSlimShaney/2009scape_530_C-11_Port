#include "config/LocType.h"

#include "cache/Js5.h"
#include "client/client.h"
#include "config/LocTypeList.h"
#include "config/SeqType.h"
#include "config/VarpDomain.h"
#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareModel.h"
#include "world/Entity.h"
#include "world/LocEntity.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

constexpr int LocType::WALL_STRAIGHT;
constexpr int LocType::WALL_DIAGONALCORNER;
constexpr int LocType::WALL_L;
constexpr int LocType::WALL_SQUARECORNER;
constexpr int LocType::WALL_DIAGONAL;
constexpr int LocType::WALLDECOR_STRAIGHT_XOFFSET;
constexpr int LocType::WALLDECOR_STRAIGHT_YOFFSET;
constexpr int LocType::WALLDECOR_DIAGONAL_XOFFSET;
constexpr int LocType::WALLDECOR_DIAGONAL_YOFFSET;
constexpr int LocType::WALLDECOR_DIAGONAL_BOTH;
constexpr int LocType::ROOF_STRAIGHT;
constexpr int LocType::ROOF_DIAGONAL_WITH_ROOFEDGE;
constexpr int LocType::ROOF_DIAGONAL;
constexpr int LocType::ROOF_L_CONCAVE;
constexpr int LocType::ROOF_L_CONVEX;
constexpr int LocType::ROOF_FLAT;
constexpr int LocType::ROOFEDGE_STRAIGHT;
constexpr int LocType::ROOFEDGE_DIAGONALCORNER;
constexpr int LocType::ROOFEDGE_L;
constexpr int LocType::ROOFEDGE_SQUARECORNER;
constexpr int LocType::CENTREPIECE_STRAIGHT;
constexpr int LocType::CENTREPIECE_DIAGONAL;
constexpr int LocType::GROUNDDECOR;
Array<Ref<RawModel>> LocType::tempModels = Array<Ref<RawModel>>(4);
Ref<LocEntity> LocType::tempLocEntity = makeRef<LocEntity>();

LocType::LocType() {
    name = "null";
    ops = Array<Text>(5);
}

LocType::~LocType() = default;

bool LocType::isReady(int shape) {
    if (shapes != nullptr) {
        for (int i = 0; i < shapes.length(); i++) {
            if (shape == shapes[i]) {
                return LocTypeList::modelsArchive->isFileReady(0, models[i] & 0xFFFF);
            }
        }
        return true;
    } else if (models == nullptr) {
        return true;
    } else if (shape == CENTREPIECE_STRAIGHT) {
        bool ready = true;
        for (int i = 0; i < models.length(); i++) {
            ready &= LocTypeList::modelsArchive->isFileReady(0, models[i] & 0xFFFF);
        }
        return ready;
    } else {
        return true;
    }
}

Ref<LocType> LocType::getMultiLoc() {
    int varpValue = -1;
    if (multiLocVarbit != -1) {
        varpValue = VarpDomain::getVarbit(multiLocVarbit);
    } else if (multiLocVarp != -1) {
        varpValue = VarpDomain::activeVarps[multiLocVarp];
    }
    if ((varpValue < 0) || (varpValue >= multiLocs.length() - 1) || (multiLocs[varpValue] == -1)) {
        int defaultLocId = multiLocs[multiLocs.length() - 1];
        return defaultLocId == -1 ? Ref<LocType>() : LocTypeList::get(defaultLocId);
    } else {
        return LocTypeList::get(multiLocs[varpValue]);
    }
}

Ref<RawModel> LocType::getRawModel(int rotation, int shape) {
    Ref<RawModel> rawModel = nullptr;
    bool mirrored = mirror;
    if (shape == 2 && rotation > 3) {
        mirrored = !mirrored;
    }
    int modelCount = 0;
    int i = 0;
    if (shapes == nullptr) {
        if (shape != 10) {
            return nullptr;
        }
        if (models == nullptr) {
            return nullptr;
        }
        modelCount = models.length();
        for (i = 0; i < modelCount; i++) {
            int modelId = models[i];
            if (mirrored) {
                modelId += 65536;
            }
            rawModel = castRef<RawModel>(LocTypeList::rawModelCache.get((int64_t)modelId));
            if (rawModel == nullptr) {
                rawModel = RawModel::create(LocTypeList::modelsArchive, modelId & 0xFFFF);
                if (rawModel == nullptr) {
                    return nullptr;
                }
                if (mirrored) {
                    rawModel->mirrorZ();
                }
                LocTypeList::rawModelCache.put(rawModel, (int64_t)modelId);
            }
            if (modelCount > 1) {
                tempModels[i] = rawModel;
            }
        }
        if (modelCount > 1) {
            rawModel = makeRef<RawModel>(tempModels, modelCount);
        }
    } else {
        modelCount = -1;
        for (i = 0; i < shapes.length(); i++) {
            if (shape == shapes[i]) {
                modelCount = i;
                break;
            }
        }
        if (modelCount == -1) {
            return nullptr;
        }
        i = models[modelCount];
        if (mirrored) {
            i += 65536;
        }
        rawModel = castRef<RawModel>(LocTypeList::rawModelCache.get((int64_t)i));
        if (rawModel == nullptr) {
            rawModel = RawModel::create(LocTypeList::modelsArchive, i & 0xFFFF);
            if (rawModel == nullptr) {
                return nullptr;
            }
            if (mirrored) {
                rawModel->mirrorZ();
            }
            LocTypeList::rawModelCache.put(rawModel, (int64_t)i);
        }
    }
    bool resized = false;
    resized = (resizex != 128) || (resizey != 128) || (resizez != 128);
    bool translated = false;
    translated = (xoff != 0) || (yoff != 0) || (zoff != 0);
    Ref<RawModel> copy = rawModel->copy(rotation == 0 && !resized && !translated, recol_s == nullptr, retex_s == nullptr);
    if (shape == 4 && rotation > 3) {
        copy->rotateY(256);
        copy->translate(45, 0, -45);
    }
    int rotationQuadrant = rotation & 0x3;
    if (rotationQuadrant == 1) {
        copy->rotateCounterClockwise();
    } else if (rotationQuadrant == 2) {
        copy->rotate180();
    } else if (rotationQuadrant == 3) {
        copy->rotateClockwise();
    }
    int j = 0;
    if (recol_s != nullptr) {
        for (j = 0; j < recol_s.length(); j++) {
            if ((recol_p == nullptr) || (recol_p.length() <= j)) {
                copy->recolor(recol_s[j], recol_d[j]);
            } else {
                copy->recolor(recol_s[j], client::locRecolorPalette[recol_p[j] & 0xFF]);
            }
        }
    }
    if (retex_s != nullptr) {
        for (j = 0; j < retex_s.length(); j++) {
            copy->retexture(retex_s[j], retex_d[j]);
        }
    }
    if (resized) {
        copy->resize(resizex, resizey, resizez);
    }
    if (translated) {
        copy->translate(xoff, yoff, zoff);
    }
    return copy;
}

void LocType::postDecode() {
    if (interactable == -1) {
        interactable = 0;
        if (models != nullptr && ((shapes == nullptr) || (shapes[0] == CENTREPIECE_STRAIGHT))) {
            interactable = 1;
        }
        for (int i = 0; i < 5; i++) {
            if (ops[i] != nullptr) {
                interactable = 1;
                break;
            }
        }
    }
    if (supportitems == -1) {
        supportitems = blockwalk == 0 ? 0 : 1;
    }
}

bool LocType::hasAreaSound() {
    if (multiLocs == nullptr) {
        return (bgsound != -1) || (bgsounds != nullptr);
    }
    for (int i = 0; i < multiLocs.length(); i++) {
        if (multiLocs[i] != -1) {
            Ref<LocType> type = LocTypeList::get(multiLocs[i]);
            if ((type->bgsound != -1) || (type->bgsounds != nullptr)) {
                return true;
            }
        }
    }
    return false;
}

void LocType::decodeField(int field, Buffer& buffer) {
    int count = 0;
    int len = 0;
    if (field == 1) {
        count = buffer.g1();
        if (count > 0) {
            if ((models == nullptr) || SceneGraph::levelsHidden) {
                shapes = Array<int>(count);
                models = Array<int>(count);
                for (len = 0; len < count; len++) {
                    models[len] = buffer.g2();
                    shapes[len] = buffer.g1();
                }
            } else {
                buffer.offset += count * 3;
            }
        }
    } else if (field == 2) {
        name = buffer.gjstr();
    } else if (field == 5) {
        count = buffer.g1();
        if (count > 0) {
            if ((models == nullptr) || SceneGraph::levelsHidden) {
                models = Array<int>(count);
                shapes = nullptr;
                for (len = 0; len < count; len++) {
                    models[len] = buffer.g2();
                }
            } else {
                buffer.offset += count * 2;
            }
        }
    } else if (field == 14) {
        width = buffer.g1();
    } else if (field == 15) {
        length = buffer.g1();
    } else if (field == 17) {
        blockwalk = 0;
        blockrange = false;
    } else if (field == 18) {
        blockrange = false;
    } else if (field == 19) {
        interactable = buffer.g1();
    } else if (field == 21) {
        hillskewType = (int8_t)1;
    } else if (field == 22) {
        computeVertexColors = true;
    } else if (field == 23) {
        occlude = true;
    } else if (field == 24) {
        anim = buffer.g2();
        if (anim == 65535) {
            anim = -1;
        }
    } else if (field == 27) {
        blockwalk = 1;
    } else if (field == 28) {
        walloff = buffer.g1();
    } else if (field == 29) {
        ambient = (int)buffer.g1b();
    } else if (field == 39) {
        contrast = buffer.g1b() * 5;
    } else if (field >= 30 && field < 35) {
        ops[field - 30] = buffer.gjstr();
        if (ops[field - 30].equalsIgnoreCase(LocalizedText::HIDDEN)) {
            ops[field - 30] = nullptr;
        }
    } else if (field == 40) {
        count = buffer.g1();
        recol_s = Array<int16_t>(count);
        recol_d = Array<int16_t>(count);
        for (len = 0; len < count; len++) {
            recol_s[len] = (int16_t)buffer.g2();
            recol_d[len] = (int16_t)buffer.g2();
        }
    } else if (field == 41) {
        count = buffer.g1();
        retex_d = Array<int16_t>(count);
        retex_s = Array<int16_t>(count);
        for (len = 0; len < count; len++) {
            retex_s[len] = (int16_t)buffer.g2();
            retex_d[len] = (int16_t)buffer.g2();
        }
    } else if (field == 42) {
        count = buffer.g1();
        recol_p = Array<int8_t>(count);
        for (len = 0; len < count; len++) {
            recol_p[len] = buffer.g1b();
        }
    } else if (field == 60) {
        mapfunction = buffer.g2();
    } else if (field == 62) {
        mirror = true;
    } else if (field == 64) {
        active = false;
    } else if (field == 65) {
        resizex = buffer.g2();
    } else if (field == 66) {
        resizey = buffer.g2();
    } else if (field == 67) {
        resizez = buffer.g2();
    } else if (field == 69) {
        blocksides = buffer.g1();
    } else if (field == 70) {
        xoff = buffer.g2b();
    } else if (field == 71) {
        yoff = buffer.g2b();
    } else if (field == 72) {
        zoff = buffer.g2b();
    } else if (field == 73) {
        forcedecor = true;
    } else if (field == 74) {
        breakroutefinding = true;
    } else if (field == 75) {
        supportitems = buffer.g1();
    } else if ((field == 77) || (field == 92)) {
        count = -1;
        multiLocVarbit = buffer.g2();
        if (multiLocVarbit == 65535) {
            multiLocVarbit = -1;
        }
        multiLocVarp = buffer.g2();
        if (multiLocVarp == 65535) {
            multiLocVarp = -1;
        }
        if (field == 92) {
            count = buffer.g2();
            if (count == 65535) {
                count = -1;
            }
        }
        len = buffer.g1();
        multiLocs = Array<int>(len + 2);
        for (int i = 0; i <= len; i++) {
            multiLocs[i] = buffer.g2();
            if (multiLocs[i] == 65535) {
                multiLocs[i] = -1;
            }
        }
        multiLocs[len + 1] = count;
    } else if (field == 78) {
        bgsound = buffer.g2();
        bgsoundrange = buffer.g1();
    } else if (field == 79) {
        bgsoundmin = buffer.g2();
        bgsoundmax = buffer.g2();
        bgsoundrange = buffer.g1();
        count = buffer.g1();
        bgsounds = Array<int>(count);
        for (len = 0; len < count; len++) {
            bgsounds[len] = buffer.g2();
        }
    } else if (field == 81) {
        hillskewType = (int8_t)2;
        hillskewAmount = (int16_t)(buffer.g1() * 256);
    } else if (field == 82) {
        render = true;
    } else if (field == 88) {
        castshadow = false;
    } else if (field == 89) {
        allowrandomizedanimation = false;
    } else if (field == 90) {
        clipped = true;
    } else if (field == 91) {
        members = true;
    } else if (field == 93) {
        hillskewType = (int8_t)3;
        hillskewAmount = (int16_t)buffer.g2();
    } else if (field == 94) {
        hillskewType = (int8_t)4;
    } else if (field == 95) {
        hillskewType = (int8_t)5;
    } else if (field == 96) {
        hasanimation = true;
    } else if (field == 97) {
        mapSceneRotated = true;
    } else if (field == 98) {
        dynamic = true;
    } else if (field == 99) {
        cursor1Op = buffer.g1();
        cursor1 = buffer.g2();
    } else if (field == 100) {
        cursor2Op = buffer.g1();
        cursor2 = buffer.g2();
    } else if (field == 101) {
        mapSceneAngleOffset = buffer.g1();
    } else if (field == 102) {
        mapscene = buffer.g2();
    } else if (field == 249) { params.decode(buffer); }
}

bool LocType::isReady() {
    if (models == nullptr) {
        return true;
    }
    bool ready = true;
    for (int i = 0; i < models.length(); i++) {
        ready &= LocTypeList::modelsArchive->isFileReady(0, models[i] & 0xFFFF);
    }
    return ready;
}

Ref<GlModel> LocType::getGlModel(int rotation, bool animated, int shape) {
    int ambientIntensity = ambient + 64;
    int diffuseIntensity = contrast * 5 + 768;
    Ref<GlModel> glModel;
    int modelIndex = 0;
    int i = 0;
    if (shapes == nullptr) {
        if (shape != 10) {
            return nullptr;
        }
        if (models == nullptr) {
            return nullptr;
        }
        modelIndex = models.length();
        if (modelIndex == 0) {
            return nullptr;
        }
        int64_t cacheKey = INT64_C(0);
        for (int j = 0; j < modelIndex; j++) {
            cacheKey = (int64_t)models[j] + cacheKey * INT64_C(67783);
        }
        if (animated) {
            cacheKey = ~cacheKey;
        }
        glModel = castRef<GlModel>(LocTypeList::rawModelCache.get(cacheKey));
        if (glModel == nullptr) {
            Ref<RawModel> rawModel = nullptr;
            for (i = 0; i < modelIndex; i++) {
                rawModel = RawModel::create(LocTypeList::modelsArchive, models[i] & 0xFFFF);
                if (rawModel == nullptr) {
                    return nullptr;
                }
                if (modelIndex > 1) {
                    tempModels[i] = rawModel;
                }
            }
            if (modelIndex > 1) {
                rawModel = makeRef<RawModel>(tempModels, modelIndex);
            }
            glModel = makeRef<GlModel>(*rawModel, ambientIntensity, diffuseIntensity, animated);
            LocTypeList::rawModelCache.put(glModel, cacheKey);
        }
    } else {
        modelIndex = -1;
        int modelId = 0;
        for (modelId = 0; modelId < shapes.length(); modelId++) {
            if (shapes[modelId] == shape) {
                modelIndex = modelId;
                break;
            }
        }
        if (modelIndex == -1) {
            return nullptr;
        }
        modelId = models[modelIndex];
        if (animated) {
            modelId += 65536;
        }
        glModel = castRef<GlModel>(LocTypeList::rawModelCache.get((int64_t)modelId));
        if (glModel == nullptr) {
            Ref<RawModel> rawModel = RawModel::create(LocTypeList::modelsArchive, modelId & 0xFFFF);
            if (rawModel == nullptr) {
                return nullptr;
            }
            glModel = makeRef<GlModel>(*rawModel, ambientIntensity, diffuseIntensity, animated);
            LocTypeList::rawModelCache.put(glModel, (int64_t)modelId);
        }
    }
    bool mirrored = mirror;
    if (shape == 2 && rotation > 3) {
        mirrored = !mirrored;
    }
    bool noVerticalTransform = resizey == 128 && yoff == 0;
    bool noTransform = rotation == 0 && resizex == 128 && resizez == 128 && xoff == 0 && zoff == 0 && !mirrored;
    GlModel::Changes changes;
    changes.horizontal = !noTransform;
    changes.vertical = !noVerticalTransform;
    changes.colors = recol_s != nullptr;
    changes.textures = retex_s != nullptr;
    changes.triangles = mirrored;
    changes.normals = rotation != 0 || mirrored;
    changes.ambient = glModel->ambient() != ambientIntensity;
    changes.contrast = glModel->contrast() != diffuseIntensity;
    Ref<GlModel> copy = glModel->copyWith(changes);
    if (mirrored) {
        copy->mirrorZ();
    }
    if (shape == 4 && rotation > 3) {
        copy->rotateEighth();
        copy->translate(45, 0, -45);
    }
    copy->turnQuarters(-rotation & 0x3, true);
    if (recol_s != nullptr) {
        for (i = 0; i < recol_s.length(); i++) {
            copy->recolor(recol_s[i], recol_d[i]);
        }
    }
    if (retex_s != nullptr) {
        for (i = 0; i < retex_s.length(); i++) {
            copy->retexture(retex_s[i], retex_d[i]);
        }
    }
    if ((resizex != 128) || (resizey != 128) || (resizez != 128)) {
        copy->resize(resizex, resizey, resizez);
    }
    if ((xoff != 0) || (yoff != 0) || (zoff != 0)) {
        copy->translate(xoff, yoff, zoff);
    }
    if (ambientIntensity != copy->ambient()) {
        copy->setAmbient(ambientIntensity);
    }
    if (copy->contrast() != diffuseIntensity) {
        copy->setContrast(diffuseIntensity);
    }
    return copy;
}

Ref<LocEntity> LocType::getStaticEntity(int rotation, int tileX, Array<Array<int>> heightmap, int shape, int tileY, Array<Array<int>> overlayHeightmap, bool shareLight, Ref<SoftwareIndexedSprite> shadowSprite, bool castShadow, int plane) {
    int64_t cacheKey = 0;
    if (GlRenderer::enabled) {
        if (shapes == nullptr) {
            cacheKey = (int64_t)((id << 10) + rotation);
        } else {
            cacheKey = (int64_t)(rotation + (id << 10) + (shape << 3));
        }
        Ref<LocEntity> entity = castRef<LocEntity>(LocTypeList::staticEntityCache.get(cacheKey));
        Ref<GlModel> glModel;
        Ref<SoftwareIndexedSprite> shadow;
        if (entity == nullptr) {
            glModel = getGlModel(rotation, false, shape);
            if (glModel == nullptr) {
                tempLocEntity->model = nullptr;
                tempLocEntity->sprite = nullptr;
                return tempLocEntity;
            }
            if (shape == 10 && rotation > 3) {
                glModel->rotateY(256);
            }
            if (castShadow) {
                shadow = glModel->createShadow(shadowSprite);
            } else {
                shadow = nullptr;
            }
            entity = makeRef<LocEntity>();
            entity->model = glModel;
            entity->sprite = shadow;
            LocTypeList::staticEntityCache.put(entity, cacheKey);
        } else {
            glModel = castRef<GlModel>(entity->model);
            shadow = entity->sprite;
        }
        bool mergeVertexColors = computeVertexColors & shareLight;
        GlModel::Changes changes;
        changes.horizontal = hillskewType == hillskew::TILT;
        changes.vertical = hillskewType != hillskew::NONE;
        changes.merges = mergeVertexColors;
        Ref<GlModel> copy = glModel->copyWith(changes);
        if (hillskewType != hillskew::NONE) {
            copy->putOnTerrain(hillskewType, hillskewAmount, glModel->bounds(), heightmap, overlayHeightmap, tileX, tileY, plane);
        }
        int parts = GlModel::COLORS | GlModel::NORMALS | GlModel::BONES;
        if (interactable == 0) parts |= GlModel::TRIANGLES;
        if (interactable == 0 && !dynamic) parts |= GlModel::VERTICES;
        copy->release(parts, false);
        tempLocEntity->model = copy;
        copy->isMergeable = mergeVertexColors;
        tempLocEntity->sprite = shadow;
        return tempLocEntity;
    }
    if (shapes == nullptr) {
        cacheKey = (int64_t)((id << 10) + rotation);
    } else {
        cacheKey = (int64_t)((shape << 3) + ((id << 10) + rotation));
    }
    bool sharedLight = false;
    if (shareLight && computeVertexColors) {
        cacheKey |= INT64_MIN;
        sharedLight = true;
    } else {
        sharedLight = false;
    }
    Ref<Entity> cachedEntity = castRef<Entity>(LocTypeList::staticEntityCache.get(cacheKey));
    if (cachedEntity == nullptr) {
        Ref<RawModel> rawModel = getRawModel(rotation, shape);
        if (rawModel == nullptr) {
            tempLocEntity->model = nullptr;
            return tempLocEntity;
        }
        rawModel->removeBones();
        if (shape == 10 && rotation > 3) {
            rawModel->rotateY(256);
        }
        if (sharedLight) {
            rawModel->ambient = (int16_t)(ambient + 64);
            cachedEntity = rawModel;
            rawModel->contrast = (int16_t)(contrast * 5 + 768);
            rawModel->calculateNormals();
        } else {
            cachedEntity = makeRef<SoftwareModel>(*rawModel, ambient + 64, contrast * 5 + 768, -50, -10, -50);
        }
        LocTypeList::staticEntityCache.put(cachedEntity, cacheKey);
    }
    if (sharedLight) {
        cachedEntity = (castRef<RawModel>(cachedEntity))->copyForMerging();
    }
    if (hillskewType != 0) {
        if (instanceOf<SoftwareModel>(cachedEntity)) {
            cachedEntity = (castRef<SoftwareModel>(cachedEntity))->onTerrain(hillskewType, hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane, false);
        } else if (instanceOf<RawModel>(cachedEntity)) {
            cachedEntity = (castRef<RawModel>(cachedEntity))->copyOnTerrain(hillskewType, hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane);
        }
    }
    tempLocEntity->model = cachedEntity;
    return tempLocEntity;
}

Ref<LocEntity> LocType::getAnimatedEntity(int plane, int tileX, Ref<SoftwareIndexedSprite> shadowSprite, int tileY, Ref<SeqType> seqType, int rotation, Array<Array<int>> heightmap, bool castShadow, int currentFrame, Array<Array<int>> overlayHeightmap, int delayClock, int shape, int tweenFrame) {
    int64_t cacheKey = 0;
    if (!GlRenderer::enabled) {
        if (shapes == nullptr) {
            cacheKey = (int64_t)((id << 10) + rotation);
        } else {
            cacheKey = (int64_t)(rotation + (id << 10) + (shape << 3));
        }
        Ref<SoftwareModel> softModel = castRef<SoftwareModel>(LocTypeList::animatedEntityCache.get(cacheKey));
        if (softModel == nullptr) {
            Ref<RawModel> rawModel = getRawModel(rotation, shape);
            if (rawModel == nullptr) {
                return nullptr;
            }
            softModel = makeRef<SoftwareModel>(*rawModel, ambient + 64, contrast * 5 + 768, -50, -10, -50);
            LocTypeList::animatedEntityCache.put(softModel, cacheKey);
        }
        bool copied = false;
        if (seqType != nullptr) {
            copied = true;
            softModel = castRef<SoftwareModel>(seqType->animateLoc(currentFrame, delayClock, tweenFrame, rotation, softModel));
        }
        if (shape == 10 && rotation > 3) {
            if (!copied) {
                copied = true;
                softModel = castRef<SoftwareModel>(softModel->copyForLoc(true, true, true));
            }
            softModel->rotateY(256);
        }
        if (hillskewType != 0) {
            if (!copied) {
                softModel = castRef<SoftwareModel>(softModel->copyForLoc(true, true, true));
            }
            softModel = softModel->onTerrain(hillskewType, hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane, true);
        }
        tempLocEntity->model = softModel;
        return tempLocEntity;
    }
    if (shapes == nullptr) {
        cacheKey = (int64_t)(rotation + (id << 10));
    } else {
        cacheKey = (int64_t)((shape << 3) + ((id << 10) + rotation));
    }
    Ref<GlModel> cachedModel = castRef<GlModel>(LocTypeList::animatedEntityCache.get(cacheKey));
    if (cachedModel == nullptr) {
        cachedModel = getGlModel(rotation, true, shape);
        if (cachedModel == nullptr) {
            return nullptr;
        }
        cachedModel->createBones();
        cachedModel->release(0, true);
        LocTypeList::animatedEntityCache.put(cachedModel, cacheKey);
    }
    bool copied = false;
    Ref<GlModel> glModel = cachedModel;
    if (seqType != nullptr) {
        glModel = castRef<GlModel>(seqType->animateLoc(currentFrame, delayClock, tweenFrame, rotation, cachedModel));
        copied = true;
    }
    if (shape == 10 && rotation > 3) {
        if (!copied) {
            glModel = castRef<GlModel>(glModel->copyForLoc(true, true, true));
            copied = true;
        }
        glModel->rotateY(256);
    }
    if (castShadow) {
        tempLocEntity->sprite = glModel->createShadow(shadowSprite);
    } else {
        tempLocEntity->sprite = nullptr;
    }
    if (hillskewType != 0) {
        if (!copied) {
            glModel = castRef<GlModel>(glModel->copyForLoc(true, true, true));
        }
        glModel->putOnTerrain(hillskewType, hillskewAmount, cachedModel->bounds(), heightmap, overlayHeightmap, tileX, tileY, plane);
    }
    tempLocEntity->model = glModel;
    return tempLocEntity;
}

} // namespace rt4
