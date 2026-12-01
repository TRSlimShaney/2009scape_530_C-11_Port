// rt4/IdkType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/IdkType.h"

#include "rt4/Buffer.h"
#include "rt4/IdkTypeList.h"
#include "rt4/Js5.h"
#include "rt4/RawModel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IdkType ---------------------------------------------------------------

IdkType::IdkType() {
    this->head = jvm::JArray<jint>{-1, -1, -1, -1, -1};  // field initializer
}

IdkType::~IdkType() {
}

// client!dm.a (Z)Lclient!gb;
jvm::Ref<RawModel> IdkType::getHeadModel() {
    jint modelCount = 0;
    jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(5);
    for (jint i = 0; i < 5; i++) {
        if (this->head[i] != -1) {
            [&]() -> jvm::Ref<RawModel> { jint seq1 = modelCount++; return models[seq1] = RawModel::create(IdkTypeList::modelsArchive, this->head[i]); }();
        }
    }
    jvm::Ref<RawModel> model = jvm::jnew<RawModel>(models, modelCount);
    jint i = 0;
    if (this->recol_s != nullptr) {
        for (i = 0; i < this->recol_s.length(); i++) {
            model->recolor(this->recol_s[i], this->recol_d[i]);
        }
    }
    if (this->retex_s != nullptr) {
        for (i = 0; i < this->retex_s.length(); i++) {
            model->retexture(this->retex_s[i], this->retex_d[i]);
        }
    }
    return model;
}

// client!dm.a (I)Z
jboolean IdkType::isBodyModelReady() {
    if (this->model == nullptr) {
        return true;
    }
    jboolean ready = true;
    for (jint i = 0; i < this->model.length(); i++) {
        if (!IdkTypeList::modelsArchive->isFileReady(0, this->model[i])) {
            ready = false;
        }
    }
    return ready;
}

// client!dm.a (BLclient!wa;I)V
void IdkType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 1) {
        this->feature = buffer->g1();
        return;
    }
    jint count = 0;
    jint i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        this->model = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->model[i] = buffer->g2();
        }
    } else if (opcode == 3) {
        this->disable = true;
    } else if (opcode == 40) {
        count = buffer->g1();
        this->recol_d = jvm::JArray<jshort>(count);
        this->recol_s = jvm::JArray<jshort>(count);
        for (i = 0; i < count; i++) {
            this->recol_s[i] = (jshort)buffer->g2();
            this->recol_d[i] = (jshort)buffer->g2();
        }
    } else if (opcode == 41) {
        count = buffer->g1();
        this->retex_s = jvm::JArray<jshort>(count);
        this->retex_d = jvm::JArray<jshort>(count);
        for (i = 0; i < count; i++) {
            this->retex_s[i] = (jshort)buffer->g2();
            this->retex_d[i] = (jshort)buffer->g2();
        }
    } else if (opcode >= 60 && opcode < 70) {
        this->head[opcode - 60] = buffer->g2();
    }
}

// client!dm.b (B)Lclient!gb;
jvm::Ref<RawModel> IdkType::getBodyModel() {
    if (this->model == nullptr) {
        return nullptr;
    }
    jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(this->model.length());
    for (jint i = 0; i < this->model.length(); i++) {
        models[i] = RawModel::create(IdkTypeList::modelsArchive, this->model[i]);
    }
    jvm::Ref<RawModel> model;
    if (models.length() == 1) {
        model = models[0];
    } else {
        model = jvm::jnew<RawModel>(models, models.length());
    }
    jint i = 0;
    if (this->recol_s != nullptr) {
        for (i = 0; i < this->recol_s.length(); i++) {
            model->recolor(this->recol_s[i], this->recol_d[i]);
        }
    }
    if (this->retex_s != nullptr) {
        for (i = 0; i < this->retex_s.length(); i++) {
            model->retexture(this->retex_s[i], this->retex_d[i]);
        }
    }
    return model;
}

// client!dm.c (I)Z
jboolean IdkType::isHeadModelReady() {
    jboolean ready = true;
    for (jint i = 0; i < 5; i++) {
        if (this->head[i] != -1 && !IdkTypeList::modelsArchive->isFileReady(0, this->head[i])) {
            ready = false;
        }
    }
    return ready;
}

// client!dm.a (ILclient!wa;)V
void IdkType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}


} // namespace rt4
