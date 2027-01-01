#include "world/Npc.h"

#include <algorithm>
#include <cstdint>

#include "client/Client.h"
#include "config/BasType.h"
#include "config/NpcType.h"
#include "config/Preferences.h"
#include "core/Object.h"
#include "graphics/GlRenderer.h"
#include "graphics/Rasteriser.h"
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

int Npc::getSound(Client& client) const {
    const Ref<NpcType> now = type->variants ? type->getVariant(client) : type;
    if (now == nullptr) return -1;
    const Ref<BasType> bas = getBasType(client);
    if (movement.id == bas->idle) return now->idleSound;
    if (bas->run.has(movement.id)) return now->runSound;
    return bas->crawl.has(movement.id) ? now->crawlSound : now->walkSound;
}

int Npc::getBasId(Client& client) const {
    if (client.game != 0 && type->variants) {
        const Ref<NpcType> now = type->getVariant(client);
        if (now != nullptr && now->bastypeid != -1) return now->bastypeid;
    }
    return basTypeId;
}

bool Npc::turnsAsItWalks() const { return type->rotationflag; }

void Npc::render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) {
    if (type == nullptr) return;
    BodyPose pose = getPose(client, false);
    pose.waitsForRoom = !isKnown;
    pose.isFar = isFarAway(!isKnown, x, height, y, type->size * std::max(128, std::max(type->resizeX, type->resizeY)) / 128.0f);
    takeTurns(client, pose, x, height, y, (float)type->size);
    Ref<Model> body = type->getBodyModel(client, pose);
    if (body == nullptr) return;
    minY = body->getMinY();
    const Ref<NpcType> now = type->variants ? type->getVariant(client) : type;
    if (client.preferences.characterShadowsOn && now->hasshadow) {
        const CharacterShadow::Look look = {type->shadowcolor1, type->shadowcolor2, type->shadowcolormodifier1, type->shadowcolormodifier2, type->size};
        const Ref<Model> shadow = client.characterShadow.make(look, {body.get(), pose.movement.seq != nullptr ? pose.movement : pose.action, yaw, stretches, xFine, yFine, tileHeight});
        drawFlat(client, *shadow, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, level);
    }
    lean(client, *body);
    const Slope slope = slopeAt(client, yaw);
    slope.apply(*body);
    Ref<Model> spotModel = getSpotModel(client, slope);
    if (!client.gl.enabled && !client.rasteriser.takesModels() && spotModel != nullptr) {  // to be sorted together
        body = castRef<SoftwareModel>(body)->joinedWith(spotModel);
        spotModel = nullptr;
    }
    for (const Ref<Model>& model : {body, spotModel}) {
        if (model == nullptr) continue;
        if (type->size == 1) model->pickable = true;
        model->render(client, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, level);
    }
}

} // namespace rt4
