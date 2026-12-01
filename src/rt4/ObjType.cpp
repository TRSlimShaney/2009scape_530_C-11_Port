// rt4/ObjType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- ObjType ---------------------------------------------------------------

jvm::Ref<JagString> ObjType::DEFAULT_NAME;

ObjType::ObjType() {
    this->name = ObjType::DEFAULT_NAME;  // field initializer
    this->ops = jvm::JArray<jvm::Ref<JagString> >{jvm::Ref<JagString>(), jvm::Ref<JagString>(), LocalizedText::TAKE, jvm::Ref<JagString>(), jvm::Ref<JagString>()};  // field initializer
    this->iops = jvm::JArray<jvm::Ref<JagString> >{jvm::Ref<JagString>(), jvm::Ref<JagString>(), jvm::Ref<JagString>(), jvm::Ref<JagString>(), LocalizedText::DROP};  // field initializer
}

ObjType::~ObjType() {
}

// client!h.a (II)Lclient!h;
jvm::Ref<ObjType> ObjType::getCountVariant(jint count) {
    if (this->countobj != nullptr && count > 1) {
        jint countId = -1;
        for (jint i = 0; i < 10; i++) {
            if (this->countco[i] <= count && this->countco[i] != 0) {
                countId = this->countobj[i];
            }
        }
        if (countId != -1) {
            return ObjTypeList::get(countId);
        }
    }
    return jvm::Ref<ObjType>(this);
}

// client!h.a (ILclient!wa;)V
void ObjType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!h.c (I)V
void ObjType::postDecode() {
}

// client!h.a (BLclient!wa;I)V
void ObjType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == ObjType::Opcodes::model) {
        this->model = buffer->g2();
    } else if (opcode == ObjType::Opcodes::name) {
        this->name = buffer->gjstr();
    } else if (opcode == ObjType::Opcodes::zoom2d) {
        this->zoom2d = buffer->g2();
    } else if (opcode == ObjType::Opcodes::xan2d) {
        this->xAngle2D = buffer->g2();
    } else if (opcode == ObjType::Opcodes::yan2d) {
        this->yAngle2D = buffer->g2();
    } else if (opcode == ObjType::Opcodes::xof2d) {
        this->xOffset2D = buffer->g2();
        if (this->xOffset2D > 32767) {
            this->xOffset2D -= 65536;
        }
    } else if (opcode == ObjType::Opcodes::yof2d) {
        this->yOffset2D = buffer->g2();
        if (this->yOffset2D > 32767) {
            this->yOffset2D -= 65536;
        }
    } else if (opcode == ObjType::Opcodes::stackable_yes) {
        this->stackable = 1;
    } else if (opcode == ObjType::Opcodes::cost) {
        this->cost = buffer->g4();
    } else if (opcode == ObjType::Opcodes::members) {
        this->members = true;
    } else if (opcode == ObjType::Opcodes::manwear) {
        this->manwear = buffer->g2();
    } else if (opcode == ObjType::Opcodes::manwear2) {
        this->manwear2 = buffer->g2();
    } else if (opcode == ObjType::Opcodes::womanwear) {
        this->womanwear = buffer->g2();
    } else if (opcode == ObjType::Opcodes::womanwear2) {
        this->womanwear2 = buffer->g2();
    } else if (opcode >= ObjType::Opcodes::op1 && opcode <= ObjType::Opcodes::op5) {
        this->ops[opcode - ObjType::Opcodes::op1] = buffer->gjstr();
        if (this->ops[opcode - ObjType::Opcodes::op1]->equalsIgnoreCase(LocalizedText::HIDDEN)) {
            this->ops[opcode - ObjType::Opcodes::op1] = nullptr;
        }
    } else if (opcode >= ObjType::Opcodes::iop1 && opcode <= ObjType::Opcodes::iop5) {
        this->iops[opcode - ObjType::Opcodes::iop1] = buffer->gjstr();
    } else {
        jint count = 0;
        jint i = 0;
        if (opcode == ObjType::Opcodes::recol) {
            count = buffer->g1();
            this->recol_d = jvm::JArray<jshort>(count);
            this->recol_s = jvm::JArray<jshort>(count);
            for (i = 0; i < count; i++) {
                this->recol_s[i] = (jshort)buffer->g2();
                this->recol_d[i] = (jshort)buffer->g2();
            }
        } else if (opcode == ObjType::Opcodes::retex) {
            count = buffer->g1();
            this->retex_d = jvm::JArray<jshort>(count);
            this->retex_s = jvm::JArray<jshort>(count);
            for (i = 0; i < count; i++) {
                this->retex_s[i] = (jshort)buffer->g2();
                this->retex_d[i] = (jshort)buffer->g2();
            }
        } else if (opcode == 42) {
            count = buffer->g1();
            this->recol_p = jvm::JArray<jbyte>(count);
            for (i = 0; i < count; i++) {
                this->recol_p[i] = buffer->g1b();
            }
        } else if (opcode == ObjType::Opcodes::stockmarket_yes) {
            this->stockMarket = true;
        } else if (opcode == ObjType::Opcodes::manwear3) {
            this->manwear3 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::womanwear3) {
            this->womanwear3 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::manhead) {
            this->manhead = buffer->g2();
        } else if (opcode == ObjType::Opcodes::womanhead) {
            this->womanhead = buffer->g2();
        } else if (opcode == ObjType::Opcodes::manhead2) {
            this->manhead2 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::womanhead2) {
            this->womanhead2 = buffer->g2();
        } else if (opcode == ObjType::Opcodes::zan2d) {
            this->zAngle2D = buffer->g2();
        } else if (opcode == 96) {
            this->dummyItem = buffer->g1();
        } else if (opcode == ObjType::Opcodes::certlink) {
            this->certlink = buffer->g2();
        } else if (opcode == ObjType::Opcodes::certtemplate) {
            this->certtemplate = buffer->g2();
        } else if (opcode >= ObjType::Opcodes::countobj1 && opcode <= ObjType::Opcodes::countobj10) {
            if (this->countobj == nullptr) {
                this->countobj = jvm::JArray<jint>(10);
                this->countco = jvm::JArray<jint>(10);
            }
            this->countobj[opcode - ObjType::Opcodes::countobj1] = buffer->g2();
            this->countco[opcode - ObjType::Opcodes::countobj1] = buffer->g2();
        } else if (opcode == ObjType::Opcodes::resizex) {
            this->resizeX = buffer->g2();
        } else if (opcode == ObjType::Opcodes::resizey) {
            this->resizeY = buffer->g2();
        } else if (opcode == ObjType::Opcodes::resizez) {
            this->resizeZ = buffer->g2();
        } else if (opcode == ObjType::Opcodes::ambient) {
            this->ambient = (jint)buffer->g1b();
        } else if (opcode == ObjType::Opcodes::contrast) {
            this->contrast = buffer->g1b() * 5;
        } else if (opcode == ObjType::Opcodes::team) {
            this->team = buffer->g1();
        } else if (opcode == 121) {
            this->lentLink = buffer->g2();
        } else if (opcode == 122) {
            this->lentTemplate = buffer->g2();
        } else if (opcode == 125) {
            this->manWearXOff = (jint)buffer->g1b();
            this->manWearYOff = (jint)buffer->g1b();
            this->manWearZOff = (jint)buffer->g1b();
        } else if (opcode == 126) {
            this->womanWearXOff = (jint)buffer->g1b();
            this->womanWearYOff = (jint)buffer->g1b();
            this->womanWearZOff = (jint)buffer->g1b();
        } else if (opcode == 127) {
            this->cursor1Op = buffer->g1();
            this->cursor1 = buffer->g2();
        } else if (opcode == 128) {
            this->cursor2Op = buffer->g1();
            this->cursor2 = buffer->g2();
        } else if (opcode == 129) {
            buffer->g1();
            buffer->g2();
        } else if (opcode == 130) {
            buffer->g1();
            buffer->g2();
        } else if (opcode == ObjType::Opcodes::params) {
            jint size = buffer->g1();
            if (this->params == nullptr) {
                i = IntUtils::clp2(size);
                this->params = jvm::jnew<HashTable>(i);
            }
            for (i = 0; i < size; i++) {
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
}

// client!h.a (III)I
jint ObjType::getParam(jint defaultValue, jint id) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(this->params->get((jlong)id));
        return node == nullptr ? defaultValue : node->value;
    }
}

// client!h.a (ILclient!na;I)Lclient!na;
jvm::Ref<JagString> ObjType::getParam(jvm::Ref<JagString> defaultValue, jint id) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<StringNode> node = jvm::jcast<StringNode>(this->params->get((jlong)id));
        return node == nullptr ? defaultValue : node->value;
    }
}

// client!h.a (Lclient!h;Lclient!h;Z)V
void ObjType::generateCertificate(jvm::Ref<ObjType> link, jvm::Ref<ObjType> template_) {
    this->name = link->name;
    this->zoom2d = template_->zoom2d;
    this->recol_s = template_->recol_s;
    this->recol_d = template_->recol_d;
    this->xAngle2D = template_->xAngle2D;
    this->yAngle2D = template_->yAngle2D;
    this->retex_d = template_->retex_d;
    this->model = template_->model;
    this->recol_p = template_->recol_p;
    this->zAngle2D = template_->zAngle2D;
    this->cost = link->cost;
    this->stackable = 1;
    this->yOffset2D = template_->yOffset2D;
    this->xOffset2D = template_->xOffset2D;
    this->retex_s = template_->retex_s;
    this->members = link->members;
}

// client!h.a (BLclient!h;Lclient!h;)V
void ObjType::generateLent(jvm::Ref<ObjType> link, jvm::Ref<ObjType> template_) {
    this->recol_p = link->recol_p;
    this->manWearYOff = link->manWearYOff;
    this->params = link->params;
    this->manwear3 = link->manwear3;
    this->womanwear = link->womanwear;
    this->manWearZOff = link->manWearZOff;
    this->iops = jvm::JArray<jvm::Ref<JagString> >(5);
    this->model = template_->model;
    this->zoom2d = template_->zoom2d;
    this->cost = 0;
    this->team = link->team;
    this->womanhead = link->womanhead;
    this->recol_s = link->recol_s;
    this->zAngle2D = template_->zAngle2D;
    this->manwear2 = link->manwear2;
    this->yAngle2D = template_->yAngle2D;
    this->manhead = link->manhead;
    this->manhead2 = link->manhead2;
    this->manWearXOff = link->manWearXOff;
    this->xAngle2D = template_->xAngle2D;
    this->yOffset2D = template_->yOffset2D;
    this->womanhead2 = link->womanhead2;
    this->womanWearXOff = link->womanWearXOff;
    this->recol_d = link->recol_d;
    this->womanWearYOff = link->womanWearYOff;
    this->womanWearZOff = link->womanWearZOff;
    this->xOffset2D = template_->xOffset2D;
    this->manwear = link->manwear;
    this->womanwear2 = link->womanwear2;
    this->name = link->name;
    this->retex_d = link->retex_d;
    this->retex_s = link->retex_s;
    this->ops = link->ops;
    this->members = link->members;
    this->womanwear3 = link->womanwear3;
    if (link->iops != nullptr) {
        for (jint i = 0; i < 4; i++) {
            this->iops[i] = link->iops[i];
        }
    }
    this->iops[4] = LocalizedText::LENT_ITEM_RETURN;
}

// client!h.a (ZZ)Z
jboolean ObjType::isHeadModelReady(jboolean female) {
    jint headModel = this->manhead;
    jint headModelAccessory = this->manhead2;
    if (female) {
        headModel = this->womanhead;
        headModelAccessory = this->womanhead2;
    }
    if (headModel == -1) {
        return true;
    }
    jboolean ready = ObjTypeList::modelsArchive->isFileReady(0, headModel);
    if (headModelAccessory != -1 && !ObjTypeList::modelsArchive->isFileReady(0, headModelAccessory)) {
        ready = false;
    }
    return ready;
}

// client!h.a (BZ)Z
jboolean ObjType::isWearModelReady(jboolean female) {
    jint wear2 = this->manwear2;
    jint wear1 = this->manwear;
    jint wear3 = this->manwear3;
    if (female) {
        wear3 = this->womanwear3;
        wear1 = this->womanwear;
        wear2 = this->womanwear2;
    }
    if (wear1 == -1) {
        return true;
    }
    jboolean ready = ObjTypeList::modelsArchive->isFileReady(0, wear1);
    if (wear2 != -1 && !ObjTypeList::modelsArchive->isFileReady(0, wear2)) {
        ready = false;
    }
    if (wear3 != -1 && !ObjTypeList::modelsArchive->isFileReady(0, wear3)) {
        ready = false;
    }
    return ready;
}

// client!h.a (IIILclient!tk;II)Lclient!ak;
jvm::Ref<Model> ObjType::getModel(jint nextFrame, jint tweenDelta, jvm::Ref<SeqType> seqType, jint count, jint frame) {
    if (this->countobj != nullptr && count > 1) {
        jint countId = -1;
        for (jint i = 0; i < 10; i++) {
            if (count >= this->countco[i] && this->countco[i] != 0) {
                countId = this->countobj[i];
            }
        }
        if (countId != -1) {
            return ObjTypeList::get(countId)->getModel(nextFrame, tweenDelta, seqType, 1, frame);
        }
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(ObjTypeList::models->get((jlong)this->id));
    if (model == nullptr) {
        jvm::Ref<RawModel> model2 = RawModel::create(ObjTypeList::modelsArchive, this->model);
        if (model2 == nullptr) {
            return nullptr;
        }
        jint i = 0;
        if (this->recol_s != nullptr) {
            for (i = 0; i < this->recol_s.length(); i++) {
                if ((this->recol_p == nullptr) || (i >= this->recol_p.length())) {
                    model2->recolor(this->recol_s[i], this->recol_d[i]);
                } else {
                    model2->recolor(this->recol_s[i], client::objRecolorPalette[this->recol_p[i] & 0xFF]);
                }
            }
        }
        if (this->retex_s != nullptr) {
            for (i = 0; i < this->retex_s.length(); i++) {
                model2->retexture(this->retex_s[i], this->retex_d[i]);
            }
        }
        model = model2->createModel(this->ambient + 64, this->contrast + 768, -50, -10, -50);
        if ((this->resizeX != 128) || (this->resizeY != 128) || (this->resizeZ != 128)) {
            model->resize(this->resizeX, this->resizeY, this->resizeZ);
        }
        model->pickable = true;
        if (GlRenderer::enabled) {
            (jvm::jcast<GlModel>(model))->uploadBuffers(false, false, false, false, false, true);
        }
        ObjTypeList::models->put(model, (jlong)this->id);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, nextFrame, tweenDelta, frame);
    }
    return model;
}

// client!h.d (I)Lclient!w;
jvm::Ref<SoftwareModel> ObjType::getInvModel() {
    jvm::Ref<RawModel> model = RawModel::create(ObjTypeList::modelsArchive, this->model);
    if (model == nullptr) {
        return nullptr;
    }
    jint i = 0;
    if (this->recol_s != nullptr) {
        for (i = 0; i < this->recol_s.length(); i++) {
            if ((this->recol_p == nullptr) || (i >= this->recol_p.length())) {
                model->recolor(this->recol_s[i], this->recol_d[i]);
            } else {
                model->recolor(this->recol_s[i], client::objRecolorPalette[this->recol_p[i] & 0xFF]);
            }
        }
    }
    if (this->retex_s != nullptr) {
        for (i = 0; i < this->retex_s.length(); i++) {
            model->retexture(this->retex_s[i], this->retex_d[i]);
        }
    }
    jvm::Ref<SoftwareModel> softwareModel = model->createSoftwareModel(this->ambient + 64, 768 - -this->contrast);
    if ((this->resizeX != 128) || (this->resizeY != 128) || (this->resizeZ != 128)) {
        softwareModel->resize(this->resizeX, this->resizeY, this->resizeZ);
    }
    return softwareModel;
}

// client!h.a (ZB)Lclient!gb;
jvm::Ref<RawModel> ObjType::getHeadModel(jboolean female) {
    jint head2 = this->manhead2;
    jint head = this->manhead;
    if (female) {
        head2 = this->womanhead2;
        head = this->womanhead;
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

// client!h.a (ZI)Lclient!gb;
jvm::Ref<RawModel> ObjType::getBodyModel(jboolean female) {
    jint wear1 = this->manwear;
    jint wear2 = this->manwear2;
    jint wear3 = this->manwear3;
    if (female) {
        wear3 = this->womanwear3;
        wear1 = this->womanwear;
        wear2 = this->womanwear2;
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
    if (!female && ((this->manWearXOff != 0) || (this->manWearYOff != 0) || (this->manWearZOff != 0))) {
        model->translate(this->manWearXOff, this->manWearYOff, this->manWearZOff);
    }
    if (female && ((this->womanWearXOff != 0) || (this->womanWearYOff != 0) || (this->womanWearZOff != 0))) {
        model->translate(this->womanWearXOff, this->womanWearYOff, this->womanWearZOff);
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

// static initializers, in Java's textual order
void ObjType::clinit() {
    DEFAULT_NAME = JagString::parse(jvm::String("null"));
}


// ---- ObjType.Opcodes -------------------------------------------------------

constexpr jint ObjType::Opcodes::model;
constexpr jint ObjType::Opcodes::name;
constexpr jint ObjType::Opcodes::zoom2d;
constexpr jint ObjType::Opcodes::xan2d;
constexpr jint ObjType::Opcodes::yan2d;
constexpr jint ObjType::Opcodes::xof2d;
constexpr jint ObjType::Opcodes::yof2d;
constexpr jint ObjType::Opcodes::stackable_yes;
constexpr jint ObjType::Opcodes::cost;
constexpr jint ObjType::Opcodes::members;
constexpr jint ObjType::Opcodes::manwear;
constexpr jint ObjType::Opcodes::manwear2;
constexpr jint ObjType::Opcodes::womanwear;
constexpr jint ObjType::Opcodes::womanwear2;
constexpr jint ObjType::Opcodes::op1;
constexpr jint ObjType::Opcodes::op5;
constexpr jint ObjType::Opcodes::iop1;
constexpr jint ObjType::Opcodes::iop5;
constexpr jint ObjType::Opcodes::recol;
constexpr jint ObjType::Opcodes::retex;
constexpr jint ObjType::Opcodes::stockmarket_yes;
constexpr jint ObjType::Opcodes::manwear3;
constexpr jint ObjType::Opcodes::womanwear3;
constexpr jint ObjType::Opcodes::manhead;
constexpr jint ObjType::Opcodes::womanhead;
constexpr jint ObjType::Opcodes::manhead2;
constexpr jint ObjType::Opcodes::womanhead2;
constexpr jint ObjType::Opcodes::zan2d;
constexpr jint ObjType::Opcodes::certlink;
constexpr jint ObjType::Opcodes::certtemplate;
constexpr jint ObjType::Opcodes::countobj1;
constexpr jint ObjType::Opcodes::countobj10;
constexpr jint ObjType::Opcodes::resizex;
constexpr jint ObjType::Opcodes::resizey;
constexpr jint ObjType::Opcodes::resizez;
constexpr jint ObjType::Opcodes::ambient;
constexpr jint ObjType::Opcodes::contrast;
constexpr jint ObjType::Opcodes::team;
constexpr jint ObjType::Opcodes::params;

ObjType::Opcodes::Opcodes() {
}

ObjType::Opcodes::~Opcodes() {
}


} // namespace rt4
