#include "world/Player.h"

#include <cmath>
#include <cstdint>

#include "audio/AreaSoundManager.h"
#include "client/Client.h"
#include "config/BasType.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareModel.h"
#include "net/HostName.h"
#include "ui/MiniMap.h"
#include "world/Camera.h"
#include "world/CharacterShadow.h"
#include "world/Equipment.h"
#include "world/HintArrows.h"
#include "world/Loc.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/PlayerSight.h"
#include "world/User.h"

namespace rt4 {

Player::Player() = default;
Player::~Player() = default;

int Player::getSound(Client& client) const {
    const Ref<BasType> bas = getBasType(client);
    if (movement.id == bas->idle) return idleSound;
    if (bas->run.has(movement.id)) return runSound;
    return bas->crawl.has(movement.id) ? crawlSound : walkSound;
}

int Player::getSize(Client& client) const { return appearance == nullptr || appearance->npcId == -1 ? size : client.npcTypes.get(appearance->npcId)->size; }

Text Player::getName(Client& client) const {
    Text name = username;
    if (!client.players.titlesBefore.empty()) name = client.players.titlesBefore.at(titleIndex) + name;
    if (!client.players.titlesAfter.empty()) name = name + client.players.titlesAfter.at(titleIndex);
    return name;
}

void Player::decodeAppearance(Client& client, Buffer& buffer) {
    buffer.offset = 0;
    const int flags = buffer.g1();
    const bool showsSkill = (flags & 4) != 0;
    const int moved = -size;
    size = (flags >> 3 & 7) + 1;
    xFine += (moved + getSize(client)) * 64;
    yFine += (moved + getSize(client)) * 64;
    titleIndex = flags >> 6 & 3;
    skullHeadIcon = buffer.g1b();
    prayerHeadIcon = buffer.g1b();
    team = 0;

    int npcId = -1;
    PlayerAppearance::Parts parts{{}};
    for (size_t i = 0; i < parts.size(); i++) {
        const int high = buffer.g1();
        if (high == 0) continue;
        const int part = high << 8 | buffer.g1();
        if (i == 0 && part == 65535) {
            npcId = buffer.g2();
            team = buffer.g1();
            break;
        }
        if (part < 32768) {
            parts[i] = (part - 256) | PlayerAppearance::KIT;
            continue;
        }
        const int obj = client.equipment.objIds.at(part - 32768);
        parts[i] = obj | PlayerAppearance::OBJ;
        const int objTeam = client.objTypes.get(obj)->team;
        if (objTeam != 0) team = objTeam;
    }
    PlayerAppearance::Colors colors;
    for (size_t i = 0; i < colors.size(); i++) {
        const int color = buffer.g1();
        colors[i] = color < client.playerModels.colorCount((int)i) ? color : 0;
    }
    basTypeId = buffer.g2();
    username = Base37::decode37(buffer.g8()).toTitleCase();
    combatLevel = buffer.g1();
    skill = showsSkill ? buffer.g2() : 0;
    combatLevelWithSummoning = showsSkill ? combatLevel : buffer.g1();
    combatRange = showsSkill ? 255 : buffer.g1();
    if (combatRange == 255) combatRange = -1;

    const int newRadius = buffer.g1();
    if (newRadius == 0) {
        client.areaSounds.remove(Ref<Player>(this));
    } else {
        bool isNew = newRadius != soundRadius;
        for (int* const sound : {&idleSound, &crawlSound, &walkSound, &runSound}) {
            const int id = buffer.g2();
            isNew |= id != *sound;
            *sound = id;
        }
        soundRadius = newRadius;
        if (isNew) client.areaSounds.addOrUpdate(Ref<Player>(this), client.user.plane);
    }
    soundRadius = newRadius;

    if (appearance == nullptr) appearance = makeOwned<PlayerAppearance>();
    const bool changesShape = appearance->npcId != npcId;
    appearance->set(client, colors, npcId, (flags & 1) != 0, parts, basTypeId);
    if (changesShape) {
        xFine = steps[0].x * 128 + getSize(client) * 64;
        yFine = steps[0].y * 128 + getSize(client) * 64;
    }
}

// Only while it is time for it. In place, but not turned: that comes with the body.
Ref<Model> Player::getAttachedModel(Client& client) {
    if (lowDetail || attachment.entity == nullptr) return nullptr;
    if (client.cycle >= attachment.end) {
        attachment.entity = nullptr;
        return nullptr;
    }
    if (client.cycle < attachment.start) return nullptr;
    const Ref<Model> model = castRef<Model>(instanceOf<Loc>(attachment.entity) ? castRef<Loc>(attachment.entity)->getEntity(client) : attachment.entity);
    return model;
}

void Player::render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) {
    if (appearance == nullptr) return;
    const PlayerSight::Place place = {pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y};
    const bool mayHide = client.playerSight.isOn && this != client.players.self.get() && !isKnown && size == 1 && appearance->npcId == -1 && attachment.entity == nullptr;
    if (!mayHide) isHidden = false;
    if (isHidden) return client.playerSight.look(*this, place);
    BodyPose pose = getPose(client, lowDetail);
    pose.waitsForRoom = this != client.players.self.get() && !isKnown;
    pose.isFar = isFarAway(pose.waitsForRoom, x, height, y, (float)getSize(client));
    if (pose.waitsForRoom) takeTurns(client, pose, x, height, y, (float)getSize(client));
    Ref<Model> body = appearance->getBodyModel(client, pose);
    if (body == nullptr) return;
    minY = body->getMinY();
    const auto drawBelow = [&](Model& model) { drawFlat(client, model, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, level); };
    if (client.preferences.characterShadowsOn && (appearance->npcId == -1 || client.npcTypes.get(appearance->npcId)->hasshadow)) {
        drawBelow(*client.characterShadow.make({0, 0, 160, 240, 1}, {body.get(), pose.movement.seq != nullptr ? pose.movement : pose.action, yaw, stretches, xFine, yFine, tileHeight}));
    }
    if (static_cast<const Object*>(client.players.self.get()) == static_cast<const Object*>(this)) {
        // Arrows around the user, towards the places that are marked
        const auto drawArrow = [&](const HintArrow& hint, int dx, int dy) {
            const int distance = Wrapping(dx) * dx + Wrapping(dy) * dy;  // in quarters of a tile, squared
            if (distance < 16 || distance > 360000) return;
            const int angle = truncToInt(std::atan2((double)dx, (double)dy) * 325.949) & 2047;
            const Ref<Model> arrow = client.hintArrows.make(hint.model, angle, xFine, yFine, tileHeight, *body);
            if (arrow != nullptr) drawBelow(*arrow);
        };
        for (int i = (int)client.miniMap.arrows.size() - 1; i >= 0; i--) {
            const HintArrow& arrow = client.miniMap.arrows[i];
            if (arrow.model == -1) continue;
            const int target = arrow.target;
            Ref<PathingEntity> entity;
            if (arrow.kind == HintArrow::NPC && target >= 0 && target < client.npcs.npcs.length()) entity = client.npcs.npcs.at(target);
            if (arrow.kind == HintArrow::PLAYER && target >= 0 && target < client.players.players.length()) entity = client.players.players.at(target);
            if (entity != nullptr) drawArrow(arrow, entity->xFine / 32 - xFine / 32, entity->yFine / 32 - yFine / 32);
            if (arrow.kind == HintArrow::TILE) drawArrow(arrow, (arrow.x - client.camera.originX) * 4 + 2 - xFine / 32, (arrow.y - client.camera.originY) * 4 + 2 - yFine / 32);
        }
    }
    lean(client, *body);
    const Slope slope = slopeAt(client, yaw);
    slope.apply(*body);
    Ref<Model> spotModel = lowDetail ? Ref<Model>() : getSpotModel(client, slope);
    const Ref<Model> attached = getAttachedModel(client);
    const auto show = [&](Model& model) {
        model.pickable = true;
        model.render(client, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, level);
    };
    if (!client.gl.enabled) {
        // Joined, their triangles are sorted together. Not in the original: what has depths for that gets them one by one.
        const bool joins = !client.rasteriser.takesModels();
        if (joins && spotModel != nullptr) {
            body = castRef<SoftwareModel>(body)->joinedWith(spotModel);
            spotModel = nullptr;
        }
        if (attached != nullptr) {  // which HD never draws
            const int dx = attachment.xFine - xFine, dy = attachment.yFine - yFine, up = attachment.height - tileHeight;
            // Turned back, because the body is turned as it is drawn
            const auto turn = [&](int angle) {
                if (angle == 512) attached->rotateClockwise();
                else if (angle == 1024) attached->rotate180();
                else if (angle == 1536) attached->rotateCounterClockwise();
            };
            attached->translate(dx, up, dy);
            turn(targetAngle);
            if (joins) body = castRef<SoftwareModel>(body)->joinedWith(attached);
            else show(*attached);
            turn(-targetAngle & 2047);
            attached->translate(-dx, -up, -dy);
        }
    }
    for (const Ref<Model>& model : {body, spotModel}) {
        if (model != nullptr) show(*model);
    }
    if (mayHide) client.playerSight.look(*this, place);
}

} // namespace rt4
