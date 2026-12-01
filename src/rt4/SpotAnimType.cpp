// rt4/SpotAnimType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SpotAnimType.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/Model.h"
#include "rt4/RawModel.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SpotAnimType ----------------------------------------------------------

SpotAnimType::SpotAnimType() {
}

SpotAnimType::~SpotAnimType() {
}

// client!eg.a (Lclient!wa;B)V
void SpotAnimType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!eg.a (Lclient!wa;II)V
void SpotAnimType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 1) {
        this->modelId = buffer->g2();
    } else if (opcode == 2) {
        this->seqId = buffer->g2();
    } else if (opcode == 4) {
        this->resizeXZ = buffer->g2();
    } else if (opcode == 5) {
        this->resizeY = buffer->g2();
    } else if (opcode == 6) {
        this->angle = buffer->g2();
    } else if (opcode == 7) {
        this->ambient = buffer->g1();
    } else if (opcode == 8) {
        this->contrast = buffer->g1();
    } else if (opcode == 9) {
        this->alignToTerrain = true;
    } else {
        jint size = 0;
        jint count = 0;
        if (opcode == 40) {
            size = buffer->g1();
            this->recol_s = jvm::JArray<jshort>(size);
            this->recol_d = jvm::JArray<jshort>(size);
            for (count = 0; count < size; count++) {
                this->recol_s[count] = (jshort)buffer->g2();
                this->recol_d[count] = (jshort)buffer->g2();
            }
        } else if (opcode == 41) {
            size = buffer->g1();
            this->retex_s = jvm::JArray<jshort>(size);
            this->retex_d = jvm::JArray<jshort>(size);
            for (count = 0; count < size; count++) {
                this->retex_s[count] = (jshort)buffer->g2();
                this->retex_d[count] = (jshort)buffer->g2();
            }
        }
    }
}

// client!eg.a (IBII)Lclient!ak;
jvm::Ref<Model> SpotAnimType::constructModel(jint nextFrame, jint frame, jint frameClock) {
    jvm::Ref<Model> cachedModel = jvm::jcast<Model>(SpotAnimTypeList::models->get((jlong)this->id));
    if (cachedModel == nullptr) {
        jvm::Ref<RawModel> rawModel = RawModel::create(SpotAnimTypeList::modelsArchive, this->modelId);
        if (rawModel == nullptr) {
            return nullptr;
        }
        jint i = 0;
        if (this->recol_s != nullptr) {
            for (i = 0; i < this->recol_s.length(); i++) {
                rawModel->recolor(this->recol_s[i], this->recol_d[i]);
            }
        }
        if (this->retex_s != nullptr) {
            for (i = 0; i < this->retex_s.length(); i++) {
                rawModel->retexture(this->retex_s[i], this->retex_d[i]);
            }
        }
        cachedModel = rawModel->createModel(this->ambient + 64, this->contrast + 850, -30, -50, -30);
        SpotAnimTypeList::models->put(cachedModel, (jlong)this->id);
    }
    jvm::Ref<Model> model;
    if ((this->seqId == -1) || (frame == -1)) {
        model = cachedModel->copyForAnimation(true, true, true);
    } else {
        model = SeqTypeList::get(this->seqId)->animateSpotAnim(nextFrame, frameClock, frame, cachedModel);
    }
    if ((this->resizeXZ != 128) || (this->resizeY != 128)) {
        model->resize(this->resizeXZ, this->resizeY, this->resizeXZ);
    }
    if (this->angle != 0) {
        if (this->angle == 90) {
            model->rotateCounterClockwise();
        }
        if (this->angle == 180) {
            model->rotate180();
        }
        if (this->angle == 270) {
            model->rotateClockwise();
        }
    }
    return model;
}


} // namespace rt4
