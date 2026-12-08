// rt4/Player.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Player ----------------------------------------------------------------

jvm::JArray<jvm::Ref<JagString> > Player::options;
jvm::JArray<jint> Player::cursors;
jvm::JArray<jboolean> Player::secondaryOptions;
jvm::Ref<JagString> Player::password;
jvm::Ref<JagString> Player::usernameInput;
jint Player::inTutorialIsland = 0;
jint Player::plane;
jint Player::runEnergy = 0;
jint Player::weight = 0;
jint Player::worldId = -1;
jint Player::rebootTimer = 0;
jlong Player::name37;
jvm::Ref<PrivilegedRequest> Player::lastLogAddress;
jint Player::glPaddingCount = 0;
jvm::JArray<jvm::JArray<jbyte> > Player::glPaddingBuffers;

Player::Player() {
}

Player::~Player() {
    Player::finalize();   // Java ran finalize() when the object became unreachable
}

// client!pa.a (IIILclient!e;)V
void Player::animate(jint delay, jint seqId, jvm::Ref<Player> player) {
    if (seqId == player->seqId && seqId != -1) {
        jvm::Ref<SeqType> seqType = SeqTypeList::get(seqId);
        jint exactmove = seqType->exactmove;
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
    } else if ((seqId == -1) || (player->seqId == -1) || ([&]() -> jboolean { jint seq1 = SeqTypeList::get(seqId)->priority; return seq1 >= SeqTypeList::get(player->seqId)->priority; }())) {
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

// client!ci.a ([I[ILclient!e;B[I)V
void Player::applySlotAnimations(jvm::JArray<jint> delays, jvm::JArray<jint> seqIds, jvm::Ref<Player> player, jvm::JArray<jint> masks) {
    for (jint i = 0; i < seqIds.length(); i++) {
        jint seqId = seqIds[i];
        jint mask = masks[i];
        jint delay = delays[i];
        jint slot = 0;
        while (mask != 0 && slot < player->slotAnimations.length()) {
            if ((mask & 0x1) != 0) {
                if (seqId == -1) {
                    player->slotAnimations[slot] = nullptr;
                } else {
                    jvm::Ref<SeqType> seqType = SeqTypeList::get(seqId);
                    jint exactmove = seqType->exactmove;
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

// client!la.a (ILclient!e;)I
jint Player::getSound(jvm::Ref<Player> player) {
    jint sound = player->walkSound;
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

// client!um.a (Z)V
void Player::setTutorialIsland() {
    Player::inTutorialIsland = 0;
    jint tileX = Camera::originX + (PlayerList::self->xFine >> 7);
    jint tileY = (PlayerList::self->yFine >> 7) + Camera::originY;
    if (tileX >= 3053 && tileX <= 3156 && tileY >= 3056 && tileY <= 3136) {
        Player::inTutorialIsland = 1;
    }
    if (tileX >= 3072 && tileX <= 3118 && tileY >= 9492 && tileY <= 9535) {
        Player::inTutorialIsland = 1;
    }
    if (Player::inTutorialIsland == 1 && tileX >= 3139 && tileX <= 3199 && tileY >= 3008 && tileY <= 3062) {
        Player::inTutorialIsland = 0;
    }
}

// client!rg.a (Lclient!e;I)V
void Player::updateAreaSound(jvm::Ref<Player> player) {
    jvm::Ref<AreaSound> areaSound = jvm::jcast<AreaSound>(AreaSoundManager::playerSounds->get(player->username->encode37()));
    if (areaSound == nullptr) {
        AreaSoundManager::add(player->movementQueueY[0], nullptr, 0, nullptr, player->movementQueueX[0], Player::plane, player);
    } else {
        areaSound->update();
    }
}

// client!bf.c (I)V
void Player::invalidateGlModels() {
    if (!GlRenderer::enabled || LoginManager::glModelsInvalidated) {
        return;
    }
    jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > allTiles = SceneGraph::tiles;
    for (jint p = 0; p < allTiles.length(); p++) {
        jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > planeTiles = allTiles[p];
        for (jint x = 0; x < planeTiles.length(); x++) {
            for (jint y = 0; y < planeTiles[x].length(); y++) {
                jvm::Ref<Tile> tile = planeTiles[x][y];
                if (tile != nullptr) {
                    jvm::Ref<GlModel> glModel;
                    if (tile->groundDecor != nullptr && jvm::instanceOf<GlModel>(tile->groundDecor->entity)) {
                        glModel = jvm::jcast<GlModel>(tile->groundDecor->entity);
                        if ((tile->groundDecor->key & JLONG_MIN) == INT64_C(0)) {
                            glModel->uploadBuffers(false, true, true, false, true, true);
                        } else {
                            glModel->uploadBuffers(true, true, true, true, true, true);
                        }
                    }
                    if (tile->wallDecor != nullptr) {
                        if (jvm::instanceOf<GlModel>(tile->wallDecor->primary)) {
                            glModel = jvm::jcast<GlModel>(tile->wallDecor->primary);
                            if ((tile->wallDecor->key & JLONG_MIN) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                        if (jvm::instanceOf<GlModel>(tile->wallDecor->secondary)) {
                            glModel = jvm::jcast<GlModel>(tile->wallDecor->secondary);
                            if ((JLONG_MIN & tile->wallDecor->key) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                    }
                    if (tile->wall != nullptr) {
                        if (jvm::instanceOf<GlModel>(tile->wall->primary)) {
                            glModel = jvm::jcast<GlModel>(tile->wall->primary);
                            if ((tile->wall->key & JLONG_MIN) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                        if (jvm::instanceOf<GlModel>(tile->wall->secondary)) {
                            glModel = jvm::jcast<GlModel>(tile->wall->secondary);
                            if ((JLONG_MIN & tile->wall->key) == INT64_C(0)) {
                                glModel->uploadBuffers(false, true, true, false, true, true);
                            } else {
                                glModel->uploadBuffers(true, true, true, true, true, true);
                            }
                        }
                    }
                    for (jint i = 0; i < tile->sceneryLen; i++) {
                        if (jvm::instanceOf<GlModel>(tile->scenery[i]->entity)) {
                            jvm::Ref<GlModel> sceneryModel = jvm::jcast<GlModel>(tile->scenery[i]->entity);
                            if ((JLONG_MIN & tile->scenery[i]->key) == INT64_C(0)) {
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

// client!ja.a (IIIIB)V
void Player::renderCross(jint unused0, jint unused1, jint unused2, jint unused3) {
    if (Cross::type == 1) {
        Sprites::crosses[Cross::milliseconds / 100]->render(Cross::x - 8, Cross::y + -8);
    }
    if (Cross::type == 2) {
        Sprites::crosses[Cross::milliseconds / 100 + 4]->render(Cross::x - 8, Cross::y + -8);
    }
    Player::setTutorialIsland();
}

// client!e.c (B)I
jint Player::getSize() {
    return (this->appearance == nullptr) || (this->appearance->npcId == -1) ? PathingEntity::getSize() : NpcTypeList::get(this->appearance->npcId)->size;
}

// client!e.b (I)I
jint Player::getBasId() {
    return this->basTypeId;
}

// client!e.a (ILclient!wa;)V
void Player::decodeAppearance(jvm::Ref<Buffer> buf) {
    buf->offset = 0;
    jint flags = buf->g1();
    jint npcId = -1;
    jint gender = flags & 0x1;
    jboolean showSkillLevel = (flags & 0x4) != 0;
    jint prevSize = PathingEntity::getSize();
    jvm::JArray<jint> identikit = jvm::JArray<jint>(12);
    this->setSize(((flags >> 3) & 0x7) + 1);
    this->titleIndex = (flags >> 6) & 0x3;
    this->xFine += (this->getSize() - prevSize) * 64;
    this->yFine += (this->getSize() - prevSize) * 64;
    this->skullHeadIcon = (jint)buf->g1b();
    this->prayerHeadIcon = (jint)buf->g1b();
    this->team = 0;
    jint hi = 0;
    jint lo = 0;
    jint combined = 0;
    jint teamId = 0;
    for (jint i = 0; i < 12; i++) {
        hi = buf->g1();
        if (hi == 0) {
            identikit[i] = 0;
        } else {
            lo = buf->g1();
            combined = (hi << 8) + lo;
            if (i == 0 && combined == 65535) {
                npcId = buf->g2();
                this->team = buf->g1();
                break;
            }
            if (combined >= 32768) {
                combined = Equipment::objIds[combined - 32768];
                identikit[i] = combined | 0x40000000;
                teamId = ObjTypeList::get(combined)->team;
                if (teamId != 0) {
                    this->team = teamId;
                }
            } else {
                identikit[i] = (combined - 256) | JINT_MIN;
            }
        }
    }
    jvm::JArray<jint> colors = jvm::JArray<jint>(5);
    for (hi = 0; hi < 5; hi++) {
        lo = buf->g1();
        if ((lo < 0) || (lo >= PlayerAppearance::destinationBodyColors[hi].length())) {
            lo = 0;
        }
        colors[hi] = lo;
    }
    this->basTypeId = buf->g2();
    jlong name37 = buf->g8();
    this->username = Base37::decode37(name37)->toTitleCase();
    this->combatLevel = buf->g1();
    if (showSkillLevel) {
        this->skill = buf->g2();
        this->combatLevelWithSummoning = this->combatLevel;
        this->combatRange = -1;
    } else {
        this->skill = 0;
        this->combatLevelWithSummoning = buf->g1();
        this->combatRange = buf->g1();
        if (this->combatRange == 255) {
            this->combatRange = -1;
        }
    }
    combined = this->soundRadius;
    this->soundRadius = buf->g1();
    if (this->soundRadius == 0) {
        AreaSoundManager::remove(jvm::Ref<Player>(this));
    } else {
        jint oldCrawlSound = this->crawlSound;
        jint oldWalkSound = this->walkSound;
        jint oldRunSound = this->runSound;
        teamId = this->idleSound;
        this->idleSound = buf->g2();
        this->crawlSound = buf->g2();
        this->walkSound = buf->g2();
        this->runSound = buf->g2();
        if ((this->soundRadius != combined) || (this->idleSound != teamId) || (this->crawlSound != oldCrawlSound) || (oldWalkSound != this->walkSound) || (this->runSound != oldRunSound)) {
            Player::updateAreaSound(jvm::Ref<Player>(this));
        }
    }
    if (this->appearance == nullptr) {
        this->appearance = jvm::jnew<PlayerAppearance>();
    }
    teamId = this->appearance->npcId;
    this->appearance->set(colors, npcId, gender == 1, identikit, this->basTypeId);
    if (teamId != npcId) {
        this->xFine = this->movementQueueX[0] * 128 + this->getSize() * 64;
        this->yFine = this->movementQueueY[0] * 128 + this->getSize() * 64;
    }
    if (this->particleSystem != nullptr) {
        this->particleSystem->update();
    }
}

// client!e.a (IIIIIIIIJILclient!ga;)V
void Player::render(jint yaw, jint sinYaw, jint cosYaw, jint sinPitch, jint cosPitch, jint cameraX, jint cameraY, jint cameraZ, jlong key, jint brightness, jvm::Ref<ParticleSystem> particles) {
    if (this->appearance == nullptr) {
        return;
    }
    jvm::Ref<SeqType> seq = this->seqId != -1 && this->seqDelay == 0 ? SeqTypeList::get(this->seqId) : jvm::Ref<SeqType>();
    jvm::Ref<SeqType> movementSeq = (this->movementSeqId == -1) || this->lowDetail || (this->movementSeqId == this->getBasType()->idleAnimationId && seq != nullptr) ? jvm::Ref<SeqType>() : SeqTypeList::get(this->movementSeqId);
    jvm::Ref<Model> bodyModel = this->appearance->getBodyModel(this->slotAnimations, this->seqNextFrame, movementSeq, seq, this->movementSeqDelayClock, this->movementSeqNextFrame, this->seqDelayClock, this->seqFrame, this->movementSeqFrame);
    jint cacheSize = PlayerAppearance::getModelCacheSize();
    if (GlRenderer::enabled && GameShell::maxMemory < 96 && cacheSize > 50) {
        Player::invalidateGlModels();
    }
    jint paddingTarget = 0;
    if (client::modeWhat != 0 && cacheSize < 50) {
        paddingTarget = 50 - cacheSize;
        while (Player::glPaddingCount < paddingTarget) {
            Player::glPaddingBuffers[Player::glPaddingCount] = jvm::JArray<jbyte>(102400);
            Player::glPaddingCount++;
        }
        while (Player::glPaddingCount > paddingTarget) {
            Player::glPaddingCount--;
            Player::glPaddingBuffers[Player::glPaddingCount] = nullptr;
        }
    }
    if (bodyModel == nullptr) {
        return;
    }
    this->minY = bodyModel->getMinY();
    jvm::Ref<Model> shadowModel;
    if (Preferences::characterShadowsOn && ((this->appearance->npcId == -1) || NpcTypeList::get(this->appearance->npcId)->hasshadow)) {
        shadowModel = ShadowModelList::getOrCreateShadow(160, this->seqStretches, movementSeq == nullptr ? seq : movementSeq, this->xFine, 0, this->yFine, 0, 1, bodyModel, yaw, movementSeq == nullptr ? this->seqFrame : this->movementSeqFrame, this->tileHeight, 240);
        if (GlRenderer::enabled) {
            jfloat projDist = GlRenderer::getProjectionDistance();
            jfloat depthBias = GlRenderer::getDepthBias();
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
                jint dx = 0;
                jint dy = 0;
                if (marker->type == 1 && marker->actorTargetId >= 0 && NpcList::npcs.length() > marker->actorTargetId) {
                    jvm::Ref<Npc> npc = NpcList::npcs[marker->actorTargetId];
                    if (npc != nullptr) {
                        dx = npc->xFine / 32 - PlayerList::self->xFine / 32;
                        dy = npc->yFine / 32 - PlayerList::self->yFine / 32;
                        this->renderHintArrow(nullptr, dy, bodyModel, dx, cameraX, brightness, yaw, cameraZ, cosPitch, sinPitch, sinYaw, marker->playerModelId, cosYaw, cameraY);
                    }
                }
                if (marker->type == 2) {
                    jint targetDx = (marker->targetX - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    dx = (marker->targetY - Camera::originY) * 4 + 2 - PlayerList::self->yFine / 32;
                    this->renderHintArrow(nullptr, dx, bodyModel, targetDx, cameraX, brightness, yaw, cameraZ, cosPitch, sinPitch, sinYaw, marker->playerModelId, cosYaw, cameraY);
                }
                if (marker->type == 10 && marker->actorTargetId >= 0 && PlayerList::players.length() > marker->actorTargetId) {
                    jvm::Ref<Player> target = PlayerList::players[marker->actorTargetId];
                    if (target != nullptr) {
                        dx = target->xFine / 32 - PlayerList::self->xFine / 32;
                        dy = target->yFine / 32 - PlayerList::self->yFine / 32;
                        this->renderHintArrow(nullptr, dy, bodyModel, dx, cameraX, brightness, yaw, cameraZ, cosPitch, sinPitch, sinYaw, marker->playerModelId, cosYaw, cameraY);
                    }
                }
            }
        }
    }
    this->applyBodyLean(bodyModel);
    this->alignToTerrain(bodyModel, yaw);
    shadowModel = nullptr;
    if (!this->lowDetail && this->spotAnimId != -1 && this->spotAnimFrame != -1) {
        jvm::Ref<SpotAnimType> spotAnimType = SpotAnimTypeList::get(this->spotAnimId);
        shadowModel = spotAnimType->constructModel(this->spotAnimNextFrame, this->spotAnimFrame, this->spotAnimDelayClock);
        if (shadowModel != nullptr) {
            shadowModel->translate(0, -this->spotAnimY, 0);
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
    if (!this->lowDetail && this->attachment != nullptr) {
        if (client::loop >= this->attachmentResetAt) {
            this->attachment = nullptr;
        }
        if (this->attachmentSetAt <= client::loop && this->attachmentResetAt > client::loop) {
            if (jvm::instanceOf<Loc>(this->attachment)) {
                attachmentModel = jvm::jcast<Model>((jvm::jcast<Loc>(this->attachment))->getEntity());
            } else {
                attachmentModel = jvm::jcast<Model>(this->attachment);
            }
            attachmentModel->translate(this->attachmentXFine - this->xFine, this->attachmentY + -this->tileHeight, this->attachmentYFine - this->yFine);
            if (this->targetAngle == 512) {
                attachmentModel->rotateClockwise();
            } else if (this->targetAngle == 1024) {
                attachmentModel->rotate180();
            } else if (this->targetAngle == 1536) {
                attachmentModel->rotateCounterClockwise();
            }
        }
    }
    if (GlRenderer::enabled) {
        bodyModel->pickable = true;
        bodyModel->render(yaw, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, key, brightness, this->particleSystem);
        if (shadowModel != nullptr) {
            shadowModel->pickable = true;
            shadowModel->render(yaw, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, key, brightness, this->particleSystem);
        }
    } else {
        if (shadowModel != nullptr) {
            bodyModel = (jvm::jcast<SoftwareModel>(bodyModel))->mergeWith(shadowModel);
        }
        if (attachmentModel != nullptr) {
            bodyModel = (jvm::jcast<SoftwareModel>(bodyModel))->mergeWith(attachmentModel);
        }
        bodyModel->pickable = true;
        bodyModel->render(yaw, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, key, brightness, this->particleSystem);
    }
    if (attachmentModel == nullptr) {
        return;
    }
    if (this->targetAngle == 512) {
        attachmentModel->rotateCounterClockwise();
    } else if (this->targetAngle == 1024) {
        attachmentModel->rotate180();
    } else if (this->targetAngle == 1536) {
        attachmentModel->rotateClockwise();
    }
    attachmentModel->translate(this->xFine - this->attachmentXFine, -this->attachmentY + this->tileHeight, this->yFine - this->attachmentYFine);
}

// client!e.a (Lclient!ga;ILclient!ak;IIIIIIIIIIII)V
void Player::renderHintArrow(jvm::Ref<ParticleSystem> particles, jint dy, jvm::Ref<Model> bodyModel, jint dx, jint cameraX, jint brightness, jint yaw, jint cameraZ, jint cosPitch, jint sinPitch, jint sinYaw, jint modelId, jint cosYaw, jint cameraY) {
    jint distSq = dx * dx + dy * dy;
    if ((distSq < 16) || (distSq > 360000)) {
        return;
    }
    jint angle = jvm::d2i((std::atan2((jdouble)dx, (jdouble)dy) * 325.949)) & 0x7FF;
    jvm::Ref<Model> arrowModel = HintArrowManager::getModel(angle, this->yFine, modelId, this->xFine, bodyModel, this->tileHeight);
    if (arrowModel == nullptr) {
        return;
    }
    if (!GlRenderer::enabled) {
        arrowModel->render(0, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, INT64_C(-1), brightness, particles);
        return;
    }
    jfloat projDist = GlRenderer::getProjectionDistance();
    jfloat depthBias = GlRenderer::getDepthBias();
    GlRenderer::disableDepthMask();
    GlRenderer::setDepthBias(projDist, depthBias - 150.0f);
    arrowModel->render(0, sinYaw, cosYaw, sinPitch, cosPitch, cameraX, cameraY, cameraZ, INT64_C(-1), brightness, particles);
    GlRenderer::enableDepthMask();
    GlRenderer::setDepthBias(projDist, depthBias);
}

// client!e.a (B)Z
jboolean Player::isVisible() {
    return this->appearance != nullptr;
}

// client!e.e (I)Lclient!na;
jvm::Ref<JagString> Player::getName() {
    jvm::Ref<JagString> name = this->username;
    if (PlayerList::playerNames != nullptr) {
        name = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{PlayerList::playerNames[this->titleIndex], name});
    }
    if (PlayerList::playerNames2 != nullptr) {
        name = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{name, PlayerList::playerNames2[this->titleIndex]});
    }
    return name;
}

// client!e.a (IIIII)V
void Player::updateModel(jint yaw, jint sinYaw, jint cosYaw, jint sinPitch, jint cosPitch) {
}

// client!e.a (BIZI)V
void Player::teleport(jint tileX, jboolean teleporting, jint tileY) {
    PathingEntity::teleport(this->getSize(), tileX, tileY, teleporting);
}

// client!e.finalize ()V
void Player::finalize() {
}

// client!e.b ()I
jint Player::getMinY() {
    return this->minY;
}

// static initializers, in Java's textual order
void Player::clinit() {
    options = jvm::JArray<jvm::Ref<JagString> >(8);
    cursors = jvm::JArray<jint>(8);
    secondaryOptions = jvm::JArray<jboolean>(8);
    password = JagString::EMPTY;
    usernameInput = JagString::EMPTY;
}


} // namespace rt4
