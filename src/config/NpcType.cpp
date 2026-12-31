#include "config/NpcType.h"

#include "client/Client.h"
#include "client/MemoryMeter.h"
#include <algorithm>

#include "cache/Js5.h"
#include "config/Animation.h"
#include "config/BasType.h"
#include "config/BasTypeList.h"
#include "config/NpcTypeList.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModels.h"
#include "graphics/SoftwareModel.h"
#include "world/NearModels.h"

namespace rt4 {

namespace {

// Also starts to load what is missing.
bool areReady(Client& client, ArrayView<const int> models) {
    bool isReady = true;
    for (const int model : models) isReady &= model == -1 || client.npcTypes.modelsArchive->isFileReady(model, 0);
    return isReady;
}

const int64_t FAR_KEY = (int64_t)1 << 32;  // tells the simpler models from the others

} // namespace

Ref<NpcType> NpcType::getVariant(Client& client) const {
    const int variant = variants.current(client);
    return variant == -1 ? Ref<NpcType>() : client.npcTypes.get(variant);
}

bool NpcType::hasAreaSound(Client& client) const {
    const auto hasSound = [](const NpcType& type) { return type.idleSound != -1 || type.walkSound != -1 || type.runSound != -1; };
    if (!variants) return hasSound(*this);
    return std::any_of(variants.ids.begin(), variants.ids.end(), [&](int id) { return id != -1 && hasSound(*client.npcTypes.get(id)); });
}

Ref<Model> NpcType::getBodyModel(Client& client, const BodyPose& pose) {
    if (variants) {
        const Ref<NpcType> now = getVariant(client);
        return now == nullptr ? Ref<Model>() : now->getBodyModel(client, pose);
    }
    const Ref<BasType> bas = bastypeid == -1 ? Ref<BasType>() : client.basTypes.get(bastypeid);
    const int64_t key = pose.isFar ? id | FAR_KEY : id;
    Ref<Model> model = client.npcTypes.models.get(key);
    if (model == nullptr) {
        if (!areReady(client, models) || (pose.waitsForRoom && !client.memoryMeter.hasRoomForModel())) return nullptr;
        const int count = models.length();
        UniqueArray<Ref<RawModel>> parts(count);
        for (int i = 0; i < count; i++) {
            if (models.at(i) == -1) continue;
            parts[i] = client.simpleModels.get(client.npcTypes.modelsArchive, models.at(i), pose.isFar);
            if (parts[i] == nullptr) continue;
            if (!modelOffsets.empty() && !modelOffsets.at(i).empty()) parts[i]->translate(modelOffsets.at(i)[0], modelOffsets.at(i)[1], modelOffsets.at(i)[2]);
            if (bas != nullptr && i < BodyPose::PARTS) bas->parts[i].place(*parts[i]);
        }
        const Ref<RawModel> whole = count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
        colors.apply(client, *whole);
        model = whole->createModel(client, ambient + 64, contrast + 850, -30, -50, -30);
        if (client.gl.enabled) castRef<GlModel>(model)->release(client, 0, true);
        if (client.nearModels.isOn()) {
            if (client.gl.enabled) castRef<GlModel>(model)->packToMove();
            else castRef<SoftwareModel>(model)->packToMove();
        }
        client.npcTypes.models.put(model, key);
    }
    Ref<Model> body = animateBody(client, model, pose, bas.get(), client.npcTypes.hasAnimationFailed);
    if (body == nullptr) body = model->copyForEntity(client, true, true, true);
    if (resizeX != 128 || resizeY != 128) body->resize(resizeX, resizeY, resizeX);
    return body;
}

Ref<Model> NpcType::getHeadModel(Client& client, const AnimationFrame& at) {
    if (variants) {
        const Ref<NpcType> now = getVariant(client);
        return now == nullptr ? Ref<Model>() : now->getHeadModel(client, at);
    }
    if (headModels.empty()) return nullptr;
    Ref<Model> model = client.npcTypes.headModels.get(id);
    if (model == nullptr) {
        if (!areReady(client, headModels)) return nullptr;
        const int count = headModels.length();
        UniqueArray<Ref<RawModel>> parts(count);
        for (int i = 0; i < count; i++) parts[i] = RawModel::create(client.npcTypes.modelsArchive, headModels.at(i));
        const Ref<RawModel> whole = count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
        colors.apply(client, *whole);
        model = whole->createModel(client, 64, 768, -50, -10, -50);
        client.npcTypes.headModels.put(model, id);
    }
    return at.seq == nullptr ? model : at.seq->animateEntity(client, model, at.frame, at.nextFrame, at.time);
}

void NpcType::decodeField(int field, Buffer& buffer) {
    if (field >= 30 && field < 35) {
        ops.at(field - 30) = readOp(buffer);
        return;
    }
    if (colors.decodeField(field, buffer)) return;
    switch (field) {
        case 1:
            models = UniqueArray<int>(buffer.g1());
            for (int& model : models) model = buffer.g2OrNone();
            break;
        case 2: name = buffer.gjstr(); break;
        case 12: size = buffer.g1(); break;
        case 60: headModels = buffer.g2s(buffer.g1()); break;
        case 93: minimapdisplay = false; break;
        case 95: combatLevel = buffer.g2(); break;
        case 97: resizeX = buffer.g2(); break;
        case 98: resizeY = buffer.g2(); break;
        case 99: toprenderpriority = true; break;
        case 100: ambient = buffer.g1b(); break;
        case 101: contrast = buffer.g1b() * 5; break;
        case 102: headicon = buffer.g2(); break;
        case 103: rotationspeed = buffer.g2(); break;
        case 106: case 118: variants.decode(buffer, field == 118); break;
        case 107: interactive = false; break;
        case 109: rotationflag = false; break;
        case 111: hasshadow = false; break;
        case 113:
            shadowcolor1 = (int16_t)buffer.g2();
            shadowcolor2 = (int16_t)buffer.g2();
            break;
        case 114:
            shadowcolormodifier1 = buffer.g1b();
            shadowcolormodifier2 = buffer.g1b();
            break;
        case 115: buffer.g2(); break;
        case 119: loginscreenproperties = buffer.g1b(); break;
        case 121:
            modelOffsets = UniqueArray<UniqueArray<int>>(models.length());
            for (int count = buffer.g1(); count > 0; count--) {
                UniqueArray<int>& offset = modelOffsets.at(buffer.g1());
                offset = UniqueArray<int>(3);
                for (int& each : offset) each = buffer.g1b();
            }
            break;
        case 122: hitBarId = buffer.g2(); break;
        case 123: iconHeight = buffer.g2(); break;
        case 125: spawndirection = buffer.g1b(); break;
        case 126: minimapmarkerobjectentry = buffer.g2(); break;
        case 127: bastypeid = buffer.g2(); break;
        case 128: buffer.g1(); break;
        case 134:
            for (int* const sound : {&idleSound, &crawlSound, &walkSound, &runSound}) *sound = buffer.g2OrNone();
            soundRadius = buffer.g1();
            break;
        case 135:
            cursor1Op = buffer.g1();
            cursor1 = buffer.g2();
            break;
        case 136:
            cursor2Op = buffer.g1();
            cursor2 = buffer.g2();
            break;
        case 137: attackCursor = buffer.g2(); break;
        case 249: params.decode(buffer); break;
    }
}

} // namespace rt4
