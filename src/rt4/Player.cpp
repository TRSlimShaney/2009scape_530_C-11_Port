#include "rt4/Player.h"

#include <cmath>

#include "rt4/AreaSound.h"
#include "rt4/AreaSoundManager.h"
#include "rt4/BasType.h"
#include "rt4/Base37.h"
#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/Cross.h"
#include "rt4/Entity.h"
#include "rt4/Equipment.h"
#include "rt4/GameShell.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/GroundDecor.h"
#include "rt4/HashTable.h"
#include "rt4/HintArrowManager.h"
#include "rt4/JagString.h"
#include "rt4/Loc.h"
#include "rt4/LocType.h"
#include "rt4/LoginManager.h"
#include "rt4/MapMarker.h"
#include "rt4/MiniMap.h"
#include "rt4/Model.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/ParticleSystem.h"
#include "rt4/PathingEntity.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/PlayerList.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SceneGraph.h"
#include "rt4/Scenery.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ShadowModelList.h"
#include "rt4/SlotAnimation.h"
#include "rt4/SoftwareModel.h"
#include "rt4/SoundPlayer.h"
#include "rt4/SpotAnimType.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/Sprite.h"
#include "rt4/Sprites.h"
#include "rt4/Tile.h"
#include "rt4/Wall.h"
#include "rt4/WallDecor.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::Ref<JagString> > Player::options;
jvm::JArray<int> Player::cursors;
jvm::JArray<bool> Player::secondaryOptions;
jvm::Ref<JagString> Player::password;
jvm::Ref<JagString> Player::usernameInput;
int Player::inTutorialIsland = 0;
int Player::plane;
int Player::runEnergy = 0;
int Player::weight = 0;
int Player::worldId = -1;
int Player::rebootTimer = 0;
int64_t Player::name37;
jvm::Ref<PrivilegedRequest> Player::lastLogAddress;
int Player::glPaddingCount = 0;
jvm::JArray<jvm::JArray<int8_t> > Player::glPaddingBuffers;

Player::Player() {
}

Player::~Player() {
    Player::finalize();   // Java ran finalize() when the object became unreachable
}

void Player::animate(int delay, int seqId, jvm::Ref<Player> player) {
    if (seqId == player->seqId && seqId != -1) {
        jvm::Ref<SeqType> seqType = SeqTypeList::get(seqId);
        int exactmove = seqType->exactmove;
        if (exactmove == 1) {
            player->seqDelay = delay;
            player->seqDelayClock = 0;
            player->seqNextFrame = 1;
            player->seqFrame = 0;
            player->seqReplayCount = 0;
            SoundPlayer::playSeqSound(player->yFine, seqType, player->xFine, PlayerList::self == player, player->seqFrame);
        }
        if (exactmove == 2) {
            player->seqReplayCount = 0;
        }
    } else if ((seqId == -1) || (player->seqId == -1) || ([&]() -> bool { int seq1 = SeqTypeList::get(seqId)->priority; return seq1 >= SeqTypeList::get(player->seqId)->priority; }())) {
        player->seqNextFrame = 1;
        player->seqFrame = 0;
        player->seqDelay = delay;
        player->seqMovementSteps = player->movementQueueSize;
        player->seqReplayCount = 0;
        player->seqDelayClock = 0;
        player->seqId = seqId;
        if (player->seqId != -1) {
            SoundPlayer::playSeqSound(player->yFine, SeqTypeList::get(player->seqId), player->xFine, player == PlayerList::self, player->seqFrame);
        }
    }
}

void Player::applySlotAnimations(jvm::JArray<int> delays, jvm::JArray<int> seqIds, jvm::Ref<Player> player, jvm::JArray<int> masks) {
    for (int i = 0; i < seqIds.length(); i++) {
        int seqId = seqIds[i];
        int mask = masks[i];
        int delay = delays[i];
        int slot = 0;
        while (mask != 0 && slot < player->slotAnimations.length()) {
            if ((mask & 0x1) != 0) {
                if (seqId == -1) {
                    player->slotAnimations[slot] = nullptr;
                } else {
                    jvm::Ref<SeqType> seqType = SeqTypeList::get(seqId);
                    int exactmove = seqType->exactmove;
                    jvm::Ref<SlotAnimation> slotAnim = player->slotAnimations[slot];
                    if (slotAnim != nullptr) {
                        if (seqId == slotAnim->seqId) {
                            if (exactmove == 0) {
                                slotAnim = player->slotAnimations[slot] = nullptr;
                            } else if (exactmove == 1) {
                                slotAnim->replayCount = 0;
                                slotAnim->nextFrame = 1;
                                slotAnim->currentFrame = 0;
                                slotAnim->startDelay = delay;
                                slotAnim->delayClock = 0;
                                SoundPlayer::playSeqSound(player->yFine, seqType, player->xFine, player == PlayerList::self, 0);
                            } else if (exactmove == 2) {
                                slotAnim->replayCount = 0;
                            }
                        } else if (seqType->priority >= SeqTypeList::get(slotAnim->seqId)->priority) {
                            slotAnim = player->slotAnimations[slot] = nullptr;
                        }
                    }
                    if (slotAnim == nullptr) {
                        slotAnim = player->slotAnimations[slot] = jvm::jnew<SlotAnimation>();
                        slotAnim->seqId = seqId;
                        slotAnim->nextFrame = 1;
                        slotAnim->delayClock = 0;
                        slotAnim->startDelay = delay;
                        slotAnim->currentFrame = 0;
                        slotAnim->replayCount = 0;
                        SoundPlayer::playSeqSound(player->yFine, seqType, player->xFine, player == PlayerList::self, 0);
                    }
                }
            }
            slot++;
            mask = jvm::iushr(mask, 0x1);
        }
    }
}

int Player::getSound(jvm::Ref<Player> player) {
    int sound = player->walkSound;
    jvm::Ref<BasType> basType = player->getBasType();
    if (basType->idleAnimationId == player->movementSeqId) {
        sound = player->idleSound;
    } else if ((basType->runAnimationId == player->movementSeqId) || (player->movementSeqId == basType->runFullTurnAnimationId) || (player->movementSeqId == basType->runCWTurnAnimationId) || (basType->runCCWTurnAnimationId == player->movementSeqId)) {
        sound = player->runSound;
    } else if ((player->movementSeqId == basType->slowWalkAnimationId) || (player->movementSeqId == basType->slowWalkFullTurnAnimationId) || (player->movementSeqId == basType->slowWalkCWTurnAnimationId) || (player->movementSeqId == basType->slowWalkCCWTurnAnimationId)) {
        sound = player->crawlSound;
    }
    return sound;
}

void Player::setTutorialIsland() {
    inTutorialIsland = 0;
    int tileX = Camera::originX + (PlayerList::self->xFine >> 7);
    int tileY = (PlayerList::self->yFine >> 7) + Camera::originY;
    if (tileX >= 3053 && tileX <= 3156 && tileY >= 3056 && tileY <= 3136) {
        inTutorialIsland = 1;
    }
    if (tileX >= 3072 && tileX <= 3118 && tileY >= 9492 && tileY <= 9535) {
        inTutorialIsland = 1;
    }
    if (inTutorialIsland == 1 && tileX >= 3139 && tileX <= 3199 && tileY >= 3008 && tileY <= 3062) {
        inTutorialIsland = 0;
    }
}

void Player::updateAreaSound(jvm::Ref<Player> player) {
    jvm::Ref<AreaSound> areaSound = jvm::jcast<AreaSound>(AreaSoundManager::playerSounds->get(player->username->encode37()));
    if (areaSound == nullptr) {
        AreaSoundManager::add(player->movementQueueY[0], nullptr, 0, nullptr, player->movementQueueX[0], plane, player);
    } else {
        areaSound->update();
    }
}

void Player::invalidateGlModels() {
    if (!GlRenderer::enabled || LoginManager::glModelsInvalidated) {
        return;
    }
    jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > allTiles = SceneGraph::tiles;
    for (int p = 0; p < allTiles.length(); p++) {
        jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > planeTiles = allTiles[p];
        for (int x = 0; x < planeTiles.length(); x++) {
            for (int y = 0; y < planeTiles[x].length(); y++) {
                jvm::Ref<Tile> tile = planeTiles[x][y];
                if (tile != nullptr) {
                    jvm::Ref<GlModel> glModel;
                    if (tile->groundDecor != nullptr && jvm::instanceOf<GlModel>(tile->groundDecor->entity)) {
                        glModel = jvm::jcast<GlModel>(tile->groundDecor->entity);
                        if ((tile->groundDecor->key & INT64_MIN) == INT64_C(0)) {
                            glModel->uploadBuffers(false, true, true, false, true, true);
                        } else {
                            glModel->uploadBuffers(true, true, true, true, true, true);
                        }
                    }
                    if (tile->wallDecor != nullptr) {
                        if (jvm::instanceOf<GlModel>(tile->wallDecor->primary)) {
                            glModel = jvm::jcast<GlModel>(tile->wallDecor->primary);
                            if ((tile->wallDecor->key & INT64_MIN) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                        if (jvm::instanceOf<GlModel>(tile->wallDecor->secondary)) {
                            glModel = jvm::jcast<GlModel>(tile->wallDecor->secondary);
                            if ((INT64_MIN & tile->wallDecor->key) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                    }
                    if (tile->wall != nullptr) {
                        if (jvm::instanceOf<GlModel>(tile->wall->primary)) {
                            glModel = jvm::jcast<GlModel>(tile->wall->primary);
                            if ((tile->wall->key & INT64_MIN) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                        if (jvm::instanceOf<GlModel>(tile->wall->secondary)) {
                            glModel = jvm::jcast<GlModel>(tile->wall->secondary);
                            if ((INT64_MIN & tile->wall->key) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                    }
                    for (int i = 0; i < tile->sceneryLen; i++) {
                        if (jvm::instanceOf<GlModel>(tile->scenery[i]->entity)) {
                            jvm::Ref<GlModel> sceneryModel = jvm::jcast<GlModel>(tile->scenery[i]->entity);
                            if ((INT64_MIN & tile->scenery[i]->key) == INT64_C(0)) {
                                sceneryModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                sceneryModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                    }
                }
            }
        }
    }
    LoginManager::glModelsInvalidated = true;
}

void Player::renderCross(int unused0, int unused1, int unused2, int unused3) {
    if (Cross::type == 1) {
        Sprites::crosses[Cross::milliseconds / 100]->render(Cross::x - 8, Cross::y + -8);
    }
    if (Cross::type == 2) {
        Sprites::crosses[Cross::milliseconds / 100 + 4]->render(Cross::x - 8, Cross::y + -8);
    }
    setTutorialIsland();
}

int Player::getSize() {
    return (appearance == nullptr) || (appearance->npcId == -1) ? PathingEntity::getSize() : NpcTypeList::get(appearance->npcId)->size;
}

int Player::getBasId() {
    return basTypeId;
}

void Player::decodeAppearance(jvm::Ref<Buffer> buf) {
    buf->offset = 0;
    int flags = buf->g1();
    int npcId = -1;
    int gender = flags & 0x1;
    bool showSkillLevel = (flags & 0x4) != 0;
    int prevSize = PathingEntity::getSize();
    jvm::JArray<int> identikit = jvm::JArray<int>(12);
    setSize(((flags >> 3) & 0x7) + 1);
    titleIndex = (flags >> 6) & 0x3;
    xFine += (getSize() - prevSize) * 64;
    yFine += (getSize() - prevSize) * 64;
    skullHeadIcon = (int)buf->g1b();
    prayerHeadIcon = (int)buf->g1b();
    team = 0;
    int hi = 0;
    int lo = 0;
    int combined = 0;
    int teamId = 0;
    for (int i = 0; i < 12; i++) {
        hi = buf->g1();
        if (hi == 0) {
            identikit[i] = 0;
        } else {
            lo = buf->g1();
            combined = (hi << 8) + lo;
            if (i == 0 && combined == 65535) {
                npcId = buf->g2();
                team = buf->g1();
                break;
            }
            if (combined >= 32768) {
                combined = Equipment::objIds[combined - 32768];
                identikit[i] = combined | 0x40000000;
                teamId = ObjTypeList::get(combined)->team;
                if (teamId != 0) {
                    team = teamId;
                }
            } else {
                identikit[i] = (combined - 256) | INT32_MIN;
            }
        }
    }
    jvm::JArray<int> colors = jvm::JArray<int>(5);
    for (hi = 0; hi < 5; hi++) {
        lo = buf->g1();
        if ((lo < 0) || (lo >= PlayerAppearance::destinationBodyColors[hi].length())) {
            lo = 0;
        }
        colors[hi] = lo;
    }
    basTypeId = buf->g2();
    int64_t name37 = buf->g8();
    username = Base37::decode37(name37)->toTitleCase();
    combatLevel = buf->g1();
    if (showSkillLevel) {
        skill = buf->g2();
        combatLevelWithSummoning = combatLevel;
        combatRange = -1;
    } else {
        skill = 0;
        combatLevelWithSummoning = buf->g1();
        combatRange = buf->g1();
        if (combatRange == 255) {
            combatRange = -1;
        }
    }
    combined = soundRadius;
    soundRadius = buf->g1();
    if (soundRadius == 0) {
        AreaSoundManager::remove(jvm::Ref<Player>(this));
    } else {
        int oldCrawlSound = crawlSound;
        int oldWalkSound = walkSound;
        int oldRunSound = runSound;
        teamId = idleSound;
        idleSound = buf->g2();
        crawlSound = buf->g2();
        walkSound = buf->g2();
        runSound = buf->g2();
        if ((soundRadius != combined) || (idleSound != teamId) || (crawlSound != oldCrawlSound) || (oldWalkSound != walkSound) || (runSound != oldRunSound)) {
            updateAreaSound(jvm::Ref<Player>(this));
        }
    }
    if (appearance == nullptr) {
        appearance = jvm::jnew<PlayerAppearance>();
    }
    teamId = appearance->npcId;
    appearance->set(colors, npcId, gender == 1, identikit, basTypeId);
    if (teamId != npcId) {
        xFine = movementQueueX[0] * 128 + getSize() * 64;
        yFine = movementQueueY[0] * 128 + getSize() * 64;
    }
    if (particleSystem != nullptr) {
        particleSystem->update();
    }
}

void Player::render(int yaw, int sinYaw, int cosYaw, int sinPitch, int cosPitch, int cameraX, int cameraY, int cameraZ, int64_t key, int brightness, jvm::Ref<ParticleSystem> particles) {
    if (appearance == nullptr) {
        return;
    }
    jvm::Ref<SeqType> seq = seqId != -1 && seqDelay == 0 ? SeqTypeList::get(seqId) : jvm::Ref<SeqType>();
    jvm::Ref<SeqType> movementSeq = (movementSeqId == -1) || lowDetail || (movementSeqId == getBasType()->idleAnimationId && seq != nullptr) ? jvm::Ref<SeqType>() : SeqTypeList::get(movementSeqId);
    jvm::Ref<Model> bodyModel = appearance->getBodyModel(slotAnimations, seqNextFrame, movementSeq, seq, movementSeqDelayClock, movementSeqNextFrame, seqDelayClock, seqFrame, movementSeqFrame);
    int cacheSize = PlayerAppearance::getModelCacheSize();
    if (GlRenderer::enabled && GameShell::maxMemory < 96 && cacheSize > 50) {
        invalidateGlModels();
    }
    int paddingTarget = 0;
    if (client::modeWhat != 0 && cacheSize < 50) {
        paddingTarget = 50 - cacheSize;
        while (glPaddingCount < paddingTarget) {
            glPaddingBuffers[glPaddingCount] = jvm::JArray<int8_t>(102400);
            glPaddingCount++;
        }
        while (glPaddingCount > paddingTarget) {
            glPaddingCount--;
            glPaddingBuffers[glPaddingCount] = nullptr;
        }
    }
    if (bodyModel == nullptr) {
        return;
    }
    minY = bodyModel->getMinY();
    jvm::Ref<Model> shadowModel;
    if (Preferences::characterShadowsOn && ((appearance->npcId == -1) || NpcTypeList::get(appearance->npcId)->hasshadow)) {
        shadowModel = ShadowModelList::getOrCreateShadow(160, seqStretches, movementSeq == nullptr ? seq : movementSeq, xFine, 0, yFine, 0, 1, bodyModel, yaw, movementSeq == nullptr ? seqFrame : movementSeqFrame, tileHeight, 240);
        if (GlRenderer::enabled) {
            float projDist = GlRenderer::getProjectionDistance();
            float depthBias = GlRenderer::getDepthBias();
            GlRenderer::disableDepthMask();
            GlRenderer::setDepthBias(projDist, depthBias - 150.0f);
            shadowModel->render(0, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, INT64_C(-1), brightness, nullptr);
            GlRenderer::enableDepthMask();
            GlRenderer::setDepthBias(projDist, depthBias);
        } else {
            shadowModel->render(0, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, INT64_C(-1), brightness, nullptr);
        }
    }
    if (static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(this)) {
        for (paddingTarget = MiniMap::hintMapMarkers.length() - 1; paddingTarget >= 0; paddingTarget--) {
            jvm::Ref<MapMarker> marker = MiniMap::hintMapMarkers[paddingTarget];
            if (marker != nullptr && marker->playerModelId != -1) {
                int dx = 0;
                int dy = 0;
                if (marker->type == 1 && marker->actorTargetId >= 0 && NpcList::npcs.length() > marker->actorTargetId) {
                    jvm::Ref<Npc> npc = NpcList::npcs[marker->actorTargetId];
                    if (npc != nullptr) {
                        dx = npc->xFine / 32 - PlayerList::self->xFine / 32;
                        dy = npc->yFine / 32 - PlayerList::self->yFine / 32;
                        renderHintArrow(nullptr, dy, bodyModel, dx, cameraX, brightness, yaw, cameraZ, cosPitch, sinPitch, sinYaw, marker->playerModelId, cosYaw, cameraY);
                    }
                }
                if (marker->type == 2) {
                    int targetDx = (marker->targetX - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    dx = (marker->targetY - Camera::originY) * 4 + 2 - PlayerList::self->yFine / 32;
                    renderHintArrow(nullptr, dx, bodyModel, targetDx, cameraX, brightness, yaw, cameraZ, cosPitch, sinPitch, sinYaw, marker->playerModelId, cosYaw, cameraY);
                }
                if (marker->type == 10 && marker->actorTargetId >= 0 && PlayerList::players.length() > marker->actorTargetId) {
                    jvm::Ref<Player> target = PlayerList::players[marker->actorTargetId];
                    if (target != nullptr) {
                        dx = target->xFine / 32 - PlayerList::self->xFine / 32;
                        dy = target->yFine / 32 - PlayerList::self->yFine / 32;
                        renderHintArrow(nullptr, dy, bodyModel, dx, cameraX, brightness, yaw, cameraZ, cosPitch, sinPitch, sinYaw, marker->playerModelId, cosYaw, cameraY);
                    }
                }
            }
        }
    }
    applyBodyLean(bodyModel);
    alignToTerrain(bodyModel, yaw);
    shadowModel = nullptr;
    if (!lowDetail && spotAnimId != -1 && spotAnimFrame != -1) {
        jvm::Ref<SpotAnimType> spotAnimType = SpotAnimTypeList::get(spotAnimId);
        shadowModel = spotAnimType->constructModel(spotAnimNextFrame, spotAnimFrame, spotAnimDelayClock);
        if (shadowModel != nullptr) {
            shadowModel->translate(0, -spotAnimY, 0);
            if (spotAnimType->alignToTerrain) {
                if (PathingEntity::terrainPitchAngle != 0) {
                    shadowModel->rotateX(PathingEntity::terrainPitchAngle);
                }
                if (PathingEntity::terrainRollAngle != 0) {
                    shadowModel->rotateZ(PathingEntity::terrainRollAngle);
                }
                if (PathingEntity::terrainYOffset != 0) {
                    shadowModel->translate(0, PathingEntity::terrainYOffset, 0);
                }
            }
        }
    }
    jvm::Ref<Model> attachmentModel = nullptr;
    if (!lowDetail && attachment != nullptr) {
        if (client::loop >= attachmentResetAt) {
            attachment = nullptr;
        }
        if (attachmentSetAt <= client::loop && attachmentResetAt > client::loop) {
            if (jvm::instanceOf<Loc>(attachment)) {
                attachmentModel = jvm::jcast<Model>((jvm::jcast<Loc>(attachment))->getEntity());
            } else {
                attachmentModel = jvm::jcast<Model>(attachment);
            }
            attachmentModel->translate(attachmentXFine - xFine, attachmentY + -tileHeight, attachmentYFine - yFine);
            if (targetAngle == 512) {
                attachmentModel->rotateClockwise();
            } else if (targetAngle == 1024) {
                attachmentModel->rotate180();
            } else if (targetAngle == 1536) {
                attachmentModel->rotateCounterClockwise();
            }
        }
    }
    if (GlRenderer::enabled) {
        bodyModel->pickable = true;
        bodyModel->render(yaw, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, key, brightness, particleSystem);
        if (shadowModel != nullptr) {
            shadowModel->pickable = true;
            shadowModel->render(yaw, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, key, brightness, particleSystem);
        }
    } else {
        if (shadowModel != nullptr) {
            bodyModel = (jvm::jcast<SoftwareModel>(bodyModel))->mergeWith(shadowModel);
        }
        if (attachmentModel != nullptr) {
            bodyModel = (jvm::jcast<SoftwareModel>(bodyModel))->mergeWith(attachmentModel);
        }
        bodyModel->pickable = true;
        bodyModel->render(yaw, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, key, brightness, particleSystem);
    }
    if (attachmentModel == nullptr) {
        return;
    }
    if (targetAngle == 512) {
        attachmentModel->rotateCounterClockwise();
    } else if (targetAngle == 1024) {
        attachmentModel->rotate180();
    } else if (targetAngle == 1536) {
        attachmentModel->rotateClockwise();
    }
    attachmentModel->translate(xFine - attachmentXFine, -attachmentY + tileHeight, yFine - attachmentYFine);
}

void Player::renderHintArrow(jvm::Ref<ParticleSystem> particles, int dy, jvm::Ref<Model> bodyModel, int dx, int cameraX, int brightness, int yaw, int cameraZ, int cosPitch, int sinPitch, int sinYaw, int modelId, int cosYaw, int cameraY) {
    int distSq = dx * dx + dy * dy;
    if ((distSq < 16) || (distSq > 360000)) {
        return;
    }
    int angle = jvm::d2i((std::atan2((double)dx, (double)dy) * 325.949)) & 0x7FF;
    jvm::Ref<Model> arrowModel = HintArrowManager::getModel(angle, yFine, modelId, xFine, bodyModel, tileHeight);
    if (arrowModel == nullptr) {
        return;
    }
    if (!GlRenderer::enabled) {
        arrowModel->render(0, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, INT64_C(-1), brightness, particles);
        return;
    }
    float projDist = GlRenderer::getProjectionDistance();
    float depthBias = GlRenderer::getDepthBias();
    GlRenderer::disableDepthMask();
    GlRenderer::setDepthBias(projDist, depthBias - 150.0f);
    arrowModel->render(0, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, INT64_C(-1), brightness, particles);
    GlRenderer::enableDepthMask();
    GlRenderer::setDepthBias(projDist, depthBias);
}

bool Player::isVisible() {
    return appearance != nullptr;
}

jvm::Ref<JagString> Player::getName() {
    jvm::Ref<JagString> name = username;
    if (PlayerList::playerNames != nullptr) {
        name = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{PlayerList::playerNames[titleIndex], name});
    }
    if (PlayerList::playerNames2 != nullptr) {
        name = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{name, PlayerList::playerNames2[titleIndex]});
    }
    return name;
}

void Player::updateModel(int yaw, int sinYaw, int cosYaw, int sinPitch, int cosPitch) {
}

void Player::teleport(int tileX, bool teleporting, int tileY) {
    PathingEntity::teleport(getSize(), tileX, tileY, teleporting);
}

void Player::finalize() {
}

int Player::getMinY() {
    return minY;
}

// static initializers, in Java's textual order
void Player::clinit() {
    options = jvm::JArray<jvm::Ref<JagString> >(8);
    cursors = jvm::JArray<int>(8);
    secondaryOptions = jvm::JArray<bool>(8);
    password = JagString::EMPTY;
    usernameInput = JagString::EMPTY;
}

} // namespace rt4
