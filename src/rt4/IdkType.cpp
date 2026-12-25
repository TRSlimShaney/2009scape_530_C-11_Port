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

IdkType::IdkType() {
    head = jvm::JArray<int>{-1, -1, -1, -1, -1};
}

IdkType::~IdkType() {
}

jvm::Ref<RawModel> IdkType::getHeadModel() {
    int modelCount = 0;
    jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(5);
    for (int i = 0; i < 5; i++) {
        if (head[i] != -1) {
            [&]() -> jvm::Ref<RawModel> { int seq1 = modelCount++; return models[seq1] = RawModel::create(IdkTypeList::modelsArchive, head[i]); }();
        }
    }
    jvm::Ref<RawModel> model = jvm::jnew<RawModel>(models, modelCount);
    int i = 0;
    if (recol_s != nullptr) {
        for (i = 0; i < recol_s.length(); i++) {
            model->recolor(recol_s[i], recol_d[i]);
        }
    }
    if (retex_s != nullptr) {
        for (i = 0; i < retex_s.length(); i++) {
            model->retexture(retex_s[i], retex_d[i]);
        }
    }
    return model;
}

bool IdkType::isBodyModelReady() {
    if (model == nullptr) {
        return true;
    }
    bool ready = true;
    for (int i = 0; i < model.length(); i++) {
        if (!IdkTypeList::modelsArchive->isFileReady(0, model[i])) {
            ready = false;
        }
    }
    return ready;
}

void IdkType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        feature = buffer->g1();
        return;
    }
    int count = 0;
    int i = 0;
    if (opcode == 2) {
        count = buffer->g1();
        model = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            model[i] = buffer->g2();
        }
    } else if (opcode == 3) {
        disable = true;
    } else if (opcode == 40) {
        count = buffer->g1();
        recol_d = jvm::JArray<int16_t>(count);
        recol_s = jvm::JArray<int16_t>(count);
        for (i = 0; i < count; i++) {
            recol_s[i] = (int16_t)buffer->g2();
            recol_d[i] = (int16_t)buffer->g2();
        }
    } else if (opcode == 41) {
        count = buffer->g1();
        retex_s = jvm::JArray<int16_t>(count);
        retex_d = jvm::JArray<int16_t>(count);
        for (i = 0; i < count; i++) {
            retex_s[i] = (int16_t)buffer->g2();
            retex_d[i] = (int16_t)buffer->g2();
        }
    } else if (opcode >= 60 && opcode < 70) {
        head[opcode - 60] = buffer->g2();
    }
}

jvm::Ref<RawModel> IdkType::getBodyModel() {
    if (this->model == nullptr) {
        return nullptr;
    }
    jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(this->model.length());
    for (int i = 0; i < this->model.length(); i++) {
        models[i] = RawModel::create(IdkTypeList::modelsArchive, this->model[i]);
    }
    jvm::Ref<RawModel> model;
    if (models.length() == 1) {
        model = models[0];
    } else {
        model = jvm::jnew<RawModel>(models, models.length());
    }
    int i = 0;
    if (recol_s != nullptr) {
        for (i = 0; i < recol_s.length(); i++) {
            model->recolor(recol_s[i], recol_d[i]);
        }
    }
    if (retex_s != nullptr) {
        for (i = 0; i < retex_s.length(); i++) {
            model->retexture(retex_s[i], retex_d[i]);
        }
    }
    return model;
}

bool IdkType::isHeadModelReady() {
    bool ready = true;
    for (int i = 0; i < 5; i++) {
        if (head[i] != -1 && !IdkTypeList::modelsArchive->isFileReady(0, head[i])) {
            ready = false;
        }
    }
    return ready;
}

void IdkType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

} // namespace rt4
