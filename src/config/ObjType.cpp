#include "config/ObjType.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "config/ObjTypeList.h"
#include "config/SeqType.h"
#include "core/Buffer.h"
#include "core/LocalizedText.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModels.h"
#include "graphics/SoftwareModel.h"

namespace rt4 {

namespace {

bool isReady(Client& client, int model) { return client.objTypes.modelsArchive->isFileReady(model, 0); }
Ref<RawModel> load(Client& client, int model) { return RawModel::create(client.objTypes.modelsArchive, model); }

} // namespace

ObjType::ObjType() : man{{-1, -1, -1}, {-1, -1}, 0, 0, 0}, woman(man) {
    ops = UniqueArray<Text>{Text(), Text(), LocalizedText::of(Phrase::TAKE), Text(), Text()};
    iops = UniqueArray<Text>{Text(), Text(), Text(), Text(), LocalizedText::of(Phrase::DROP)};
}

void ObjType::decodeField(int field, Buffer& buffer) {
    if (field >= 30 && field < 35) {
        ops.at(field - 30) = readOp(buffer);
        return;
    }
    if (field >= 35 && field < 40) {
        iops.at(field - 35) = buffer.gjstr();
        return;
    }
    if (field >= 100 && field < 110) {
        if (countobj.empty()) {
            countobj = UniqueArray<int>(10);
            countco = UniqueArray<int>(10);
        }
        countobj.at(field - 100) = buffer.g2();
        countco.at(field - 100) = buffer.g2();
        return;
    }
    if (colors.decodeField(field, buffer)) return;
    switch (field) {
        case 1: model = buffer.g2(); break;
        case 2: name = buffer.gjstr(); break;
        case 4: zoom2d = buffer.g2(); break;
        case 5: xAngle2D = buffer.g2(); break;
        case 6: yAngle2D = buffer.g2(); break;
        case 7: xOffset2D = buffer.g2b(); break;
        case 8: yOffset2D = buffer.g2b(); break;
        case 11: stackable = 1; break;
        case 12: cost = buffer.g4(); break;
        case 16: members = true; break;
        case 23: man.body[0] = buffer.g2(); break;
        case 24: man.body[1] = buffer.g2(); break;
        case 25: woman.body[0] = buffer.g2(); break;
        case 26: woman.body[1] = buffer.g2(); break;
        case 65: stockMarket = true; break;
        case 78: man.body[2] = buffer.g2(); break;
        case 79: woman.body[2] = buffer.g2(); break;
        case 90: man.head[0] = buffer.g2(); break;
        case 91: woman.head[0] = buffer.g2(); break;
        case 92: man.head[1] = buffer.g2(); break;
        case 93: woman.head[1] = buffer.g2(); break;
        case 95: zAngle2D = buffer.g2(); break;
        case 96: dummyItem = buffer.g1(); break;
        case 97: certlink = buffer.g2(); break;
        case 98: certtemplate = buffer.g2(); break;
        case 110: resizeX = buffer.g2(); break;
        case 111: resizeY = buffer.g2(); break;
        case 112: resizeZ = buffer.g2(); break;
        case 113: ambient = buffer.g1b(); break;
        case 114: contrast = buffer.g1b() * 5; break;
        case 115: team = buffer.g1(); break;
        case 121: lentLink = buffer.g2(); break;
        case 122: lentTemplate = buffer.g2(); break;
        case 125: case 126: {
            Worn& worn = field == 125 ? man : woman;
            for (int* const each : {&worn.x, &worn.y, &worn.z}) *each = buffer.g1b();
            break;
        }
        case 127:
            cursor1Op = buffer.g1();
            cursor1 = buffer.g2();
            break;
        case 128:
            cursor2Op = buffer.g1();
            cursor2 = buffer.g2();
            break;
        case 129: case 130: buffer.g3(); break;
        case 249: params.decode(buffer); break;
    }
}

Ref<ObjType> ObjType::getCountVariant(Client& client, int count) {
    int variant = -1;
    for (int i = 0; count > 1 && !countobj.empty() && i < countobj.length(); i++) {
        if (countco.at(i) != 0 && count >= countco.at(i)) variant = countobj.at(i);
    }
    return variant == -1 ? Ref<ObjType>(this) : client.objTypes.get(variant);
}

void ObjType::copyPicture(const ObjType& looks) {
    model = looks.model;
    zoom2d = looks.zoom2d;
    xAngle2D = looks.xAngle2D;
    yAngle2D = looks.yAngle2D;
    zAngle2D = looks.zAngle2D;
    xOffset2D = looks.xOffset2D;
    yOffset2D = looks.yOffset2D;
}

void ObjType::makeCertificate(const ObjType& link, const ObjType& looks) {
    copyPicture(looks);
    colors = looks.colors;
    name = link.name;
    cost = link.cost;
    members = link.members;
    stackable = 1;
}

void ObjType::makeLent(const ObjType& link, const ObjType& looks) {
    copyPicture(looks);
    colors = link.colors;
    man = link.man;
    woman = link.woman;
    name = link.name;
    members = link.members;
    team = link.team;
    params = link.params;
    cost = 0;
    ops = link.ops.clone();
    iops = UniqueArray<Text>(5);
    for (int i = 0; i < 4; i++) iops.at(i) = link.iops.at(i);
    iops[4] = LocalizedText::of(Phrase::LENT_ITEM_RETURN);
}

Ref<Model> ObjType::getModel(Client& client, int nextFrame, int time, const Ref<SeqType>& seq, int count, int frame) {
    const Ref<ObjType> shown = getCountVariant(client, count);
    if (shown.get() != this) return shown->getModel(client, nextFrame, time, seq, 1, frame);
    Ref<Model> made = client.objTypes.models.get(id);
    if (made == nullptr) {
        const Ref<RawModel> raw = load(client, model);
        if (raw == nullptr) return nullptr;
        colors.apply(client, *raw);
        made = raw->createModel(client, ambient + 64, contrast + 768, -50, -10, -50);
        if (isResized()) made->resize(resizeX, resizeY, resizeZ);
        made->pickable = true;
        if (client.gl.enabled) castRef<GlModel>(made)->release(client, 0, true);
        client.objTypes.models.put(made, id);
    }
    return seq == nullptr ? made : seq->animateEntity(client, made, frame, nextFrame, time);
}

Ref<SoftwareModel> ObjType::getInvModel(Client& client) const {
    const Ref<RawModel> raw = load(client, model);
    if (raw == nullptr) return nullptr;
    colors.apply(client, *raw);
    const Ref<SoftwareModel> made = raw->createSoftwareModel(client, ambient + 64, contrast + 768);
    if (isResized()) made->resize(resizeX, resizeY, resizeZ);
    return made;
}

bool ObjType::isHeadModelReady(Client& client, bool female) const {
    const int* const head = wornBy(female).head;
    if (head[0] == -1) return true;
    bool ready = isReady(client, head[0]);
    if (head[1] != -1) ready &= isReady(client, head[1]);
    return ready;
}

bool ObjType::isWearModelReady(Client& client, bool female) const {
    const int* const body = wornBy(female).body;
    if (body[0] == -1) return true;
    bool ready = isReady(client, body[0]);
    for (int i = 1; i < 3; i++) {
        if (body[i] != -1) ready &= isReady(client, body[i]);
    }
    return ready;
}

Ref<RawModel> ObjType::getHeadModel(Client& client, bool female) const {
    const int* const head = wornBy(female).head;
    if (head[0] == -1) return nullptr;
    Ref<RawModel> whole = load(client, head[0]);
    if (head[1] != -1) whole = makeRef<RawModel>(UniqueArray<Ref<RawModel>>{whole, load(client, head[1])}, 2);
    colors.applyWithoutPalette(client, *whole);
    return whole;
}

Ref<RawModel> ObjType::getBodyModel(Client& client, bool female, bool isFar) const {
    const auto load = [&](int id) { return client.simpleModels.get(client.objTypes.modelsArchive, id, isFar); };
    const Worn& worn = wornBy(female);
    if (worn.body[0] == -1) return nullptr;
    Ref<RawModel> whole = load(worn.body[0]);
    if (worn.body[1] != -1) {  // the third is only for things that have a second
        const bool hasThird = worn.body[2] != -1;
        const UniqueArray<Ref<RawModel>> parts{whole, load(worn.body[1]), hasThird ? load(worn.body[2]) : Ref<RawModel>()};
        whole = makeRef<RawModel>(parts, hasThird ? 3 : 2);
    }
    if (worn.x != 0 || worn.y != 0 || worn.z != 0) whole->translate(worn.x, worn.y, worn.z);
    colors.applyWithoutPalette(client, *whole);
    return whole;
}

} // namespace rt4
