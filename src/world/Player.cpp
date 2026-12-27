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

namespace rt4 {

UniqueArray<Text> Player::options = UniqueArray<Text>(8);
UniqueArray<int> Player::cursors = UniqueArray<int>(8);
UniqueArray<bool> Player::secondaryOptions = UniqueArray<bool>(8);
Text Player::password = "";
Text Player::usernameInput = "";
int Player::inTutorialIsland = 0;
int Player::plane;
int Player::runEnergy = 0;
int Player::weight = 0;
int Player::worldId = -1;
int Player::rebootTimer = 0;
int64_t Player::name37;
Ref<HostName> Player::lastLogin;

Player::Player() = default;
Player::~Player() = default;

int Player::getSound() const {
    const Ref<BasType> bas = getBasType();
    if (movement.id == bas->idle) return idleSound;
    if (bas->run.has(movement.id)) return runSound;
    return bas->crawl.has(movement.id) ? crawlSound : walkSound;
}

void Player::setTutorialIsland() {
    const int x = theClient().camera.originX + (theClient().players.self->xFine >> 7), y = theClient().camera.originY + (theClient().players.self->yFine >> 7);
    const auto isIn = [&](int fromX, int toX, int fromY, int toY) { return x >= fromX && x <= toX && y >= fromY && y <= toY; };
    inTutorialIsland = (isIn(3053, 3156, 3056, 3136) && !isIn(3139, 3199, 3008, 3062)) || isIn(3072, 3118, 9492, 9535) ? 1 : 0;
}

int Player::getSize() const { return appearance == nullptr || appearance->npcId == -1 ? size : theClient().npcTypes.get(appearance->npcId)->size; }

Text Player::getName() const {
    Text name = username;
    if (!theClient().players.titlesBefore.empty()) name = theClient().players.titlesBefore.at(titleIndex) + name;
    if (!theClient().players.titlesAfter.empty()) name = name + theClient().players.titlesAfter.at(titleIndex);
    return name;
}

void Player::decodeAppearance(Buffer& buffer) {
    buffer.offset = 0;
    const int flags = buffer.g1();
    const bool showsSkill = (flags & 4) != 0;
    const int moved = -size;
    size = (flags >> 3 & 7) + 1;
    xFine += (moved + getSize()) * 64;
    yFine += (moved + getSize()) * 64;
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
        const int obj = theClient().equipment.objIds.at(part - 32768);
        parts[i] = obj | PlayerAppearance::OBJ;
        const int objTeam = theClient().objTypes.get(obj)->team;
        if (objTeam != 0) team = objTeam;
    }
    PlayerAppearance::Colors colors;
    for (size_t i = 0; i < colors.size(); i++) {
        const int color = buffer.g1();
        colors[i] = color < PlayerAppearance::colorCount((int)i) ? color : 0;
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
        AreaSoundManager::remove(Ref<Player>(this));
    } else {
        bool isNew = newRadius != soundRadius;
        for (int* const sound : {&idleSound, &crawlSound, &walkSound, &runSound}) {
            const int id = buffer.g2();
            isNew |= id != *sound;
            *sound = id;
        }
        soundRadius = newRadius;
        if (isNew) AreaSoundManager::addOrUpdate(Ref<Player>(this), plane);
    }
    soundRadius = newRadius;

    if (appearance == nullptr) appearance = makeOwned<PlayerAppearance>();
    const bool changesShape = appearance->npcId != npcId;
    appearance->set(colors, npcId, (flags & 1) != 0, parts, basTypeId);
    if (changesShape) {
        xFine = steps[0].x * 128 + getSize() * 64;
        yFine = steps[0].y * 128 + getSize() * 64;
    }
}

// Only while it is time for it. In place, but not turned: that comes with the body.
Ref<Model> Player::getAttachedModel() {
    if (lowDetail || attachment.entity == nullptr) return nullptr;
    if (Client::cycle >= attachment.end) {
        attachment.entity = nullptr;
        return nullptr;
    }
    if (Client::cycle < attachment.start) return nullptr;
    const Ref<Model> model = castRef<Model>(instanceOf<Loc>(attachment.entity) ? castRef<Loc>(attachment.entity)->getEntity() : attachment.entity);
    return model;
}

void Player::render(int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) {
    if (appearance == nullptr) return;
    const BodyPose pose = getPose(lowDetail);
    Ref<Model> body = appearance->getBodyModel(pose);
    if (body == nullptr) return;
    minY = body->getMinY();
    const auto drawBelow = [&](Model& model) { drawFlat(model, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, level); };
    if (theClient().preferences.characterShadowsOn && (appearance->npcId == -1 || theClient().npcTypes.get(appearance->npcId)->hasshadow)) {
        drawBelow(*CharacterShadow::make({0, 0, 160, 240, 1}, {body.get(), pose.movement.seq != nullptr ? pose.movement : pose.action, yaw, stretches, xFine, yFine, tileHeight}));
    }
    if (static_cast<const Object*>(theClient().players.self.get()) == static_cast<const Object*>(this)) {
        // Arrows around the user, towards the places that are marked
        const auto drawArrow = [&](const HintArrow& hint, int dx, int dy) {
            const int distance = Wrapping(dx) * dx + Wrapping(dy) * dy;  // in quarters of a tile, squared
            if (distance < 16 || distance > 360000) return;
            const int angle = truncToInt(std::atan2((double)dx, (double)dy) * 325.949) & 2047;
            const Ref<Model> arrow = HintArrows::make(hint.model, angle, xFine, yFine, tileHeight, *body);
            if (arrow != nullptr) drawBelow(*arrow);
        };
        for (int i = (int)theClient().miniMap.arrows.size() - 1; i >= 0; i--) {
            const HintArrow& arrow = theClient().miniMap.arrows[i];
            if (arrow.model == -1) continue;
            const int target = arrow.target;
            Ref<PathingEntity> entity;
            if (arrow.kind == HintArrow::NPC && target >= 0 && target < theClient().npcs.npcs.length()) entity = theClient().npcs.npcs.at(target);
            if (arrow.kind == HintArrow::PLAYER && target >= 0 && target < theClient().players.players.length()) entity = theClient().players.players.at(target);
            if (entity != nullptr) drawArrow(arrow, entity->xFine / 32 - xFine / 32, entity->yFine / 32 - yFine / 32);
            if (arrow.kind == HintArrow::TILE) drawArrow(arrow, (arrow.x - theClient().camera.originX) * 4 + 2 - xFine / 32, (arrow.y - theClient().camera.originY) * 4 + 2 - yFine / 32);
        }
    }
    lean(*body);
    const Slope slope = slopeAt(yaw);
    slope.apply(*body);
    Ref<Model> spotModel = lowDetail ? Ref<Model>() : getSpotModel(slope);
    const Ref<Model> attached = getAttachedModel();
    if (!theClient().gl.enabled) {
        if (spotModel != nullptr) body = castRef<SoftwareModel>(body)->joinedWith(spotModel);
        spotModel = nullptr;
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
            body = castRef<SoftwareModel>(body)->joinedWith(attached);
            turn(-targetAngle & 2047);
            attached->translate(-dx, -up, -dy);
        }
    }
    for (const Ref<Model>& model : {body, spotModel}) {
        if (model == nullptr) continue;
        model->pickable = true;
        model->render(yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, level);
    }
}

} // namespace rt4
