#include "config/SpotAnimType.h"

#include "cache/Js5.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void SpotAnimType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void SpotAnimType::decode(Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        modelId = buffer->g2();
    } else if (opcode == 2) {
        seqId = buffer->g2();
    } else if (opcode == 4) {
        resizeXZ = buffer->g2();
    } else if (opcode == 5) {
        resizeY = buffer->g2();
    } else if (opcode == 6) {
        angle = buffer->g2();
    } else if (opcode == 7) {
        ambient = buffer->g1();
    } else if (opcode == 8) {
        contrast = buffer->g1();
    } else if (opcode == 9) {
        alignToTerrain = true;
    } else {
        int size = 0;
        int count = 0;
        if (opcode == 40) {
            size = buffer->g1();
            recol_s = JArray<int16_t>(size);
            recol_d = JArray<int16_t>(size);
            for (count = 0; count < size; count++) {
                recol_s[count] = (int16_t)buffer->g2();
                recol_d[count] = (int16_t)buffer->g2();
            }
        } else if (opcode == 41) {
            size = buffer->g1();
            retex_s = JArray<int16_t>(size);
            retex_d = JArray<int16_t>(size);
            for (count = 0; count < size; count++) {
                retex_s[count] = (int16_t)buffer->g2();
                retex_d[count] = (int16_t)buffer->g2();
            }
        }
    }
}

Ref<Model> SpotAnimType::constructModel(int nextFrame, int frame, int frameClock) {
    Ref<Model> cachedModel = jcast<Model>(SpotAnimTypeList::models->get((int64_t)id));
    if (cachedModel == nullptr) {
        Ref<RawModel> rawModel = RawModel::create(SpotAnimTypeList::modelsArchive, modelId);
        if (rawModel == nullptr) {
            return nullptr;
        }
        int i = 0;
        if (recol_s != nullptr) {
            for (i = 0; i < recol_s.length(); i++) {
                rawModel->recolor(recol_s[i], recol_d[i]);
            }
        }
        if (retex_s != nullptr) {
            for (i = 0; i < retex_s.length(); i++) {
                rawModel->retexture(retex_s[i], retex_d[i]);
            }
        }
        cachedModel = rawModel->createModel(ambient + 64, contrast + 850, -30, -50, -30);
        SpotAnimTypeList::models->put(cachedModel, (int64_t)id);
    }
    Ref<Model> model;
    if ((seqId == -1) || (frame == -1)) {
        model = cachedModel->copyForAnimation(true, true, true);
    } else {
        model = SeqTypeList::get(seqId)->animateSpotAnim(nextFrame, frameClock, frame, cachedModel);
    }
    if ((resizeXZ != 128) || (resizeY != 128)) {
        model->resize(resizeXZ, resizeY, resizeXZ);
    }
    if (angle != 0) {
        if (angle == 90) {
            model->rotateCounterClockwise();
        }
        if (angle == 180) {
            model->rotate180();
        }
        if (angle == 270) {
            model->rotateClockwise();
        }
    }
    return model;
}

} // namespace rt4
