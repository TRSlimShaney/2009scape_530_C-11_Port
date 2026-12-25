#include "rt4/ObjType.h"

#include "rt4/Buffer.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocalizedText.h"
#include "rt4/Model.h"
#include "rt4/Node.h"
#include "rt4/ObjTypeList.h"
#include "rt4/RawModel.h"
#include "rt4/SeqType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareModel.h"
#include "rt4/StringNode.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<JagString> ObjType::DEFAULT_NAME;

ObjType::ObjType() {
    name = DEFAULT_NAME;
    ops = jvm::JArray<jvm::Ref<JagString> >{jvm::Ref<JagString>(), jvm::Ref<JagString>(), LocalizedText::TAKE, jvm::Ref<JagString>(), jvm::Ref<JagString>()};
    iops = jvm::JArray<jvm::Ref<JagString> >{jvm::Ref<JagString>(), jvm::Ref<JagString>(), jvm::Ref<JagString>(), jvm::Ref<JagString>(), LocalizedText::DROP};
}

ObjType::~ObjType() {
}

jvm::Ref<ObjType> ObjType::getCountVariant(int count) {
    if (countobj != nullptr && count > 1) {
        int countId = -1;
        for (int i = 0; i < 10; i++) {
            if (countco[i] <= count && countco[i] != 0) {
                countId = countobj[i];
            }
        }
        if (countId != -1) {
            return ObjTypeList::get(countId);
        }
    }
    return jvm::Ref<ObjType>(this);
}

void ObjType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void ObjType::postDecode() {
}

void ObjType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == ObjType::Opcodes::model) {
        model = buffer->g2();
    } else if (opcode == ObjType::Opcodes::name) {
        name = buffer->gjstr();
    } else if (opcode == ObjType::Opcodes::zoom2d) {
        zoom2d = buffer->g2();
    } else if (opcode == ObjType::Opcodes::xan2d) {
        xAngle2D = buffer->g2();
    } else if (opcode == ObjType::Opcodes::yan2d) {
        yAngle2D = buffer->g2();
    } else if (opcode == ObjType::Opcodes::xof2d) {
        xOffset2D = buffer->g2();
        if (xOffset2D > 32767) {
            xOffset2D -= 65536;
        }
    } else if (opcode == ObjType::Opcodes::yof2d) {
        yOffset2D = buffer->g2();
        if (yOffset2D > 32767) {
            yOffset2D -= 65536;
        }
    } else if (opcode == ObjType::Opcodes::stackable_yes) {
        stackable = 1;
    } else if (opcode == ObjType::Opcodes::cost) {
        cost = buffer->g4();
    } else if (opcode == ObjType::Opcodes::members) {
        members = true;
    } else if (opcode == ObjType::Opcodes::manwear) {
        manwear = buffer->g2();
    } else if (opcode == ObjType::Opcodes::manwear2) {
        manwear2 = buffer->g2();
    } else if (opcode == ObjType::Opcodes::womanwear) {
        womanwear = buffer->g2();
    } else if (opcode == ObjType::Opcodes::womanwear2) {
        womanwear2 = buffer->g2();
    } else if (opcode >= ObjType::Opcodes::op1 && opcode <= ObjType::Opcodes::op5) {
        ops[opcode - ObjType::Opcodes::op1] = buffer->gjstr();
        if (ops[opcode - ObjType::Opcodes::op1]->equalsIgnoreCase(LocalizedText::HIDDEN)) {
            ops[opcode - ObjType::Opcodes::op1] = nullptr;
        }
    } else if (opcode >= ObjType::Opcodes::iop1 && opcode <= ObjType::Opcodes::iop5) {
        iops[opcode - ObjType::Opcodes::iop1] = buffer->gjstr();
    } else {
        int count = 0;
        int i = 0;
        if (opcode == ObjType::Opcodes::recol) {
            count = buffer->g1();
            recol_d = jvm::JArray<int16_t>(count);
            recol_s = jvm::JArray<int16_t>(count);
            for (i = 0; i < count; i++) {
                recol_s[i] = (int16_t)buffer->g2();
                recol_d[i] = (int16_t)buffer->g2();
            }
        } else if (opcode == ObjType::Opcodes::retex) {
            count = buffer->g1();
            retex_d = jvm::JArray<int16_t>(count);
            retex_s = jvm::JArray<int16_t>(count);
            for (i = 0; i < count; i++) {
                retex_s[i] = (int16_t)buffer->g2();
                retex_d[i] = (int16_t)buffer->g2();
            }
        } else if (opcode == 42) {
            count = buffer->g1();
            recol_p = jvm::JArray<int8_t>(count);
            for (i = 0; i < count; i++) {
                recol_p[i] = buffer->g1b();
            }
        } else if (opcode == ObjType::Opcodes::stockmarket_yes) {
            stockMarket = true;
        } else if (opcode == ObjType::Opcodes::manwear3) {
            manwear3 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::womanwear3) {
            womanwear3 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::manhead) {
            manhead = buffer->g2();
        } else if (opcode == ObjType::Opcodes::womanhead) {
            womanhead = buffer->g2();
        } else if (opcode == ObjType::Opcodes::manhead2) {
            manhead2 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::womanhead2) {
            womanhead2 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::zan2d) {
            zAngle2D = buffer->g2();
        } else if (opcode == 96) {
            dummyItem = buffer->g1();
        } else if (opcode == ObjType::Opcodes::certlink) {
            certlink = buffer->g2();
        } else if (opcode == ObjType::Opcodes::certtemplate) {
            certtemplate = buffer->g2();
        } else if (opcode >= ObjType::Opcodes::countobj1 && opcode <= ObjType::Opcodes::countobj10) {
            if (countobj == nullptr) {
                countobj = jvm::JArray<int>(10);
                countco = jvm::JArray<int>(10);
            }
            countobj[opcode - ObjType::Opcodes::countobj1] = buffer->g2();
            countco[opcode - ObjType::Opcodes::countobj1] = buffer->g2();
        } else if (opcode == ObjType::Opcodes::resizex) {
            resizeX = buffer->g2();
        } else if (opcode == ObjType::Opcodes::resizey) {
            resizeY = buffer->g2();
        } else if (opcode == ObjType::Opcodes::resizez) {
            resizeZ = buffer->g2();
        } else if (opcode == ObjType::Opcodes::ambient) {
            ambient = (int)buffer->g1b();
        } else if (opcode == ObjType::Opcodes::contrast) {
            contrast = buffer->g1b() * 5;
        } else if (opcode == ObjType::Opcodes::team) {
            team = buffer->g1();
        } else if (opcode == 121) {
            lentLink = buffer->g2();
        } else if (opcode == 122) {
            lentTemplate = buffer->g2();
        } else if (opcode == 125) {
            manWearXOff = (int)buffer->g1b();
            manWearYOff = (int)buffer->g1b();
            manWearZOff = (int)buffer->g1b();
        } else if (opcode == 126) {
            womanWearXOff = (int)buffer->g1b();
            womanWearYOff = (int)buffer->g1b();
            womanWearZOff = (int)buffer->g1b();
        } else if (opcode == 127) {
            cursor1Op = buffer->g1();
            cursor1 = buffer->g2();
        } else if (opcode == 128) {
            cursor2Op = buffer->g1();
            cursor2 = buffer->g2();
        } else if (opcode == 129) {
            buffer->g1();
            buffer->g2();
        } else if (opcode == 130) {
            buffer->g1();
            buffer->g2();
        } else if (opcode == ObjType::Opcodes::params) {
            int size = buffer->g1();
            if (params == nullptr) {
                i = IntUtils::clp2(size);
                params = jvm::jnew<HashTable>(i);
            }
            for (i = 0; i < size; i++) {
                bool isString = buffer->g1() == 1;
                int key = buffer->g3();
                jvm::Ref<Node> value;
                if (isString) {
                    value = jvm::jnew<StringNode>(buffer->gjstr());
                } else {
                    value = jvm::jnew<IntNode>(buffer->g4());
                }
                params->put(value, (int64_t)key);
            }
        }
    }
}

int ObjType::getParam(int defaultValue, int id) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(params->get((int64_t)id));
        return node == nullptr ? defaultValue : node->value;
    }
}

jvm::Ref<JagString> ObjType::getParam(jvm::Ref<JagString> defaultValue, int id) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<StringNode> node = jvm::jcast<StringNode>(params->get((int64_t)id));
        return node == nullptr ? defaultValue : node->value;
    }
}

void ObjType::generateCertificate(jvm::Ref<ObjType> link, jvm::Ref<ObjType> template_) {
    name = link->name;
    zoom2d = template_->zoom2d;
    recol_s = template_->recol_s;
    recol_d = template_->recol_d;
    xAngle2D = template_->xAngle2D;
    yAngle2D = template_->yAngle2D;
    retex_d = template_->retex_d;
    model = template_->model;
    recol_p = template_->recol_p;
    zAngle2D = template_->zAngle2D;
    cost = link->cost;
    stackable = 1;
    yOffset2D = template_->yOffset2D;
    xOffset2D = template_->xOffset2D;
    retex_s = template_->retex_s;
    members = link->members;
}

void ObjType::generateLent(jvm::Ref<ObjType> link, jvm::Ref<ObjType> template_) {
    recol_p = link->recol_p;
    manWearYOff = link->manWearYOff;
    params = link->params;
    manwear3 = link->manwear3;
    womanwear = link->womanwear;
    manWearZOff = link->manWearZOff;
    iops = jvm::JArray<jvm::Ref<JagString> >(5);
    model = template_->model;
    zoom2d = template_->zoom2d;
    cost = 0;
    team = link->team;
    womanhead = link->womanhead;
    recol_s = link->recol_s;
    zAngle2D = template_->zAngle2D;
    manwear2 = link->manwear2;
    yAngle2D = template_->yAngle2D;
    manhead = link->manhead;
    manhead2 = link->manhead2;
    manWearXOff = link->manWearXOff;
    xAngle2D = template_->xAngle2D;
    yOffset2D = template_->yOffset2D;
    womanhead2 = link->womanhead2;
    womanWearXOff = link->womanWearXOff;
    recol_d = link->recol_d;
    womanWearYOff = link->womanWearYOff;
    womanWearZOff = link->womanWearZOff;
    xOffset2D = template_->xOffset2D;
    manwear = link->manwear;
    womanwear2 = link->womanwear2;
    name = link->name;
    retex_d = link->retex_d;
    retex_s = link->retex_s;
    ops = link->ops;
    members = link->members;
    womanwear3 = link->womanwear3;
    if (link->iops != nullptr) {
        for (int i = 0; i < 4; i++) {
            iops[i] = link->iops[i];
        }
    }
    iops[4] = LocalizedText::LENT_ITEM_RETURN;
}

bool ObjType::isHeadModelReady(bool female) {
    int headModel = manhead;
    int headModelAccessory = manhead2;
    if (female) {
        headModel = womanhead;
        headModelAccessory = womanhead2;
    }
    if (headModel == -1) {
        return true;
    }
    bool ready = ObjTypeList::modelsArchive->isFileReady(0, headModel);
    if (headModelAccessory != -1 && !ObjTypeList::modelsArchive->isFileReady(0, headModelAccessory)) {
        ready = false;
    }
    return ready;
}

bool ObjType::isWearModelReady(bool female) {
    int wear2 = manwear2;
    int wear1 = manwear;
    int wear3 = manwear3;
    if (female) {
        wear3 = womanwear3;
        wear1 = womanwear;
        wear2 = womanwear2;
    }
    if (wear1 == -1) {
        return true;
    }
    bool ready = ObjTypeList::modelsArchive->isFileReady(0, wear1);
    if (wear2 != -1 && !ObjTypeList::modelsArchive->isFileReady(0, wear2)) {
        ready = false;
    }
    if (wear3 != -1 && !ObjTypeList::modelsArchive->isFileReady(0, wear3)) {
        ready = false;
    }
    return ready;
}

jvm::Ref<Model> ObjType::getModel(int nextFrame, int tweenDelta, jvm::Ref<SeqType> seqType, int count, int frame) {
    if (countobj != nullptr && count > 1) {
        int countId = -1;
        for (int i = 0; i < 10; i++) {
            if (count >= countco[i] && countco[i] != 0) {
                countId = countobj[i];
            }
        }
        if (countId != -1) {
            return ObjTypeList::get(countId)->getModel(nextFrame, tweenDelta, seqType, 1, frame);
        }
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(ObjTypeList::models->get((int64_t)id));
    if (model == nullptr) {
        jvm::Ref<RawModel> model2 = RawModel::create(ObjTypeList::modelsArchive, this->model);
        if (model2 == nullptr) {
            return nullptr;
        }
        int i = 0;
        if (recol_s != nullptr) {
            for (i = 0; i < recol_s.length(); i++) {
                if ((recol_p == nullptr) || (i >= recol_p.length())) {
                    model2->recolor(recol_s[i], recol_d[i]);
                } else {
                    model2->recolor(recol_s[i], client::objRecolorPalette[recol_p[i] & 0xFF]);
                }
            }
        }
        if (retex_s != nullptr) {
            for (i = 0; i < retex_s.length(); i++) {
                model2->retexture(retex_s[i], retex_d[i]);
            }
        }
        model = model2->createModel(ambient + 64, contrast + 768, -50, -10, -50);
        if ((resizeX != 128) || (resizeY != 128) || (resizeZ != 128)) {
            model->resize(resizeX, resizeY, resizeZ);
        }
        model->pickable = true;
        if (GlRenderer::enabled) {
            (jvm::jcast<GlModel>(model))->uploadBuffers(false, false, false, false, false, true);
        }
        ObjTypeList::models->put(model, (int64_t)id);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, nextFrame, tweenDelta, frame);
    }
    return model;
}

jvm::Ref<SoftwareModel> ObjType::getInvModel() {
    jvm::Ref<RawModel> model = RawModel::create(ObjTypeList::modelsArchive, this->model);
    if (model == nullptr) {
        return nullptr;
    }
    int i = 0;
    if (recol_s != nullptr) {
        for (i = 0; i < recol_s.length(); i++) {
            if ((recol_p == nullptr) || (i >= recol_p.length())) {
                model->recolor(recol_s[i], recol_d[i]);
            } else {
                model->recolor(recol_s[i], client::objRecolorPalette[recol_p[i] & 0xFF]);
            }
        }
    }
    if (retex_s != nullptr) {
        for (i = 0; i < retex_s.length(); i++) {
            model->retexture(retex_s[i], retex_d[i]);
        }
    }
    jvm::Ref<SoftwareModel> softwareModel = model->createSoftwareModel(ambient + 64, 768 - -contrast);
    if ((resizeX != 128) || (resizeY != 128) || (resizeZ != 128)) {
        softwareModel->resize(resizeX, resizeY, resizeZ);
    }
    return softwareModel;
}

jvm::Ref<RawModel> ObjType::getHeadModel(bool female) {
    int head2 = manhead2;
    int head = manhead;
    if (female) {
        head2 = womanhead2;
        head = womanhead;
    }
    if (head == -1) {
        return nullptr;
    }
    jvm::Ref<RawModel> model = RawModel::create(ObjTypeList::modelsArchive, head);
    if (head2 != -1) {
        jvm::Ref<RawModel> model2 = RawModel::create(ObjTypeList::modelsArchive, head2);
        jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >{model, model2};
        model = jvm::jnew<RawModel>(models, 2);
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

jvm::Ref<RawModel> ObjType::getBodyModel(bool female) {
    int wear1 = manwear;
    int wear2 = manwear2;
    int wear3 = manwear3;
    if (female) {
        wear3 = womanwear3;
        wear1 = womanwear;
        wear2 = womanwear2;
    }
    if (wear1 == -1) {
        return nullptr;
    }
    jvm::Ref<RawModel> model = RawModel::create(ObjTypeList::modelsArchive, wear1);
    if (wear2 != -1) {
        jvm::Ref<RawModel> model2 = RawModel::create(ObjTypeList::modelsArchive, wear2);
        if (wear3 == -1) {
            jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >{model, model2};
            model = jvm::jnew<RawModel>(models, 2);
        } else {
            jvm::Ref<RawModel> model3 = RawModel::create(ObjTypeList::modelsArchive, wear3);
            jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >{model, model2, model3};
            model = jvm::jnew<RawModel>(models, 3);
        }
    }
    if (!female && ((manWearXOff != 0) || (manWearYOff != 0) || (manWearZOff != 0))) {
        model->translate(manWearXOff, manWearYOff, manWearZOff);
    }
    if (female && ((womanWearXOff != 0) || (womanWearYOff != 0) || (womanWearZOff != 0))) {
        model->translate(womanWearXOff, womanWearYOff, womanWearZOff);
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

// static initializers, in Java's textual order
void ObjType::clinit() {
    DEFAULT_NAME = JagString::parse(jvm::String("null"));
}

// ---- ObjType.Opcodes -------------------------------------------------------

constexpr int ObjType::Opcodes::model;
constexpr int ObjType::Opcodes::name;
constexpr int ObjType::Opcodes::zoom2d;
constexpr int ObjType::Opcodes::xan2d;
constexpr int ObjType::Opcodes::yan2d;
constexpr int ObjType::Opcodes::xof2d;
constexpr int ObjType::Opcodes::yof2d;
constexpr int ObjType::Opcodes::stackable_yes;
constexpr int ObjType::Opcodes::cost;
constexpr int ObjType::Opcodes::members;
constexpr int ObjType::Opcodes::manwear;
constexpr int ObjType::Opcodes::manwear2;
constexpr int ObjType::Opcodes::womanwear;
constexpr int ObjType::Opcodes::womanwear2;
constexpr int ObjType::Opcodes::op1;
constexpr int ObjType::Opcodes::op5;
constexpr int ObjType::Opcodes::iop1;
constexpr int ObjType::Opcodes::iop5;
constexpr int ObjType::Opcodes::recol;
constexpr int ObjType::Opcodes::retex;
constexpr int ObjType::Opcodes::stockmarket_yes;
constexpr int ObjType::Opcodes::manwear3;
constexpr int ObjType::Opcodes::womanwear3;
constexpr int ObjType::Opcodes::manhead;
constexpr int ObjType::Opcodes::womanhead;
constexpr int ObjType::Opcodes::manhead2;
constexpr int ObjType::Opcodes::womanhead2;
constexpr int ObjType::Opcodes::zan2d;
constexpr int ObjType::Opcodes::certlink;
constexpr int ObjType::Opcodes::certtemplate;
constexpr int ObjType::Opcodes::countobj1;
constexpr int ObjType::Opcodes::countobj10;
constexpr int ObjType::Opcodes::resizex;
constexpr int ObjType::Opcodes::resizey;
constexpr int ObjType::Opcodes::resizez;
constexpr int ObjType::Opcodes::ambient;
constexpr int ObjType::Opcodes::contrast;
constexpr int ObjType::Opcodes::team;
constexpr int ObjType::Opcodes::params;

ObjType::Opcodes::Opcodes() {
}

ObjType::Opcodes::~Opcodes() {
}

} // namespace rt4
