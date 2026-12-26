#include "world/Npc.h"

#include <cstdint>

#include "client/Client.h"
#include "config/BasType.h"
#include "config/NpcType.h"
#include "config/Preferences.h"
#include "core/Object.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareModel.h"
#include "world/CharacterShadow.h"

namespace rt4 {

Npc::Npc() = default;
Npc::~Npc() = default;

void Npc::setType(const Ref<NpcType>& newType) {
    type = newType;
    size = type->size;
    basTypeId = type->bastypeid;
}

int Npc::getSound() const {
    const Ref<NpcType> now = type->multiNpcs == nullptr ? type : type->getMultiNpc();
    if (now == nullptr) return -1;
    const Ref<BasType> bas = getBasType();
    if (movement.id == bas->idle) return now->idleSound;
    if (bas->run.has(movement.id)) return now->runSound;
    return bas->crawl.has(movement.id) ? now->crawlSound : now->walkSound;
}

int Npc::getBasId() const {
    if (Client::game != 0 && type->multiNpcs != nullptr) {
        const Ref<NpcType> now = type->getMultiNpc();
        if (now != nullptr && now->bastypeid != -1) return now->bastypeid;
    }
    return basTypeId;
}

bool Npc::turnsAsItWalks() const { return type->rotationflag; }

void Npc::render(int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) {
    if (type == nullptr) return;
    const BodyPose pose = getPose(false);
    Ref<Model> body = type->getBodyModel(pose);
    if (body == nullptr) return;
    minY = body->getMinY();
    const Ref<NpcType> now = type->multiNpcs == nullptr ? type : type->getMultiNpc();
    if (Preferences::characterShadowsOn && now->hasshadow) {
        const CharacterShadow::Look look = {type->shadowcolor1, type->shadowcolor2, type->shadowcolormodifier1, type->shadowcolormodifier2, type->size};
        const Ref<Model> shadow = CharacterShadow::make(look, {body.get(), pose.movement.seq != nullptr ? pose.movement : pose.action, yaw, stretches, xFine, yFine, tileHeight});
        drawFlat(*shadow, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, level);
    }
    lean(*body);
    const Slope slope = slopeAt(yaw);
    slope.apply(*body);
    Ref<Model> spotModel = getSpotModel(slope);
    if (!GlRenderer::enabled && spotModel != nullptr) {
        body = castRef<SoftwareModel>(body)->joinedWith(spotModel);
        spotModel = nullptr;
    }
    for (const Ref<Model>& model : {body, spotModel}) {
        if (model == nullptr) continue;
        if (type->size == 1) model->pickable = true;
        model->render(yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, level);
    }
}

} // namespace rt4
