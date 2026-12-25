#include "config/LocType.h"

#include "cache/Js5.h"
#include "client/client.h"
#include "config/LocTypeList.h"
#include "config/SeqType.h"
#include "config/VarpDomain.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/JagString.h"
#include "core/LocalizedText.h"
#include "core/Node.h"
#include "core/SoftLruHashTable.h"
#include "core/StringNode.h"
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
JArray<Ref<RawModel>> LocType::tempModels;
Ref<LocEntity> LocType::tempLocEntity;
Ref<JagString> LocType::DEFAULT_NAME;

LocType::LocType() {
    name = DEFAULT_NAME;
    ops = JArray<Ref<JagString>>(5);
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
            rawModel = jcast<RawModel>(LocTypeList::rawModelCache->get((int64_t)modelId));
            if (rawModel == nullptr) {
                rawModel = RawModel::create(LocTypeList::modelsArchive, modelId & 0xFFFF);
                if (rawModel == nullptr) {
                    return nullptr;
                }
                if (mirrored) {
                    rawModel->negateZAndReverseFaces();
                }
                LocTypeList::rawModelCache->put(rawModel, (int64_t)modelId);
            }
            if (modelCount > 1) {
                tempModels[i] = rawModel;
            }
        }
        if (modelCount > 1) {
            rawModel = jnew<RawModel>(tempModels, modelCount);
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
        rawModel = jcast<RawModel>(LocTypeList::rawModelCache->get((int64_t)i));
        if (rawModel == nullptr) {
            rawModel = RawModel::create(LocTypeList::modelsArchive, i & 0xFFFF);
            if (rawModel == nullptr) {
                return nullptr;
            }
            if (mirrored) {
                rawModel->negateZAndReverseFaces();
            }
            LocTypeList::rawModelCache->put(rawModel, (int64_t)i);
        }
    }
    bool resized = false;
    resized = (resizex != 128) || (resizey != 128) || (resizez != 128);
    bool translated = false;
    translated = (xoff != 0) || (yoff != 0) || (zoff != 0);
    Ref<RawModel> copy = jnew<RawModel>(rawModel, rotation == 0 && !resized && !translated, recol_s == nullptr, retex_s == nullptr, true);
    if (shape == 4 && rotation > 3) {
        copy->rotate256();
        copy->translate(45, 0, -45);
    }
    int rotationQuadrant = rotation & 0x3;
    if (rotationQuadrant == 1) {
        copy->swapXz();
    } else if (rotationQuadrant == 2) {
        copy->negateXz();
    } else if (rotationQuadrant == 3) {
        copy->rotateCounterClockwiseXY();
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

int LocType::getParam(int defaultValue, int key) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        Ref<IntNode> value = jcast<IntNode>(params->get((int64_t)key));
        return value == nullptr ? defaultValue : value->value;
    }
}

void LocType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void LocType::decode(Ref<Buffer> buffer, int opcode) {
    int count = 0;
    int len = 0;
    if (opcode == 1) {
        count = buffer->g1();
        if (count > 0) {
            if ((models == nullptr) || SceneGraph::levelsHidden) {
                shapes = JArray<int>(count);
                models = JArray<int>(count);
                for (len = 0; len < count; len++) {
                    models[len] = buffer->g2();
                    shapes[len] = buffer->g1();
                }
            } else {
                buffer->offset += count * 3;
            }
        }
    } else if (opcode == 2) {
        name = buffer->gjstr();
    } else if (opcode == 5) {
        count = buffer->g1();
        if (count > 0) {
            if ((models == nullptr) || SceneGraph::levelsHidden) {
                models = JArray<int>(count);
                shapes = nullptr;
                for (len = 0; len < count; len++) {
                    models[len] = buffer->g2();
                }
            } else {
                buffer->offset += count * 2;
            }
        }
    } else if (opcode == 14) {
        width = buffer->g1();
    } else if (opcode == 15) {
        length = buffer->g1();
    } else if (opcode == 17) {
        blockwalk = 0;
        blockrange = false;
    } else if (opcode == 18) {
        blockrange = false;
    } else if (opcode == 19) {
        interactable = buffer->g1();
    } else if (opcode == 21) {
        hillskewType = (int8_t)1;
    } else if (opcode == 22) {
        computeVertexColors = true;
    } else if (opcode == 23) {
        occlude = true;
    } else if (opcode == 24) {
        anim = buffer->g2();
        if (anim == 65535) {
            anim = -1;
        }
    } else if (opcode == 27) {
        blockwalk = 1;
    } else if (opcode == 28) {
        walloff = buffer->g1();
    } else if (opcode == 29) {
        ambient = (int)buffer->g1b();
    } else if (opcode == 39) {
        contrast = buffer->g1b() * 5;
    } else if (opcode >= 30 && opcode < 35) {
        ops[opcode - 30] = buffer->gjstr();
        if (ops[opcode - 30]->equalsIgnoreCase(LocalizedText::HIDDEN)) {
            ops[opcode - 30] = nullptr;
        }
    } else if (opcode == 40) {
        count = buffer->g1();
        recol_s = JArray<int16_t>(count);
        recol_d = JArray<int16_t>(count);
        for (len = 0; len < count; len++) {
            recol_s[len] = (int16_t)buffer->g2();
            recol_d[len] = (int16_t)buffer->g2();
        }
    } else if (opcode == 41) {
        count = buffer->g1();
        retex_d = JArray<int16_t>(count);
        retex_s = JArray<int16_t>(count);
        for (len = 0; len < count; len++) {
            retex_s[len] = (int16_t)buffer->g2();
            retex_d[len] = (int16_t)buffer->g2();
        }
    } else if (opcode == 42) {
        count = buffer->g1();
        recol_p = JArray<int8_t>(count);
        for (len = 0; len < count; len++) {
            recol_p[len] = buffer->g1b();
        }
    } else if (opcode == 60) {
        mapfunction = buffer->g2();
    } else if (opcode == 62) {
        mirror = true;
    } else if (opcode == 64) {
        active = false;
    } else if (opcode == 65) {
        resizex = buffer->g2();
    } else if (opcode == 66) {
        resizey = buffer->g2();
    } else if (opcode == 67) {
        resizez = buffer->g2();
    } else if (opcode == 69) {
        blocksides = buffer->g1();
    } else if (opcode == 70) {
        xoff = buffer->g2b();
    } else if (opcode == 71) {
        yoff = buffer->g2b();
    } else if (opcode == 72) {
        zoff = buffer->g2b();
    } else if (opcode == 73) {
        forcedecor = true;
    } else if (opcode == 74) {
        breakroutefinding = true;
    } else if (opcode == 75) {
        supportitems = buffer->g1();
    } else if ((opcode == 77) || (opcode == 92)) {
        count = -1;
        multiLocVarbit = buffer->g2();
        if (multiLocVarbit == 65535) {
            multiLocVarbit = -1;
        }
        multiLocVarp = buffer->g2();
        if (multiLocVarp == 65535) {
            multiLocVarp = -1;
        }
        if (opcode == 92) {
            count = buffer->g2();
            if (count == 65535) {
                count = -1;
            }
        }
        len = buffer->g1();
        multiLocs = JArray<int>(len + 2);
        for (int i = 0; i <= len; i++) {
            multiLocs[i] = buffer->g2();
            if (multiLocs[i] == 65535) {
                multiLocs[i] = -1;
            }
        }
        multiLocs[len + 1] = count;
    } else if (opcode == 78) {
        bgsound = buffer->g2();
        bgsoundrange = buffer->g1();
    } else if (opcode == 79) {
        bgsoundmin = buffer->g2();
        bgsoundmax = buffer->g2();
        bgsoundrange = buffer->g1();
        count = buffer->g1();
        bgsounds = JArray<int>(count);
        for (len = 0; len < count; len++) {
            bgsounds[len] = buffer->g2();
        }
    } else if (opcode == 81) {
        hillskewType = (int8_t)2;
        hillskewAmount = (int16_t)(buffer->g1() * 256);
    } else if (opcode == 82) {
        render = true;
    } else if (opcode == 88) {
        castshadow = false;
    } else if (opcode == 89) {
        allowrandomizedanimation = false;
    } else if (opcode == 90) {
        clipped = true;
    } else if (opcode == 91) {
        members = true;
    } else if (opcode == 93) {
        hillskewType = (int8_t)3;
        hillskewAmount = (int16_t)buffer->g2();
    } else if (opcode == 94) {
        hillskewType = (int8_t)4;
    } else if (opcode == 95) {
        hillskewType = (int8_t)5;
    } else if (opcode == 96) {
        hasanimation = true;
    } else if (opcode == 97) {
        mapSceneRotated = true;
    } else if (opcode == 98) {
        dynamic = true;
    } else if (opcode == 99) {
        cursor1Op = buffer->g1();
        cursor1 = buffer->g2();
    } else if (opcode == 100) {
        cursor2Op = buffer->g1();
        cursor2 = buffer->g2();
    } else if (opcode == 101) {
        mapSceneAngleOffset = buffer->g1();
    } else if (opcode == 102) {
        mapscene = buffer->g2();
    } else if (opcode == 249) {
        count = buffer->g1();
        if (params == nullptr) {
            len = IntUtils::clp2(count);
            params = jnew<HashTable>(len);
        }
        for (len = 0; len < count; len++) {
            bool isString = buffer->g1() == 1;
            int key = buffer->g3();
            Ref<Node> value;
            if (isString) {
                value = jnew<StringNode>(buffer->gjstr());
            } else {
                value = jnew<IntNode>(buffer->g4());
            }
            params->put(value, (int64_t)key);
        }
    }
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
        glModel = jcast<GlModel>(LocTypeList::rawModelCache->get(cacheKey));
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
                rawModel = jnew<RawModel>(tempModels, modelIndex);
            }
            glModel = jnew<GlModel>(rawModel, ambientIntensity, diffuseIntensity, animated);
            LocTypeList::rawModelCache->put(glModel, cacheKey);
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
        glModel = jcast<GlModel>(LocTypeList::rawModelCache->get((int64_t)modelId));
        if (glModel == nullptr) {
            Ref<RawModel> rawModel = RawModel::create(LocTypeList::modelsArchive, modelId & 0xFFFF);
            if (rawModel == nullptr) {
                return nullptr;
            }
            glModel = jnew<GlModel>(rawModel, ambientIntensity, diffuseIntensity, animated);
            LocTypeList::rawModelCache->put(glModel, (int64_t)modelId);
        }
    }
    bool mirrored = mirror;
    if (shape == 2 && rotation > 3) {
        mirrored = !mirrored;
    }
    bool noVerticalTransform = resizey == 128 && yoff == 0;
    bool noTransform = rotation == 0 && resizex == 128 && resizez == 128 && xoff == 0 && zoff == 0 && !mirrored;
    Ref<GlModel> copy = [&]() -> Ref<GlModel> { bool seq1 = recol_s == nullptr; bool seq2 = glModel->getAmbientIntensity() == ambientIntensity; return glModel->deepCopy(noTransform, noVerticalTransform, seq1, seq2, rotation == 0 && !mirrored, true, diffuseIntensity == glModel->getDiffuseIntensity(), !mirrored, retex_s == nullptr); }();
    if (mirrored) {
        copy->mirrorZ();
    }
    if (shape == 4 && rotation > 3) {
        copy->rotate45Degrees();
        copy->translate(45, 0, -45);
    }
    int rotationQuadrant = rotation & 0x3;
    if (rotationQuadrant == 1) {
        copy->rotateCounterClockwiseAll();
    } else if (rotationQuadrant == 2) {
        copy->rotate180All();
    } else if (rotationQuadrant == 3) {
        copy->rotateClockwiseAll();
    }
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
    if (ambientIntensity != copy->getAmbientIntensity()) {
        copy->setAmbientIntensity(ambientIntensity);
    }
    if (copy->getDiffuseIntensity() != diffuseIntensity) {
        copy->setDiffuseIntensity(diffuseIntensity);
    }
    return copy;
}

Ref<LocEntity> LocType::getStaticEntity(int rotation, int tileX, JArray<JArray<int>> heightmap, int shape, int tileY, JArray<JArray<int>> overlayHeightmap, bool shareLight, Ref<SoftwareIndexedSprite> shadowSprite, bool castShadow, int plane) {
    int64_t cacheKey = 0;
    if (GlRenderer::enabled) {
        if (shapes == nullptr) {
            cacheKey = (int64_t)((id << 10) + rotation);
        } else {
            cacheKey = (int64_t)(rotation + (id << 10) + (shape << 3));
        }
        Ref<LocEntity> entity = jcast<LocEntity>(LocTypeList::staticEntityCache->get(cacheKey));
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
                shadow = glModel->projectShadow(shadowSprite);
            } else {
                shadow = nullptr;
            }
            entity = jnew<LocEntity>();
            entity->model = glModel;
            entity->sprite = shadow;
            LocTypeList::staticEntityCache->put(entity, cacheKey);
        } else {
            glModel = jcast<GlModel>(entity->model);
            shadow = entity->sprite;
        }
        bool mergeVertexColors = computeVertexColors & shareLight;
        Ref<GlModel> copy = glModel->deepCopy(hillskewType != 3, hillskewType == 0, true, true, true, !mergeVertexColors, true, true, true);
        if (hillskewType != 0) {
            copy->alignToTerrain((int)hillskewType, (int)hillskewAmount, glModel, heightmap, overlayHeightmap, tileX, tileY, plane);
        }
        copy->uploadBuffers(interactable == 0 && !dynamic, true, true, interactable == 0, true, false);
        tempLocEntity->model = copy;
        copy->mergeable = mergeVertexColors;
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
    Ref<Entity> cachedEntity = jcast<Entity>(LocTypeList::staticEntityCache->get(cacheKey));
    if (cachedEntity == nullptr) {
        Ref<RawModel> rawModel = getRawModel(rotation, shape);
        if (rawModel == nullptr) {
            tempLocEntity->model = nullptr;
            return tempLocEntity;
        }
        rawModel->resetBones();
        if (shape == 10 && rotation > 3) {
            rawModel->rotate256();
        }
        if (sharedLight) {
            rawModel->ambient = (int16_t)(ambient + 64);
            cachedEntity = rawModel;
            rawModel->contrast = (int16_t)(contrast * 5 + 768);
            rawModel->calculateNormals();
        } else {
            cachedEntity = jnew<SoftwareModel>(rawModel, ambient + 64, contrast * 5 + 768, -50, -10, -50);
        }
        LocTypeList::staticEntityCache->put(cachedEntity, cacheKey);
    }
    if (sharedLight) {
        cachedEntity = (jcast<RawModel>(cachedEntity))->shallowCopy();
    }
    if (hillskewType != 0) {
        if (instanceOf<SoftwareModel>(cachedEntity)) {
            cachedEntity = (jcast<SoftwareModel>(cachedEntity))->alignToTerrain((int)hillskewType, (int)hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane, true);
        } else if (instanceOf<RawModel>(cachedEntity)) {
            cachedEntity = (jcast<RawModel>(cachedEntity))->placeOnTerrain((int)hillskewType, (int)hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane);
        }
    }
    tempLocEntity->model = cachedEntity;
    return tempLocEntity;
}

Ref<LocEntity> LocType::getAnimatedEntity(int plane, int tileX, Ref<SoftwareIndexedSprite> shadowSprite, int tileY, Ref<SeqType> seqType, int rotation, JArray<JArray<int>> heightmap, bool castShadow, int currentFrame, JArray<JArray<int>> overlayHeightmap, int delayClock, int shape, int tweenFrame) {
    int64_t cacheKey = 0;
    if (!GlRenderer::enabled) {
        if (shapes == nullptr) {
            cacheKey = (int64_t)((id << 10) + rotation);
        } else {
            cacheKey = (int64_t)(rotation + (id << 10) + (shape << 3));
        }
        Ref<SoftwareModel> softModel = jcast<SoftwareModel>(LocTypeList::animatedEntityCache->get(cacheKey));
        if (softModel == nullptr) {
            Ref<RawModel> rawModel = getRawModel(rotation, shape);
            if (rawModel == nullptr) {
                return nullptr;
            }
            softModel = jnew<SoftwareModel>(rawModel, ambient + 64, contrast * 5 + 768, -50, -10, -50);
            LocTypeList::animatedEntityCache->put(softModel, cacheKey);
        }
        bool copied = false;
        if (seqType != nullptr) {
            copied = true;
            softModel = jcast<SoftwareModel>(seqType->animateLocSoftware(currentFrame, delayClock, softModel, rotation, tweenFrame));
        }
        if (shape == 10 && rotation > 3) {
            if (!copied) {
                copied = true;
                softModel = jcast<SoftwareModel>(softModel->copyForLoc(true, true, true));
            }
            softModel->rotateY(256);
        }
        if (hillskewType != 0) {
            if (!copied) {
                softModel = jcast<SoftwareModel>(softModel->copyForLoc(true, true, true));
            }
            softModel = softModel->alignToTerrain((int)hillskewType, (int)hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane, false);
        }
        tempLocEntity->model = softModel;
        return tempLocEntity;
    }
    if (shapes == nullptr) {
        cacheKey = (int64_t)(rotation + (id << 10));
    } else {
        cacheKey = (int64_t)((shape << 3) + ((id << 10) + rotation));
    }
    Ref<GlModel> cachedModel = jcast<GlModel>(LocTypeList::animatedEntityCache->get(cacheKey));
    if (cachedModel == nullptr) {
        cachedModel = getGlModel(rotation, true, shape);
        if (cachedModel == nullptr) {
            return nullptr;
        }
        cachedModel->createBones();
        cachedModel->uploadBuffers(false, false, false, false, false, true);
        LocTypeList::animatedEntityCache->put(cachedModel, cacheKey);
    }
    bool copied = false;
    Ref<GlModel> glModel = cachedModel;
    if (seqType != nullptr) {
        glModel = jcast<GlModel>(seqType->animateLocGl(delayClock, currentFrame, tweenFrame, rotation, cachedModel));
        copied = true;
    }
    if (shape == 10 && rotation > 3) {
        if (!copied) {
            glModel = jcast<GlModel>(glModel->copyForLoc(true, true, true));
            copied = true;
        }
        glModel->rotateY(256);
    }
    if (castShadow) {
        tempLocEntity->sprite = glModel->projectShadow(shadowSprite);
    } else {
        tempLocEntity->sprite = nullptr;
    }
    if (hillskewType != 0) {
        if (!copied) {
            glModel = jcast<GlModel>(glModel->copyForLoc(true, true, true));
        }
        glModel->alignToTerrain((int)hillskewType, (int)hillskewAmount, cachedModel, heightmap, overlayHeightmap, tileX, tileY, plane);
    }
    tempLocEntity->model = glModel;
    return tempLocEntity;
}

Ref<JagString> LocType::getParam(Ref<JagString> defaultValue, int key) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        Ref<StringNode> value = jcast<StringNode>(params->get((int64_t)key));
        return value == nullptr ? defaultValue : value->value;
    }
}

void LocType::clinit() {
    tempModels = JArray<Ref<RawModel>>(4);
    tempLocEntity = jnew<LocEntity>();
    DEFAULT_NAME = JagString::text("null");
}

} // namespace rt4
