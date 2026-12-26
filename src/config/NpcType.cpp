#include "config/NpcType.h"

#include <cstdint>

#include "cache/Js5.h"
#include "client/client.h"
#include "config/Animation.h"
#include "config/BasType.h"
#include "config/BasTypeList.h"
#include "config/NpcTypeList.h"
#include "config/VarpDomain.h"
#include "core/Array.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"

namespace rt4 {

NpcType::NpcType() {
    name = "null";
    ops = Array<Text>(5);
}

NpcType::~NpcType() = default;

Ref<NpcType> NpcType::getMultiNpc() {
    int varpValue = -1;
    if (multiNpcVarbit != -1) {
        varpValue = VarpDomain::getVarbit(multiNpcVarbit);
    } else if (multiNpcVarp != -1) {
        varpValue = VarpDomain::activeVarps[multiNpcVarp];
    }
    if ((varpValue < 0) || (varpValue >= multiNpcs.length() - 1) || (multiNpcs[varpValue] == -1)) {
        int defaultNpcId = multiNpcs[multiNpcs.length() - 1];
        return defaultNpcId == -1 ? Ref<NpcType>() : NpcTypeList::get(defaultNpcId);
    } else {
        return NpcTypeList::get(multiNpcs[varpValue]);
    }
}

bool NpcType::isMultiNpcValid() {
    if (multiNpcs == nullptr) {
        return true;
    }
    int varpValue = -1;
    if (multiNpcVarbit != -1) {
        varpValue = VarpDomain::getVarbit(multiNpcVarbit);
    } else if (multiNpcVarp != -1) {
        varpValue = VarpDomain::activeVarps[multiNpcVarp];
    }
    if ((varpValue < 0) || (varpValue >= multiNpcs.length() - 1) || (multiNpcs[varpValue] == -1)) {
        int defaultNpcId = multiNpcs[multiNpcs.length() - 1];
        return defaultNpcId != -1;
    } else {
        return true;
    }
}

bool NpcType::hasAreaSound() {
    if (multiNpcs == nullptr) {
        return (idleSound != -1) || (walkSound != -1) || (runSound != -1);
    }
    for (int i = 0; i < multiNpcs.length(); i++) {
        if (multiNpcs[i] != -1) {
            Ref<NpcType> npcType = NpcTypeList::get(multiNpcs[i]);
            if ((npcType->idleSound != -1) || (npcType->walkSound != -1) || (npcType->runSound != -1)) {
                return true;
            }
        }
    }
    return false;
}

// Also starts to load what is missing.
bool NpcType::areReady(const Array<int>& models) {
    bool isReady = true;
    for (const int model : models) isReady &= model == -1 || NpcTypeList::modelsArchive->isFileReady(0, model);
    return isReady;
}

void NpcType::recolor(RawModel& model) const {
    for (int i = 0; recol_s != nullptr && i < recol_s.length(); i++) {
        const bool usesPalette = recol_p != nullptr && i < recol_p.length();
        model.recolor(recol_s[i], usesPalette ? client::npcRecolorPalette[recol_p[i] & 0xFF] : recol_d[i]);
    }
    for (int i = 0; retex_s != nullptr && i < retex_s.length(); i++) model.retexture(retex_s[i], retex_d[i]);
}

Ref<Model> NpcType::getBodyModel(const BodyPose& pose) {
    if (multiNpcs != nullptr) {
        const Ref<NpcType> now = getMultiNpc();
        return now == nullptr ? Ref<Model>() : now->getBodyModel(pose);
    }
    const Ref<BasType> bas = bastypeid == -1 ? Ref<BasType>() : BasTypeList::get(bastypeid);
    Ref<Model> model = NpcTypeList::models.get(id);
    if (model == nullptr) {
        if (!areReady(modelIndices)) return nullptr;
        const int count = modelIndices.length();
        Array<Ref<RawModel>> parts(count);
        for (int i = 0; i < count; i++) {
            if (modelIndices[i] == -1) continue;
            parts[i] = RawModel::create(NpcTypeList::modelsArchive, modelIndices[i]);
            if (parts[i] == nullptr) continue;
            if (modeloffsets != nullptr && modeloffsets[i] != nullptr) parts[i]->translate(modeloffsets[i][0], modeloffsets[i][1], modeloffsets[i][2]);
            if (bas != nullptr && i < BodyPose::PARTS) bas->parts[i].place(*parts[i]);
        }
        const Ref<RawModel> whole = count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
        recolor(*whole);
        model = whole->createModel(ambient + 64, contrast + 850, -30, -50, -30);
        if (GlRenderer::enabled) castRef<GlModel>(model)->release(0, true);
        NpcTypeList::models.put(model, id);
    }
    static bool s_hasFailed = false;
    Ref<Model> body = animateBody(model, pose, bas.get(), s_hasFailed);
    if (body == nullptr) body = model->copyForEntity(true, true, true);
    if (resizeX != 128 || resizeY != 128) body->resize(resizeX, resizeY, resizeX);
    return body;
}

Ref<Model> NpcType::getHeadModel(const AnimationFrame& at) {
    if (multiNpcs != nullptr) {
        const Ref<NpcType> now = getMultiNpc();
        return now == nullptr ? Ref<Model>() : now->getHeadModel(at);
    }
    if (headmodels == nullptr) return nullptr;
    Ref<Model> model = NpcTypeList::headModels.get(id);
    if (model == nullptr) {
        if (!areReady(headmodels)) return nullptr;
        const int count = headmodels.length();
        Array<Ref<RawModel>> parts(count);
        for (int i = 0; i < count; i++) parts[i] = RawModel::create(NpcTypeList::modelsArchive, headmodels[i]);
        const Ref<RawModel> whole = count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
        recolor(*whole);
        model = whole->createModel(64, 768, -50, -10, -50);
        NpcTypeList::headModels.put(model, id);
    }
    return at.seq == nullptr ? model : at.seq->animateEntity(model, at.frame, at.nextFrame, at.time);
}

void NpcType::decodeField(int field, Buffer& buffer) {
    int count = 0;
    int i = 0;
    if (field == 1) {
        count = buffer.g1();
        modelIndices = Array<int>(count);
        for (i = 0; i < count; i++) {
            modelIndices[i] = buffer.g2();
            if (modelIndices[i] == 65535) {
                modelIndices[i] = -1;
            }
        }
    } else if (field == 2) {
        name = buffer.gjstr();
    } else if (field == 12) {
        size = buffer.g1();
    } else if (field >= 30 && field < 35) {
        ops[field - 30] = buffer.gjstr();
        if (ops[field - 30].equalsIgnoreCase(LocalizedText::HIDDEN)) {
            ops[field - 30] = nullptr;
        }
    } else if (field == 40) {
        count = buffer.g1();
        recol_d = Array<int16_t>(count);
        recol_s = Array<int16_t>(count);
        for (i = 0; i < count; i++) {
            recol_s[i] = (int16_t)buffer.g2();
            recol_d[i] = (int16_t)buffer.g2();
        }
    } else if (field == 41) {
        count = buffer.g1();
        retex_d = Array<int16_t>(count);
        retex_s = Array<int16_t>(count);
        for (i = 0; i < count; i++) {
            retex_s[i] = (int16_t)buffer.g2();
            retex_d[i] = (int16_t)buffer.g2();
        }
    } else if (field == 42) {
        count = buffer.g1();
        recol_p = Array<int8_t>(count);
        for (i = 0; i < count; i++) {
            recol_p[i] = buffer.g1b();
        }
    } else if (field == 60) {
        count = buffer.g1();
        headmodels = Array<int>(count);
        for (i = 0; i < count; i++) {
            headmodels[i] = buffer.g2();
        }
    } else if (field == 93) {
        minimapdisplay = false;
    } else if (field == 95) {
        combatLevel = buffer.g2();
    } else if (field == 97) {
        resizeX = buffer.g2();
    } else if (field == 98) {
        resizeY = buffer.g2();
    } else if (field == 99) {
        toprenderpriority = true;
    } else if (field == 100) {
        ambient = (int)buffer.g1b();
    } else if (field == 101) {
        contrast = buffer.g1b() * 5;
    } else if (field == 102) {
        headicon = buffer.g2();
    } else if (field == 103) {
        rotationspeed = buffer.g2();
    } else {
        int j = 0;
        if ((field == 106) || (field == 118)) {
            multiNpcVarbit = buffer.g2();
            count = -1;
            if (multiNpcVarbit == 65535) {
                multiNpcVarbit = -1;
            }
            multiNpcVarp = buffer.g2();
            if (multiNpcVarp == 65535) {
                multiNpcVarp = -1;
            }
            if (field == 118) {
                count = buffer.g2();
                if (count == 65535) {
                    count = -1;
                }
            }
            i = buffer.g1();
            multiNpcs = Array<int>(i + 2);
            for (j = 0; j <= i; j++) {
                multiNpcs[j] = buffer.g2();
                if (multiNpcs[j] == 65535) {
                    multiNpcs[j] = -1;
                }
            }
            multiNpcs[i + 1] = count;
        } else if (field == 107) {
            interactive = false;
        } else if (field == 109) {
            rotationflag = false;
        } else if (field == 111) {
            hasshadow = false;
        } else if (field == 113) {
            shadowcolor1 = (int16_t)buffer.g2();
            shadowcolor2 = (int16_t)buffer.g2();
        } else if (field == 114) {
            shadowcolormodifier1 = buffer.g1b();
            shadowcolormodifier2 = buffer.g1b();
        } else if (field == 115) {
            buffer.g1();
            buffer.g1();
        } else if (field == 119) {
            loginscreenproperties = buffer.g1b();
        } else if (field == 121) {
            modeloffsets = Array<Array<int>>(modelIndices.length());
            count = buffer.g1();
            for (i = 0; i < count; i++) {
                j = buffer.g1();
                Array<int> tempArray = modeloffsets[j] = Array<int>(3);
                tempArray[0] = (int)buffer.g1b();
                tempArray[1] = (int)buffer.g1b();
                tempArray[2] = (int)buffer.g1b();
            }
        } else if (field == 122) {
            hitBarId = buffer.g2();
        } else if (field == 123) {
            iconHeight = buffer.g2();
        } else if (field == 125) {
            spawndirection = buffer.g1b();
        } else if (field == 126) {
            minimapmarkerobjectentry = buffer.g2();
        } else if (field == 127) {
            bastypeid = buffer.g2();
        } else if (field == 128) {
            buffer.g1();
        } else if (field == 134) {
            idleSound = buffer.g2();
            if (idleSound == 65535) {
                idleSound = -1;
            }
            crawlSound = buffer.g2();
            if (crawlSound == 65535) {
                crawlSound = -1;
            }
            walkSound = buffer.g2();
            if (walkSound == 65535) {
                walkSound = -1;
            }
            runSound = buffer.g2();
            if (runSound == 65535) {
                runSound = -1;
            }
            soundRadius = buffer.g1();
        } else if (field == 135) {
            cursor1Op = buffer.g1();
            cursor1 = buffer.g2();
        } else if (field == 136) {
            cursor2Op = buffer.g1();
            cursor2 = buffer.g2();
        } else if (field == 137) {
            attackCursor = buffer.g2();
        } else if (field == 249) { params.decode(buffer); }
    }
}

} // namespace rt4
