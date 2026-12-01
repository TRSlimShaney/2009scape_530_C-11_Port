// rt4/LocType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LocType.h"

#include "rt4/Buffer.h"
#include "rt4/Entity.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocEntity.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/Model.h"
#include "rt4/Node.h"
#include "rt4/RawModel.h"
#include "rt4/SceneGraph.h"
#include "rt4/SeqType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareModel.h"
#include "rt4/StringNode.h"
#include "rt4/VarpDomain.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LocType ---------------------------------------------------------------

constexpr jint LocType::WALL_STRAIGHT;
constexpr jint LocType::WALL_DIAGONALCORNER;
constexpr jint LocType::WALL_L;
constexpr jint LocType::WALL_SQUARECORNER;
constexpr jint LocType::WALL_DIAGONAL;
constexpr jint LocType::WALLDECOR_STRAIGHT_XOFFSET;
constexpr jint LocType::WALLDECOR_STRAIGHT_YOFFSET;
constexpr jint LocType::WALLDECOR_DIAGONAL_XOFFSET;
constexpr jint LocType::WALLDECOR_DIAGONAL_YOFFSET;
constexpr jint LocType::WALLDECOR_DIAGONAL_BOTH;
constexpr jint LocType::ROOF_STRAIGHT;
constexpr jint LocType::ROOF_DIAGONAL_WITH_ROOFEDGE;
constexpr jint LocType::ROOF_DIAGONAL;
constexpr jint LocType::ROOF_L_CONCAVE;
constexpr jint LocType::ROOF_L_CONVEX;
constexpr jint LocType::ROOF_FLAT;
constexpr jint LocType::ROOFEDGE_STRAIGHT;
constexpr jint LocType::ROOFEDGE_DIAGONALCORNER;
constexpr jint LocType::ROOFEDGE_L;
constexpr jint LocType::ROOFEDGE_SQUARECORNER;
constexpr jint LocType::CENTREPIECE_STRAIGHT;
constexpr jint LocType::CENTREPIECE_DIAGONAL;
constexpr jint LocType::GROUNDDECOR;
jvm::JArray<jvm::Ref<RawModel> > LocType::tempModels;
jvm::Ref<LocEntity> LocType::tempLocEntity;
jvm::Ref<JagString> LocType::DEFAULT_NAME;

LocType::LocType() {
    this->name = LocType::DEFAULT_NAME;  // field initializer
    this->ops = jvm::JArray<jvm::Ref<JagString> >(5);  // field initializer
}

LocType::~LocType() {
}

// client!pb.a (II)Z
jboolean LocType::isReady(jint shape) {
    if (this->shapes != nullptr) {
        for (jint i = 0; i < this->shapes.length(); i++) {
            if (shape == this->shapes[i]) {
                return LocTypeList::modelsArchive->isFileReady(0, this->models[i] & 0xFFFF);
            }
        }
        return true;
    } else if (this->models == nullptr) {
        return true;
    } else if (shape == LocType::CENTREPIECE_STRAIGHT) {
        jboolean ready = true;
        for (jint i = 0; i < this->models.length(); i++) {
            ready &= LocTypeList::modelsArchive->isFileReady(0, this->models[i] & 0xFFFF);
        }
        return ready;
    } else {
        return true;
    }
}

// client!pb.a (I)Lclient!pb;
jvm::Ref<LocType> LocType::getMultiLoc() {
    jint varpValue = -1;
    if (this->multiLocVarbit != -1) {
        varpValue = VarpDomain::getVarbit(this->multiLocVarbit);
    } else if (this->multiLocVarp != -1) {
        varpValue = VarpDomain::activeVarps[this->multiLocVarp];
    }
    if ((varpValue < 0) || (varpValue >= this->multiLocs.length() - 1) || (this->multiLocs[varpValue] == -1)) {
        jint defaultLocId = this->multiLocs[this->multiLocs.length() - 1];
        return defaultLocId == -1 ? jvm::Ref<LocType>() : LocTypeList::get(defaultLocId);
    } else {
        return LocTypeList::get(this->multiLocs[varpValue]);
    }
}

// client!pb.a (III)Lclient!gb;
jvm::Ref<RawModel> LocType::getRawModel(jint rotation, jint shape) {
    jvm::Ref<RawModel> rawModel = nullptr;
    jboolean mirrored = this->mirror;
    if (shape == 2 && rotation > 3) {
        mirrored = !mirrored;
    }
    jint modelCount = 0;
    jint i = 0;
    if (this->shapes == nullptr) {
        if (shape != 10) {
            return nullptr;
        }
        if (this->models == nullptr) {
            return nullptr;
        }
        modelCount = this->models.length();
        for (i = 0; i < modelCount; i++) {
            jint modelId = this->models[i];
            if (mirrored) {
                modelId += 65536;
            }
            rawModel = jvm::jcast<RawModel>(LocTypeList::rawModelCache->get((jlong)modelId));
            if (rawModel == nullptr) {
                rawModel = RawModel::create(LocTypeList::modelsArchive, modelId & 0xFFFF);
                if (rawModel == nullptr) {
                    return nullptr;
                }
                if (mirrored) {
                    rawModel->negateZAndReverseFaces();
                }
                LocTypeList::rawModelCache->put(rawModel, (jlong)modelId);
            }
            if (modelCount > 1) {
                LocType::tempModels[i] = rawModel;
            }
        }
        if (modelCount > 1) {
            rawModel = jvm::jnew<RawModel>(LocType::tempModels, modelCount);
        }
    } else {
        modelCount = -1;
        for (i = 0; i < this->shapes.length(); i++) {
            if (shape == this->shapes[i]) {
                modelCount = i;
                break;
            }
        }
        if (modelCount == -1) {
            return nullptr;
        }
        i = this->models[modelCount];
        if (mirrored) {
            i += 65536;
        }
        rawModel = jvm::jcast<RawModel>(LocTypeList::rawModelCache->get((jlong)i));
        if (rawModel == nullptr) {
            rawModel = RawModel::create(LocTypeList::modelsArchive, i & 0xFFFF);
            if (rawModel == nullptr) {
                return nullptr;
            }
            if (mirrored) {
                rawModel->negateZAndReverseFaces();
            }
            LocTypeList::rawModelCache->put(rawModel, (jlong)i);
        }
    }
    jboolean resized = false;
    resized = (this->resizex != 128) || (this->resizey != 128) || (this->resizez != 128);
    jboolean translated = false;
    translated = (this->xoff != 0) || (this->yoff != 0) || (this->zoff != 0);
    jvm::Ref<RawModel> copy = jvm::jnew<RawModel>(rawModel, rotation == 0 && !resized && !translated, this->recol_s == nullptr, this->retex_s == nullptr, true);
    if (shape == 4 && rotation > 3) {
        copy->rotate256();
        copy->translate(45, 0, -45);
    }
    jint rotationQuadrant = rotation & 0x3;
    if (rotationQuadrant == 1) {
        copy->swapXz();
    } else if (rotationQuadrant == 2) {
        copy->negateXz();
    } else if (rotationQuadrant == 3) {
        copy->rotateCounterClockwiseXY();
    }
    jint j = 0;
    if (this->recol_s != nullptr) {
        for (j = 0; j < this->recol_s.length(); j++) {
            if ((this->recol_p == nullptr) || (this->recol_p.length() <= j)) {
                copy->recolor(this->recol_s[j], this->recol_d[j]);
            } else {
                copy->recolor(this->recol_s[j], client::locRecolorPalette[this->recol_p[j] & 0xFF]);
            }
        }
    }
    if (this->retex_s != nullptr) {
        for (j = 0; j < this->retex_s.length(); j++) {
            copy->retexture(this->retex_s[j], this->retex_d[j]);
        }
    }
    if (resized) {
        copy->resize(this->resizex, this->resizey, this->resizez);
    }
    if (translated) {
        copy->translate(this->xoff, this->yoff, this->zoff);
    }
    return copy;
}

// client!pb.c (I)V
void LocType::postDecode() {
    if (this->interactable == -1) {
        this->interactable = 0;
        if (this->models != nullptr && ((this->shapes == nullptr) || (this->shapes[0] == LocType::CENTREPIECE_STRAIGHT))) {
            this->interactable = 1;
        }
        for (jint i = 0; i < 5; i++) {
            if (this->ops[i] != nullptr) {
                this->interactable = 1;
                break;
            }
        }
    }
    if (this->supportitems == -1) {
        this->supportitems = this->blockwalk == 0 ? 0 : 1;
    }
}

// client!pb.d (I)Z
jboolean LocType::hasAreaSound() {
    if (this->multiLocs == nullptr) {
        return (this->bgsound != -1) || (this->bgsounds != nullptr);
    }
    for (jint i = 0; i < this->multiLocs.length(); i++) {
        if (this->multiLocs[i] != -1) {
            jvm::Ref<LocType> type = LocTypeList::get(this->multiLocs[i]);
            if ((type->bgsound != -1) || (type->bgsounds != nullptr)) {
                return true;
            }
        }
    }
    return false;
}

// client!pb.a (IIB)I
jint LocType::getParam(jint defaultValue, jint key) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<IntNode> value = jvm::jcast<IntNode>(this->params->get((jlong)key));
        return value == nullptr ? defaultValue : value->value;
    }
}

// client!pb.a (ILclient!wa;)V
void LocType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!pb.a (Lclient!wa;II)V
void LocType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    jint count = 0;
    jint len = 0;
    if (opcode == 1) {
        count = buffer->g1();
        if (count > 0) {
            if ((this->models == nullptr) || SceneGraph::levelsHidden) {
                this->shapes = jvm::JArray<jint>(count);
                this->models = jvm::JArray<jint>(count);
                for (len = 0; len < count; len++) {
                    this->models[len] = buffer->g2();
                    this->shapes[len] = buffer->g1();
                }
            } else {
                buffer->offset += count * 3;
            }
        }
    } else if (opcode == 2) {
        this->name = buffer->gjstr();
    } else if (opcode == 5) {
        count = buffer->g1();
        if (count > 0) {
            if ((this->models == nullptr) || SceneGraph::levelsHidden) {
                this->models = jvm::JArray<jint>(count);
                this->shapes = nullptr;
                for (len = 0; len < count; len++) {
                    this->models[len] = buffer->g2();
                }
            } else {
                buffer->offset += count * 2;
            }
        }
    } else if (opcode == 14) {
        this->width = buffer->g1();
    } else if (opcode == 15) {
        this->length = buffer->g1();
    } else if (opcode == 17) {
        this->blockwalk = 0;
        this->blockrange = false;
    } else if (opcode == 18) {
        this->blockrange = false;
    } else if (opcode == 19) {
        this->interactable = buffer->g1();
    } else if (opcode == 21) {
        this->hillskewType = (jbyte)1;
    } else if (opcode == 22) {
        this->computeVertexColors = true;
    } else if (opcode == 23) {
        this->occlude = true;
    } else if (opcode == 24) {
        this->anim = buffer->g2();
        if (this->anim == 65535) {
            this->anim = -1;
        }
    } else if (opcode == 27) {
        this->blockwalk = 1;
    } else if (opcode == 28) {
        this->walloff = buffer->g1();
    } else if (opcode == 29) {
        this->ambient = (jint)buffer->g1b();
    } else if (opcode == 39) {
        this->contrast = buffer->g1b() * 5;
    } else if (opcode >= 30 && opcode < 35) {
        this->ops[opcode - 30] = buffer->gjstr();
        if (this->ops[opcode - 30]->equalsIgnoreCase(LocalizedText::HIDDEN)) {
            this->ops[opcode - 30] = nullptr;
        }
    } else if (opcode == 40) {
        count = buffer->g1();
        this->recol_s = jvm::JArray<jshort>(count);
        this->recol_d = jvm::JArray<jshort>(count);
        for (len = 0; len < count; len++) {
            this->recol_s[len] = (jshort)buffer->g2();
            this->recol_d[len] = (jshort)buffer->g2();
        }
    } else if (opcode == 41) {
        count = buffer->g1();
        this->retex_d = jvm::JArray<jshort>(count);
        this->retex_s = jvm::JArray<jshort>(count);
        for (len = 0; len < count; len++) {
            this->retex_s[len] = (jshort)buffer->g2();
            this->retex_d[len] = (jshort)buffer->g2();
        }
    } else if (opcode == 42) {
        count = buffer->g1();
        this->recol_p = jvm::JArray<jbyte>(count);
        for (len = 0; len < count; len++) {
            this->recol_p[len] = buffer->g1b();
        }
    } else if (opcode == 60) {
        this->mapfunction = buffer->g2();
    } else if (opcode == 62) {
        this->mirror = true;
    } else if (opcode == 64) {
        this->active = false;
    } else if (opcode == 65) {
        this->resizex = buffer->g2();
    } else if (opcode == 66) {
        this->resizey = buffer->g2();
    } else if (opcode == 67) {
        this->resizez = buffer->g2();
    } else if (opcode == 69) {
        this->blocksides = buffer->g1();
    } else if (opcode == 70) {
        this->xoff = buffer->g2b();
    } else if (opcode == 71) {
        this->yoff = buffer->g2b();
    } else if (opcode == 72) {
        this->zoff = buffer->g2b();
    } else if (opcode == 73) {
        this->forcedecor = true;
    } else if (opcode == 74) {
        this->breakroutefinding = true;
    } else if (opcode == 75) {
        this->supportitems = buffer->g1();
    } else if ((opcode == 77) || (opcode == 92)) {
        count = -1;
        this->multiLocVarbit = buffer->g2();
        if (this->multiLocVarbit == 65535) {
            this->multiLocVarbit = -1;
        }
        this->multiLocVarp = buffer->g2();
        if (this->multiLocVarp == 65535) {
            this->multiLocVarp = -1;
        }
        if (opcode == 92) {
            count = buffer->g2();
            if (count == 65535) {
                count = -1;
            }
        }
        len = buffer->g1();
        this->multiLocs = jvm::JArray<jint>(len + 2);
        for (jint i = 0; i <= len; i++) {
            this->multiLocs[i] = buffer->g2();
            if (this->multiLocs[i] == 65535) {
                this->multiLocs[i] = -1;
            }
        }
        this->multiLocs[len + 1] = count;
    } else if (opcode == 78) {
        this->bgsound = buffer->g2();
        this->bgsoundrange = buffer->g1();
    } else if (opcode == 79) {
        this->bgsoundmin = buffer->g2();
        this->bgsoundmax = buffer->g2();
        this->bgsoundrange = buffer->g1();
        count = buffer->g1();
        this->bgsounds = jvm::JArray<jint>(count);
        for (len = 0; len < count; len++) {
            this->bgsounds[len] = buffer->g2();
        }
    } else if (opcode == 81) {
        this->hillskewType = (jbyte)2;
        this->hillskewAmount = (jshort)(buffer->g1() * 256);
    } else if (opcode == 82) {
        this->render = true;
    } else if (opcode == 88) {
        this->castshadow = false;
    } else if (opcode == 89) {
        this->allowrandomizedanimation = false;
    } else if (opcode == 90) {
        this->clipped = true;
    } else if (opcode == 91) {
        this->members = true;
    } else if (opcode == 93) {
        this->hillskewType = (jbyte)3;
        this->hillskewAmount = (jshort)buffer->g2();
    } else if (opcode == 94) {
        this->hillskewType = (jbyte)4;
    } else if (opcode == 95) {
        this->hillskewType = (jbyte)5;
    } else if (opcode == 96) {
        this->hasanimation = true;
    } else if (opcode == 97) {
        this->mapSceneRotated = true;
    } else if (opcode == 98) {
        this->dynamic = true;
    } else if (opcode == 99) {
        this->cursor1Op = buffer->g1();
        this->cursor1 = buffer->g2();
    } else if (opcode == 100) {
        this->cursor2Op = buffer->g1();
        this->cursor2 = buffer->g2();
    } else if (opcode == 101) {
        this->mapSceneAngleOffset = buffer->g1();
    } else if (opcode == 102) {
        this->mapscene = buffer->g2();
    } else if (opcode == 249) {
        count = buffer->g1();
        if (this->params == nullptr) {
            len = IntUtils::clp2(count);
            this->params = jvm::jnew<HashTable>(len);
        }
        for (len = 0; len < count; len++) {
            jboolean isString = buffer->g1() == 1;
            jint key = buffer->g3();
            jvm::Ref<Node> value;
            if (isString) {
                value = jvm::jnew<StringNode>(buffer->gjstr());
            } else {
                value = jvm::jnew<IntNode>(buffer->g4());
            }
            this->params->put(value, (jlong)key);
        }
    }
}

// client!pb.a (Z)Z
jboolean LocType::isReady() {
    if (this->models == nullptr) {
        return true;
    }
    jboolean ready = true;
    for (jint i = 0; i < this->models.length(); i++) {
        ready &= LocTypeList::modelsArchive->isFileReady(0, this->models[i] & 0xFFFF);
    }
    return ready;
}

// client!pb.a (IZZI)Lclient!td;
jvm::Ref<GlModel> LocType::getGlModel(jint rotation, jboolean animated, jint shape) {
    jint ambientIntensity = this->ambient + 64;
    jint diffuseIntensity = this->contrast * 5 + 768;
    jvm::Ref<GlModel> glModel;
    jint modelIndex = 0;
    jint i = 0;
    if (this->shapes == nullptr) {
        if (shape != 10) {
            return nullptr;
        }
        if (this->models == nullptr) {
            return nullptr;
        }
        modelIndex = this->models.length();
        if (modelIndex == 0) {
            return nullptr;
        }
        jlong cacheKey = INT64_C(0);
        for (jint j = 0; j < modelIndex; j++) {
            cacheKey = (jlong)this->models[j] + cacheKey * INT64_C(67783);
        }
        if (animated) {
            cacheKey = ~cacheKey;
        }
        glModel = jvm::jcast<GlModel>(LocTypeList::rawModelCache->get(cacheKey));
        if (glModel == nullptr) {
            jvm::Ref<RawModel> rawModel = nullptr;
            for (i = 0; i < modelIndex; i++) {
                rawModel = RawModel::create(LocTypeList::modelsArchive, this->models[i] & 0xFFFF);
                if (rawModel == nullptr) {
                    return nullptr;
                }
                if (modelIndex > 1) {
                    LocType::tempModels[i] = rawModel;
                }
            }
            if (modelIndex > 1) {
                rawModel = jvm::jnew<RawModel>(LocType::tempModels, modelIndex);
            }
            glModel = jvm::jnew<GlModel>(rawModel, ambientIntensity, diffuseIntensity, animated);
            LocTypeList::rawModelCache->put(glModel, cacheKey);
        }
    } else {
        modelIndex = -1;
        jint modelId = 0;
        for (modelId = 0; modelId < this->shapes.length(); modelId++) {
            if (this->shapes[modelId] == shape) {
                modelIndex = modelId;
                break;
            }
        }
        if (modelIndex == -1) {
            return nullptr;
        }
        modelId = this->models[modelIndex];
        if (animated) {
            modelId += 65536;
        }
        glModel = jvm::jcast<GlModel>(LocTypeList::rawModelCache->get((jlong)modelId));
        if (glModel == nullptr) {
            jvm::Ref<RawModel> rawModel = RawModel::create(LocTypeList::modelsArchive, modelId & 0xFFFF);
            if (rawModel == nullptr) {
                return nullptr;
            }
            glModel = jvm::jnew<GlModel>(rawModel, ambientIntensity, diffuseIntensity, animated);
            LocTypeList::rawModelCache->put(glModel, (jlong)modelId);
        }
    }
    jboolean mirrored = this->mirror;
    if (shape == 2 && rotation > 3) {
        mirrored = !mirrored;
    }
    jboolean noVerticalTransform = this->resizey == 128 && this->yoff == 0;
    jboolean noTransform = rotation == 0 && this->resizex == 128 && this->resizez == 128 && this->xoff == 0 && this->zoff == 0 && !mirrored;
    jvm::Ref<GlModel> copy = [&]() -> jvm::Ref<GlModel> { jboolean seq1 = this->recol_s == nullptr; jboolean seq2 = glModel->getAmbientIntensity() == ambientIntensity; return glModel->deepCopy(noTransform, noVerticalTransform, seq1, seq2, rotation == 0 && !mirrored, true, diffuseIntensity == glModel->getDiffuseIntensity(), !mirrored, this->retex_s == nullptr); }();
    if (mirrored) {
        copy->mirrorZ();
    }
    if (shape == 4 && rotation > 3) {
        copy->rotate45Degrees();
        copy->translate(45, 0, -45);
    }
    jint rotationQuadrant = rotation & 0x3;
    if (rotationQuadrant == 1) {
        copy->rotateCounterClockwiseAll();
    } else if (rotationQuadrant == 2) {
        copy->rotate180All();
    } else if (rotationQuadrant == 3) {
        copy->rotateClockwiseAll();
    }
    if (this->recol_s != nullptr) {
        for (i = 0; i < this->recol_s.length(); i++) {
            copy->recolor(this->recol_s[i], this->recol_d[i]);
        }
    }
    if (this->retex_s != nullptr) {
        for (i = 0; i < this->retex_s.length(); i++) {
            copy->retexture(this->retex_s[i], this->retex_d[i]);
        }
    }
    if ((this->resizex != 128) || (this->resizey != 128) || (this->resizez != 128)) {
        copy->resize(this->resizex, this->resizey, this->resizez);
    }
    if ((this->xoff != 0) || (this->yoff != 0) || (this->zoff != 0)) {
        copy->translate(this->xoff, this->yoff, this->zoff);
    }
    if (ambientIntensity != copy->getAmbientIntensity()) {
        copy->setAmbientIntensity(ambientIntensity);
    }
    if (copy->getDiffuseIntensity() != diffuseIntensity) {
        copy->setDiffuseIntensity(diffuseIntensity);
    }
    return copy;
}

// client!pb.a (II[[III[[IZLclient!ek;BZI)Lclient!sm;
jvm::Ref<LocEntity> LocType::getStaticEntity(jint rotation, jint tileX, jvm::JArray<jvm::JArray<jint> > heightmap, jint shape, jint tileY, jvm::JArray<jvm::JArray<jint> > overlayHeightmap, jboolean shareLight, jvm::Ref<SoftwareIndexedSprite> shadowSprite, jboolean castShadow, jint plane) {
    jlong cacheKey = 0;
    if (GlRenderer::enabled) {
        if (this->shapes == nullptr) {
            cacheKey = (jlong)((this->id << 10) + rotation);
        } else {
            cacheKey = (jlong)(rotation + (this->id << 10) + (shape << 3));
        }
        jvm::Ref<LocEntity> entity = jvm::jcast<LocEntity>(LocTypeList::staticEntityCache->get(cacheKey));
        jvm::Ref<GlModel> glModel;
        jvm::Ref<SoftwareIndexedSprite> shadow;
        if (entity == nullptr) {
            glModel = this->getGlModel(rotation, false, shape);
            if (glModel == nullptr) {
                LocType::tempLocEntity->model = nullptr;
                LocType::tempLocEntity->sprite = nullptr;
                return LocType::tempLocEntity;
            }
            if (shape == 10 && rotation > 3) {
                glModel->rotateY(256);
            }
            if (castShadow) {
                shadow = glModel->projectShadow(shadowSprite);
            } else {
                shadow = nullptr;
            }
            entity = jvm::jnew<LocEntity>();
            entity->model = glModel;
            entity->sprite = shadow;
            LocTypeList::staticEntityCache->put(entity, cacheKey);
        } else {
            glModel = jvm::jcast<GlModel>(entity->model);
            shadow = entity->sprite;
        }
        jboolean mergeVertexColors = this->computeVertexColors & shareLight;
        jvm::Ref<GlModel> copy = glModel->deepCopy(this->hillskewType != 3, this->hillskewType == 0, true, true, true, !mergeVertexColors, true, true, true);
        if (this->hillskewType != 0) {
            copy->alignToTerrain((jint)this->hillskewType, (jint)this->hillskewAmount, glModel, heightmap, overlayHeightmap, tileX, tileY, plane);
        }
        copy->uploadBuffers(this->interactable == 0 && !this->dynamic, true, true, this->interactable == 0, true, false);
        LocType::tempLocEntity->model = copy;
        copy->mergeable = mergeVertexColors;
        LocType::tempLocEntity->sprite = shadow;
        return LocType::tempLocEntity;
    }
    if (this->shapes == nullptr) {
        cacheKey = (jlong)((this->id << 10) + rotation);
    } else {
        cacheKey = (jlong)((shape << 3) + ((this->id << 10) + rotation));
    }
    jboolean sharedLight = false;
    if (shareLight && this->computeVertexColors) {
        cacheKey |= JLONG_MIN;
        sharedLight = true;
    } else {
        sharedLight = false;
    }
    jvm::Ref<Entity> cachedEntity = jvm::jcast<Entity>(LocTypeList::staticEntityCache->get(cacheKey));
    if (cachedEntity == nullptr) {
        jvm::Ref<RawModel> rawModel = this->getRawModel(rotation, shape);
        if (rawModel == nullptr) {
            LocType::tempLocEntity->model = nullptr;
            return LocType::tempLocEntity;
        }
        rawModel->resetBones();
        if (shape == 10 && rotation > 3) {
            rawModel->rotate256();
        }
        if (sharedLight) {
            rawModel->ambient = (jshort)(this->ambient + 64);
            cachedEntity = rawModel;
            rawModel->contrast = (jshort)(this->contrast * 5 + 768);
            rawModel->calculateNormals();
        } else {
            cachedEntity = jvm::jnew<SoftwareModel>(rawModel, this->ambient + 64, this->contrast * 5 + 768, -50, -10, -50);
        }
        LocTypeList::staticEntityCache->put(cachedEntity, cacheKey);
    }
    if (sharedLight) {
        cachedEntity = (jvm::jcast<RawModel>(cachedEntity))->shallowCopy();
    }
    if (this->hillskewType != 0) {
        if (jvm::instanceOf<SoftwareModel>(cachedEntity)) {
            cachedEntity = (jvm::jcast<SoftwareModel>(cachedEntity))->alignToTerrain((jint)this->hillskewType, (jint)this->hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane, true);
        } else if (jvm::instanceOf<RawModel>(cachedEntity)) {
            cachedEntity = (jvm::jcast<RawModel>(cachedEntity))->placeOnTerrain((jint)this->hillskewType, (jint)this->hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane);
        }
    }
    LocType::tempLocEntity->model = cachedEntity;
    return LocType::tempLocEntity;
}

// client!pb.a (IILclient!ek;ILclient!tk;I[[IZII[[IIII)Lclient!sm;
jvm::Ref<LocEntity> LocType::getAnimatedEntity(jint plane, jint tileX, jvm::Ref<SoftwareIndexedSprite> shadowSprite, jint tileY, jvm::Ref<SeqType> seqType, jint rotation, jvm::JArray<jvm::JArray<jint> > heightmap, jboolean castShadow, jint currentFrame, jvm::JArray<jvm::JArray<jint> > overlayHeightmap, jint delayClock, jint shape, jint tweenFrame) {
    jlong cacheKey = 0;
    if (!GlRenderer::enabled) {
        if (this->shapes == nullptr) {
            cacheKey = (jlong)((this->id << 10) + rotation);
        } else {
            cacheKey = (jlong)(rotation + (this->id << 10) + (shape << 3));
        }
        jvm::Ref<SoftwareModel> softModel = jvm::jcast<SoftwareModel>(LocTypeList::animatedEntityCache->get(cacheKey));
        if (softModel == nullptr) {
            jvm::Ref<RawModel> rawModel = this->getRawModel(rotation, shape);
            if (rawModel == nullptr) {
                return nullptr;
            }
            softModel = jvm::jnew<SoftwareModel>(rawModel, this->ambient + 64, this->contrast * 5 + 768, -50, -10, -50);
            LocTypeList::animatedEntityCache->put(softModel, cacheKey);
        }
        jboolean copied = false;
        if (seqType != nullptr) {
            copied = true;
            softModel = jvm::jcast<SoftwareModel>(seqType->animateLocSoftware(currentFrame, delayClock, softModel, rotation, tweenFrame));
        }
        if (shape == 10 && rotation > 3) {
            if (!copied) {
                copied = true;
                softModel = jvm::jcast<SoftwareModel>(softModel->copyForLoc(true, true, true));
            }
            softModel->rotateY(256);
        }
        if (this->hillskewType != 0) {
            if (!copied) {
                softModel = jvm::jcast<SoftwareModel>(softModel->copyForLoc(true, true, true));
            }
            softModel = softModel->alignToTerrain((jint)this->hillskewType, (jint)this->hillskewAmount, heightmap, overlayHeightmap, tileX, tileY, plane, false);
        }
        LocType::tempLocEntity->model = softModel;
        return LocType::tempLocEntity;
    }
    if (this->shapes == nullptr) {
        cacheKey = (jlong)(rotation + (this->id << 10));
    } else {
        cacheKey = (jlong)((shape << 3) + ((this->id << 10) + rotation));
    }
    jvm::Ref<GlModel> cachedModel = jvm::jcast<GlModel>(LocTypeList::animatedEntityCache->get(cacheKey));
    if (cachedModel == nullptr) {
        cachedModel = this->getGlModel(rotation, true, shape);
        if (cachedModel == nullptr) {
            return nullptr;
        }
        cachedModel->createBones();
        cachedModel->uploadBuffers(false, false, false, false, false, true);
        LocTypeList::animatedEntityCache->put(cachedModel, cacheKey);
    }
    jboolean copied = false;
    jvm::Ref<GlModel> glModel = cachedModel;
    if (seqType != nullptr) {
        glModel = jvm::jcast<GlModel>(seqType->animateLocGl(delayClock, currentFrame, tweenFrame, rotation, cachedModel));
        copied = true;
    }
    if (shape == 10 && rotation > 3) {
        if (!copied) {
            glModel = jvm::jcast<GlModel>(glModel->copyForLoc(true, true, true));
            copied = true;
        }
        glModel->rotateY(256);
    }
    if (castShadow) {
        LocType::tempLocEntity->sprite = glModel->projectShadow(shadowSprite);
    } else {
        LocType::tempLocEntity->sprite = nullptr;
    }
    if (this->hillskewType != 0) {
        if (!copied) {
            glModel = jvm::jcast<GlModel>(glModel->copyForLoc(true, true, true));
        }
        glModel->alignToTerrain((jint)this->hillskewType, (jint)this->hillskewAmount, cachedModel, heightmap, overlayHeightmap, tileX, tileY, plane);
    }
    LocType::tempLocEntity->model = glModel;
    return LocType::tempLocEntity;
}

// client!pb.a (Lclient!na;II)Lclient!na;
jvm::Ref<JagString> LocType::getParam(jvm::Ref<JagString> defaultValue, jint key) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<StringNode> value = jvm::jcast<StringNode>(this->params->get((jlong)key));
        return value == nullptr ? defaultValue : value->value;
    }
}

// static initializers, in Java's textual order
void LocType::clinit() {
    tempModels = jvm::JArray<jvm::Ref<RawModel> >(4);
    tempLocEntity = jvm::jnew<LocEntity>();
    DEFAULT_NAME = JagString::parse(jvm::String("null"));
}


} // namespace rt4
