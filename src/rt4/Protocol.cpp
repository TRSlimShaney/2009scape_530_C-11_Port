#include "rt4/Protocol.h"

#include "rt4/AreaSoundManager.h"
#include "rt4/AttachLocRequest.h"
#include "rt4/BasType.h"
#include "rt4/Base37.h"
#include "rt4/Buffer.h"
#include "rt4/BufferedFile.h"
#include "rt4/BufferedSocket.h"
#include "rt4/Camera.h"
#include "rt4/ChangeLocRequest.h"
#include "rt4/Chat.h"
#include "rt4/Cheat.h"
#include "rt4/ClanChat.h"
#include "rt4/ClanMember.h"
#include "rt4/ClientProt.h"
#include "rt4/Component.h"
#include "rt4/ComponentPointer.h"
#include "rt4/Cross.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/DateUtil.h"
#include "rt4/DelayedStateChange.h"
#include "rt4/DisplayMode.h"
#include "rt4/Entity.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/FriendsList.h"
#include "rt4/GameShell.h"
#include "rt4/GlRenderer.h"
#include "rt4/HashTable.h"
#include "rt4/HookRequest.h"
#include "rt4/PadControls.h"
#include "rt4/PadKeys.h"
#include "rt4/HuffmanCodec.h"
#include "rt4/IgnoreList.h"
#include "rt4/InterfaceList.h"
#include "rt4/Inv.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Keyboard.h"
#include "rt4/LinkedList.h"
#include "rt4/Loc.h"
#include "rt4/LocType.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/MapMarker.h"
#include "rt4/MathUtils.h"
#include "rt4/MiniMap.h"
#include "rt4/MiniMenu.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Mouse.h"
#include "rt4/MouseRecorder.h"
#include "rt4/MouseWheel.h"
#include "rt4/MusicPlayer.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjStack.h"
#include "rt4/ObjStackEntity.h"
#include "rt4/ObjStackNode.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/OverheadChat.h"
#include "rt4/Packet.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/PlayerList.h"
#include "rt4/PlayerSkillXpTable.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/ProjAnim.h"
#include "rt4/ProjAnimNode.h"
#include "rt4/QuickChatPhrase.h"
#include "rt4/QuickChatPhraseType.h"
#include "rt4/QuickChatPhraseTypeList.h"
#include "rt4/ReflectionCheck.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/ServerProt.h"
#include "rt4/SignLink.h"
#include "rt4/SlotAnimation.h"
#include "rt4/SoundPlayer.h"
#include "rt4/SpotAnim.h"
#include "rt4/SpotAnimNode.h"
#include "rt4/SpotAnimType.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/Sprite.h"
#include "rt4/Sprites.h"
#include "rt4/StockMarketManager.h"
#include "rt4/StockMarketOffer.h"
#include "rt4/SynthSound.h"
#include "rt4/TracingException.h"
#include "rt4/VarcDomain.h"
#include "rt4/VarpDomain.h"
#include "rt4/WordPack.h"
#include "rt4/WorldMap.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<Packet> Protocol::inboundBuffer;
jvm::Ref<Buffer> Protocol::chatBuffer;
jvm::Ref<Packet> Protocol::outboundBuffer;
jvm::JArray<int> Protocol::removedIds;
jvm::JArray<int> Protocol::extendedIds;
jvm::JArray<int> Protocol::PACKET_LENGTHS;
jvm::Ref<JagString> Protocol::ASSIST;
jvm::Ref<JagString> Protocol::TRADEREQ;
jvm::Ref<JagString> Protocol::CLAN;
jvm::Ref<JagString> Protocol::DUELFRIEND;
jvm::Ref<JagString> Protocol::TRADE;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > Protocol::buildAreaChunks;
jvm::Ref<JagString> Protocol::IMG0;
jvm::Ref<JagString> Protocol::CHALREQ;
jvm::Ref<JagString> Protocol::DUELSTAKE;
jvm::Ref<JagString> Protocol::COOKIE_PREFIX_KEY;
jvm::Ref<JagString> Protocol::COOKIE_HOST_KEY;
jvm::Ref<JagString> Protocol::COOKIE_SETTINGS_PREFIX;
jvm::Ref<JagString> Protocol::COOKIE_PATH_DOMAIN;
jvm::Ref<JagString> Protocol::COOKIE_EXPIRE_IMMEDIATELY;
jvm::Ref<JagString> Protocol::COOKIE_EXPIRES_PREFIX;
jvm::Ref<JagString> Protocol::COOKIE_SET_JS;
jvm::Ref<JagString> Protocol::COOKIE_SUFFIX;
jvm::Ref<JagString> Protocol::COOKIE_MAX_AGE_PREFIX;
jvm::JArray<int> Protocol::cameraShakePhase;
jvm::Ref<JagString> Protocol::ASSISTREQ;
jvm::Ref<JagString> Protocol::CLAN_REQUEST_SUFFIX;
jvm::Ref<JagString> Protocol::ALLY_REQUEST_SUFFIX;
jvm::Ref<JagString> Protocol::IMG1;
jvm::Ref<BufferedSocket> Protocol::socket;
jvm::Ref<PrivilegedRequest> Protocol::socketRequest;
int Protocol::verifyId = 0;
int Protocol::opcode = 0;
int Protocol::length = 0;
int Protocol::extendedCount = 0;
int Protocol::removedCount = 0;
int Protocol::mouseIdleSamples = 0;
bool Protocol::verifyIdChanged = false;
int Protocol::opcode4 = 0;
int Protocol::opcode3 = 0;
int Protocol::opcode2 = 0;
int Protocol::cameraYOffsetDelta = 2;
jvm::Ref<Component> Protocol::tooltipComponent;
int Protocol::cameraJitterTimer = 0;
int Protocol::tooltipTimer = 0;
bool Protocol::cameraPositionChanged = true;
int Protocol::logoutOnDisconnectTimer = 0;
jvm::Ref<BufferedSocket> Protocol::previousSocket;
int Protocol::sceneDelta = 0;
int Protocol::cameraSendCooldown = 0;
int Protocol::viewportWalkState = 0;
bool Protocol::prevFocus = true;
int Protocol::yawDriftDelta = 1;
jvm::Ref<PrivilegedRequest> Protocol::openUrlRequest;
bool Protocol::newTab;
int Protocol::ticksSinceWrite = 0;

Protocol::Protocol() {
}

Protocol::~Protocol() {
}

void Protocol::readZonePacket() {
    if (opcode == ServerProt::LOC_DEL) {
        int packed = inboundBuffer->g1neg();
        int rotation = packed & 0x3;
        int shape = packed >> 2;
        int layer = Loc::LAYERS[shape];
        int coords = inboundBuffer->g1();
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            ChangeLocRequest::push(Player::plane, tileY, rotation, tileX, -1, -1, layer, shape, 0);
        }
    } else if (opcode == ServerProt::OBJ_REVEAL) {
        int objId = inboundBuffer->ig2();
        int coords = inboundBuffer->g1();
        int tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int amount = inboundBuffer->g2add();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            jvm::Ref<ObjStack> obj = jvm::jnew<ObjStack>();
            obj->amount = amount;
            obj->type = objId;
            if (SceneGraph::objStacks[Player::plane][tileX][tileY] == nullptr) {
                SceneGraph::objStacks[Player::plane][tileX][tileY] = jvm::jnew<LinkedList>();
            }
            SceneGraph::objStacks[Player::plane][tileX][tileY]->addTail(jvm::jnew<ObjStackNode>(obj));
            spawnGroundObject(tileY, tileX);
        }
    } else if (opcode == ServerProt::MAP_PROJANIM_3) {
        int coords = inboundBuffer->g1();
        int srcX = SceneGraph::currentChunkX * 2 + ((coords >> 4) & 0xF);
        int srcY = (coords & 0xF) + SceneGraph::currentChunkY * 2;
        int dstX = srcX + inboundBuffer->g1b();
        int dstY = inboundBuffer->g1b() + srcY;
        int targetId = inboundBuffer->g2b();
        int spotAnimId = inboundBuffer->g2();
        int srcHeight = inboundBuffer->g1() * 4;
        int dstHeight = inboundBuffer->g1() * 4;
        int startDelay = inboundBuffer->g2();
        int endDelay = inboundBuffer->g2();
        int startAngle = inboundBuffer->g1();
        if (startAngle == 255) {
            startAngle = -1;
        }
        int arc = inboundBuffer->g1();
        if (srcX >= 0 && srcY >= 0 && srcX < 208 && srcY < 208 && dstX >= 0 && dstY >= 0 && dstX < 208 && dstY < 208 && spotAnimId != 65535) {
            dstY *= 64;
            dstX = dstX * 64;
            srcY = srcY * 64;
            srcX = srcX * 64;
            jvm::Ref<ProjAnim> proj = jvm::jnew<ProjAnim>(spotAnimId, Player::plane, srcX, srcY, SceneGraph::getTileHeight(Player::plane, srcX, srcY) - srcHeight, client::loop + startDelay, endDelay + client::loop, startAngle, arc, targetId, dstHeight);
            proj->setTarget(dstY, client::loop + startDelay, -dstHeight + SceneGraph::getTileHeight(Player::plane, dstX, dstY), dstX);
            SceneGraph::projectiles->addTail(jvm::jnew<ProjAnimNode>(proj));
        }
    } else if (opcode == ServerProt::SPOTANIM_SPECIFIC) {
        int coords = inboundBuffer->g1();
        int tileX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        int tileY = SceneGraph::currentChunkY + (coords & 0x7);
        int spotAnimId = inboundBuffer->g2();
        int height = inboundBuffer->g1();
        int delay = inboundBuffer->g2();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            tileX = tileX * 128 + 64;
            tileY = tileY * 128 + 64;
            jvm::Ref<SpotAnim> spotAnim = jvm::jnew<SpotAnim>(spotAnimId, Player::plane, tileX, tileY, SceneGraph::getTileHeight(Player::plane, tileX, tileY) - height, delay, client::loop);
            SceneGraph::spotanims->addTail(jvm::jnew<SpotAnimNode>(spotAnim));
        }
    } else if (opcode == ServerProt::LOC_ADD) {
        int packed = inboundBuffer->g1add();
        int shape = packed >> 2;
        int rotation = packed & 0x3;
        int layer = Loc::LAYERS[shape];
        int coords = inboundBuffer->g1();
        int tileX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        int tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        int locId = inboundBuffer->g2add();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            ChangeLocRequest::push(Player::plane, tileY, rotation, tileX, -1, locId, layer, shape, 0);
        }
    } else if (opcode == ServerProt::LOC_ANIM) {
        int coords = inboundBuffer->g1sub();
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int tileY = SceneGraph::currentChunkY + (coords & 0x7);
        int packed = inboundBuffer->g1sub();
        int shape = packed >> 2;
        int rotation = packed & 0x3;
        int layer = Loc::LAYERS[shape];
        int seqId = inboundBuffer->ig2();
        if (seqId == 65535) {
            seqId = -1;
        }
        SceneGraph::addLoc(Player::plane, rotation, shape, tileY, layer, tileX, seqId);
    } else if (opcode == ServerProt::LOC_ADD_CHANGE) {
        int packed = inboundBuffer->g1();
        int shape = packed >> 2;
        int rotation = packed & 0x3;
        int coords = inboundBuffer->g1();
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        int8_t xFine = inboundBuffer->g1badd();
        int8_t yFine = inboundBuffer->g1badd();
        int8_t zFine = inboundBuffer->g1bsub();
        int locId = inboundBuffer->g2add();
        int seqId = inboundBuffer->ig2();
        int8_t tileAlign = inboundBuffer->g1b();
        int duration = inboundBuffer->g2();
        int ambience = inboundBuffer->ig2badd();
        if (!GlRenderer::enabled) {
            AttachLocRequest::push((int)tileAlign, duration, ambience, seqId, tileY, (int)zFine, rotation, (int)xFine, tileX, shape, (int)yFine, locId);
        }
    } else if (opcode == ServerProt::OBJ_COUNT) {
        int coords = inboundBuffer->g1();
        int tileY = SceneGraph::currentChunkY + (coords & 0x7);
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int objId = inboundBuffer->g2();
        int oldAmount = inboundBuffer->g2();
        int newAmount = inboundBuffer->g2();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            jvm::Ref<LinkedList> stack = SceneGraph::objStacks[Player::plane][tileX][tileY];
            if (stack != nullptr) {
                for (jvm::Ref<ObjStackNode> node = jvm::jcast<ObjStackNode>(stack->head()); node != nullptr; node = jvm::jcast<ObjStackNode>(stack->next())) {
                    jvm::Ref<ObjStack> obj = node->value;
                    if ((objId & 0x7FFF) == obj->type && oldAmount == obj->amount) {
                        obj->amount = newAmount;
                        break;
                    }
                }
                spawnGroundObject(tileY, tileX);
            }
        }
    } else if (opcode == ServerProt::OBJ_ADD) {
        int ownerId = inboundBuffer->ig2add();
        int coords = inboundBuffer->g1neg();
        int tileY = SceneGraph::currentChunkY + (coords & 0x7);
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int amount = inboundBuffer->ig2();
        int objId = inboundBuffer->ig2();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104 && PlayerList::selfId != ownerId) {
            jvm::Ref<ObjStack> obj = jvm::jnew<ObjStack>();
            obj->amount = amount;
            obj->type = objId;
            if (SceneGraph::objStacks[Player::plane][tileX][tileY] == nullptr) {
                SceneGraph::objStacks[Player::plane][tileX][tileY] = jvm::jnew<LinkedList>();
            }
            SceneGraph::objStacks[Player::plane][tileX][tileY]->addTail(jvm::jnew<ObjStackNode>(obj));
            spawnGroundObject(tileY, tileX);
        }
    } else if (opcode == ServerProt::MAP_PROJANIM_2) {
        int coords = inboundBuffer->g1();
        int srcX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        int srcY = (coords & 0x7) + SceneGraph::currentChunkY;
        int dstX = srcX + inboundBuffer->g1b();
        int dstY = inboundBuffer->g1b() + srcY;
        int targetId = inboundBuffer->g2b();
        int spotAnimId = inboundBuffer->g2();
        int srcHeight = inboundBuffer->g1() * 4;
        int dstHeight = inboundBuffer->g1() * 4;
        int startDelay = inboundBuffer->g2();
        int endDelay = inboundBuffer->g2();
        int startAngle = inboundBuffer->g1();
        int arc = inboundBuffer->g1();
        if (startAngle == 255) {
            startAngle = -1;
        }
        if (srcX >= 0 && srcY >= 0 && srcX < 104 && srcY < 104 && dstX >= 0 && dstY >= 0 && dstX < 104 && dstY < 104 && spotAnimId != 65535) {
            dstY = dstY * 128 + 64;
            srcY = srcY * 128 + 64;
            srcX = srcX * 128 + 64;
            dstX = dstX * 128 + 64;
            jvm::Ref<ProjAnim> proj = jvm::jnew<ProjAnim>(spotAnimId, Player::plane, srcX, srcY, SceneGraph::getTileHeight(Player::plane, srcX, srcY) - srcHeight, startDelay + client::loop, endDelay + client::loop, startAngle, arc, targetId, dstHeight);
            proj->setTarget(dstY, client::loop + startDelay, SceneGraph::getTileHeight(Player::plane, dstX, dstY) - dstHeight, dstX);
            SceneGraph::projectiles->addTail(jvm::jnew<ProjAnimNode>(proj));
        }
    } else if (opcode == ServerProt::MAP_PROJANIM) {
        int coords = inboundBuffer->g1();
        int srcY = SceneGraph::currentChunkY * 2 + (coords & 0xF);
        int srcX = SceneGraph::currentChunkX * 2 + ((coords >> 4) & 0xF);
        int dstX = inboundBuffer->g1b() + srcX;
        int dstY = inboundBuffer->g1b() + srcY;
        int targetId = inboundBuffer->g2b();
        int srcTargetId = inboundBuffer->g2b();
        int spotAnimId = inboundBuffer->g2();
        int srcHeight = (int)inboundBuffer->g1b();
        int dstHeight = inboundBuffer->g1() * 4;
        int startDelay = inboundBuffer->g2();
        int endDelay = inboundBuffer->g2();
        int startAngle = inboundBuffer->g1();
        int arc = inboundBuffer->g1();
        if (startAngle == 255) {
            startAngle = -1;
        }
        if (srcX >= 0 && srcY >= 0 && srcX < 208 && srcY < 208 && dstX >= 0 && dstY >= 0 && dstX < 208 && dstY < 208 && spotAnimId != 65535) {
            dstX = dstX * 64;
            srcX *= 64;
            dstY *= 64;
            srcY *= 64;
            if (targetId != 0) {
                int slotIdx = 0;
                jvm::Ref<PathingEntity> entity;
                int entityData = 0;
                int entityIdx = 0;
                if (targetId >= 0) {
                    entityData = targetId - 1;
                    entityIdx = entityData & 0x7FF;
                    slotIdx = (entityData >> 11) & 0xF;
                    entity = NpcList::npcs[entityIdx];
                } else {
                    entityData = -targetId - 1;
                    slotIdx = (entityData >> 11) & 0xF;
                    entityIdx = entityData & 0x7FF;
                    if (PlayerList::selfId == entityIdx) {
                        entity = PlayerList::self;
                    } else {
                        entity = PlayerList::players[entityIdx];
                    }
                }
                if (entity != nullptr) {
                    jvm::Ref<BasType> basType = entity->getBasType();
                    if (basType->modelRotateTranslate != nullptr && basType->modelRotateTranslate[slotIdx] != nullptr) {
                        entityIdx = basType->modelRotateTranslate[slotIdx][0];
                        srcHeight -= basType->modelRotateTranslate[slotIdx][1];
                        int zOffset = basType->modelRotateTranslate[slotIdx][2];
                        int sinAngle = MathUtils::sin[entity->currentAngle];
                        int cosAngle = MathUtils::cos[entity->currentAngle];
                        int rotatedX = (entityIdx * cosAngle + zOffset * sinAngle) >> 16;
                        int rotatedZ = (cosAngle * zOffset - entityIdx * sinAngle) >> 16;
                        srcY += rotatedZ;
                        srcX += rotatedX;
                    }
                }
            }
            jvm::Ref<ProjAnim> proj = jvm::jnew<ProjAnim>(spotAnimId, Player::plane, srcX, srcY, SceneGraph::getTileHeight(Player::plane, srcX, srcY) - srcHeight, startDelay + client::loop, endDelay + client::loop, startAngle, arc, srcTargetId, dstHeight);
            proj->setTarget(dstY, startDelay + client::loop, -dstHeight + SceneGraph::getTileHeight(Player::plane, dstX, dstY), dstX);
            SceneGraph::projectiles->addTail(jvm::jnew<ProjAnimNode>(proj));
        }
    } else if (opcode == ServerProt::SOUND_AREA) {
        int coords = inboundBuffer->g1();
        int tileX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        int tileY = SceneGraph::currentChunkY + (coords & 0x7);
        int soundId = inboundBuffer->g2();
        if (soundId == 65535) {
            soundId = -1;
        }
        int packed = inboundBuffer->g1();
        int radius = (packed >> 4) & 0xF;
        int delay = inboundBuffer->g1();
        int loops = packed & 0x7;
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            int range = radius + 1;
            if (PlayerList::self->movementQueueX[0] >= tileX - range && range + tileX >= PlayerList::self->movementQueueX[0] && PlayerList::self->movementQueueY[0] >= tileY - range && PlayerList::self->movementQueueY[0] <= range + tileY && Preferences::ambientSoundsVolume != 0 && loops > 0 && SoundPlayer::size < 50 && soundId != -1) {
                SoundPlayer::ids[SoundPlayer::size] = soundId;
                SoundPlayer::loops[SoundPlayer::size] = loops;
                SoundPlayer::delays[SoundPlayer::size] = delay;
                SoundPlayer::sounds[SoundPlayer::size] = nullptr;
                SoundPlayer::positions[SoundPlayer::size] = radius + (tileX << 16) + (tileY << 8);
                SoundPlayer::size++;
            }
        }
    } else if (opcode == ServerProt::OBJ_DEL) {
        int coords = inboundBuffer->g1sub();
        int tileY = SceneGraph::currentChunkY + (coords & 0x7);
        int tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        int objId = inboundBuffer->g2();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            jvm::Ref<LinkedList> stack = SceneGraph::objStacks[Player::plane][tileX][tileY];
            if (stack != nullptr) {
                for (jvm::Ref<ObjStackNode> node = jvm::jcast<ObjStackNode>(stack->head()); node != nullptr; node = jvm::jcast<ObjStackNode>(stack->next())) {
                    if (node->value->type == (objId & 0x7FFF)) {
                        node->unlink();
                        break;
                    }
                }
                if (stack->head() == nullptr) {
                    SceneGraph::objStacks[Player::plane][tileX][tileY] = nullptr;
                }
                spawnGroundObject(tileY, tileX);
            }
        }
    }
}

void Protocol::readRebuildPacket(bool dynamic) {
    SceneGraph::dynamicMapRegion = dynamic;
    int var1 = 0;
    int var2 = 0;
    int var3 = 0;
    int var4 = 0;
    int var5 = 0;
    int var6 = 0;
    int var7 = 0;
    int var8 = 0;
    int var9 = 0;
    if (!SceneGraph::dynamicMapRegion) {
        var1 = inboundBuffer->g2add();
        var2 = (length - inboundBuffer->offset) / 16;
        LoginManager::regionsXteaKeys = jvm::newArray2D<int>(var2, 4);
        for (var3 = 0; var3 < var2; var3++) {
            for (var4 = 0; var4 < 4; var4++) {
                LoginManager::regionsXteaKeys[var3][var4] = inboundBuffer->mg4();
            }
        }
        var3 = inboundBuffer->g1sub();
        var4 = inboundBuffer->g2();
        var5 = inboundBuffer->g2add();
        var6 = inboundBuffer->g2add();
        LoginManager::regionBitPacked = jvm::JArray<int>(var2);
        LoginManager::mapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var2);
        LoginManager::npcSpawnsFilesBuffer = nullptr;
        LoginManager::underWaterMapFileIds = jvm::JArray<int>(var2);
        LoginManager::locationMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var2);
        LoginManager::underWaterLocationsMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var2);
        LoginManager::npcSpawnsFileIds = nullptr;
        LoginManager::mapFileIds = jvm::JArray<int>(var2);
        LoginManager::underWaterMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var2);
        LoginManager::locationsMapFileIds = jvm::JArray<int>(var2);
        LoginManager::underWaterLocationsMapFileIds = jvm::JArray<int>(var2);
        var2 = 0;
        bool isBlacklisted = ((var4 / 8 == 48) || (var4 / 8 == 49)) && var5 / 8 == 48;
        if (var4 / 8 == 48 && var5 / 8 == 148) {
            isBlacklisted = true;
        }
        for (var7 = (var4 - 6) / 8; var7 <= (var4 + 6) / 8; var7++) {
            for (var8 = (var5 - 6) / 8; var8 <= (var5 + 6) / 8; var8++) {
                var9 = (var7 << 8) + var8;
                if (isBlacklisted && ((var8 == 49) || (var8 == 149) || (var8 == 147) || (var7 == 50) || (var7 == 49 && var8 == 47))) {
                    LoginManager::regionBitPacked[var2] = var9;
                    LoginManager::mapFileIds[var2] = -1;
                    LoginManager::locationsMapFileIds[var2] = -1;
                    LoginManager::underWaterMapFileIds[var2] = -1;
                    LoginManager::underWaterLocationsMapFileIds[var2] = -1;
                } else {
                    LoginManager::regionBitPacked[var2] = var9;
                    LoginManager::mapFileIds[var2] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::MAP_PREFIX, JagString::parseInt(var7), LoginManager::UNDERSCORE, JagString::parseInt(var8)}));
                    LoginManager::locationsMapFileIds[var2] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::LOC_PREFIX, JagString::parseInt(var7), LoginManager::UNDERSCORE, JagString::parseInt(var8)}));
                    LoginManager::underWaterMapFileIds[var2] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::UNDERWATER_MAP_PREFIX, JagString::parseInt(var7), LoginManager::UNDERSCORE, JagString::parseInt(var8)}));
                    LoginManager::underWaterLocationsMapFileIds[var2] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::UNDERWATER_LOC_PREFIX, JagString::parseInt(var7), LoginManager::UNDERSCORE, JagString::parseInt(var8)}));
                }
                var2++;
            }
        }
        LoginManager::loadRegion(var3, var5, var4, var6, false, var1);
        return;
    }
    var1 = inboundBuffer->ig2add();
    var2 = inboundBuffer->ig2add();
    var3 = inboundBuffer->g1sub();
    var4 = inboundBuffer->ig2add();
    inboundBuffer->accessBits();
    int k = 0;
    for (var5 = 0; var5 < 4; var5++) {
        for (var6 = 0; var6 < 13; var6++) {
            for (k = 0; k < 13; k++) {
                var7 = inboundBuffer->gBits(1);
                if (var7 == 1) {
                    buildAreaChunks[var5][var6][k] = inboundBuffer->gBits(26);
                } else {
                    buildAreaChunks[var5][var6][k] = -1;
                }
            }
        }
    }
    inboundBuffer->accessBytes();
    var5 = (length - inboundBuffer->offset) / 16;
    LoginManager::regionsXteaKeys = jvm::newArray2D<int>(var5, 4);
    for (var6 = 0; var6 < var5; var6++) {
        for (k = 0; k < 4; k++) {
            LoginManager::regionsXteaKeys[var6][k] = inboundBuffer->mg4();
        }
    }
    var6 = inboundBuffer->g2();
    LoginManager::underWaterLocationsMapFileIds = jvm::JArray<int>(var5);
    LoginManager::locationsMapFileIds = jvm::JArray<int>(var5);
    LoginManager::mapFileIds = jvm::JArray<int>(var5);
    LoginManager::underWaterLocationsMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var5);
    LoginManager::npcSpawnsFileIds = nullptr;
    LoginManager::underWaterMapFileIds = jvm::JArray<int>(var5);
    LoginManager::locationMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var5);
    LoginManager::mapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var5);
    LoginManager::regionBitPacked = jvm::JArray<int>(var5);
    LoginManager::npcSpawnsFilesBuffer = nullptr;
    LoginManager::underWaterMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(var5);
    var5 = 0;
    for (k = 0; k < 4; k++) {
        for (var7 = 0; var7 < 13; var7++) {
            for (var8 = 0; var8 < 13; var8++) {
                var9 = buildAreaChunks[k][var7][var8];
                if (var9 != -1) {
                    int cx = (var9 >> 14) & 0x3FF;
                    int cy = (var9 >> 3) & 0x7FF;
                    int regionId = cy / 8 + ((cx / 8) << 8);
                    int m = 0;
                    for (m = 0; m < var5; m++) {
                        if (regionId == LoginManager::regionBitPacked[m]) {
                            regionId = -1;
                            break;
                        }
                    }
                    if (regionId != -1) {
                        LoginManager::regionBitPacked[var5] = regionId;
                        int rcy = regionId & 0xFF;
                        m = (regionId >> 8) & 0xFF;
                        LoginManager::mapFileIds[var5] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::MAP_PREFIX, JagString::parseInt(m), LoginManager::UNDERSCORE, JagString::parseInt(rcy)}));
                        LoginManager::locationsMapFileIds[var5] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::LOC_PREFIX, JagString::parseInt(m), LoginManager::UNDERSCORE, JagString::parseInt(rcy)}));
                        LoginManager::underWaterMapFileIds[var5] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::UNDERWATER_MAP_PREFIX, JagString::parseInt(m), LoginManager::UNDERSCORE, JagString::parseInt(rcy)}));
                        LoginManager::underWaterLocationsMapFileIds[var5] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::UNDERWATER_LOC_PREFIX, JagString::parseInt(m), LoginManager::UNDERSCORE, JagString::parseInt(rcy)}));
                        var5++;
                    }
                }
            }
        }
    }
    LoginManager::loadRegion(var3, var6, var2, var4, false, var1);
}

void Protocol::readExtendedPlayerInfo(int flags, int id, jvm::Ref<Player> player) {
    int int1 = 0;
    int int2 = 0;
    int savedOffset = 0;
    if ((flags & 0x80) != 0) {
        int1 = inboundBuffer->ig2();
        int2 = inboundBuffer->g1();
        int chatLen = inboundBuffer->g1();
        savedOffset = inboundBuffer->offset;
        bool isQuickChat = (int1 & 0x8000) != 0;
        if (player->username != nullptr && player->appearance != nullptr) {
            int64_t username37 = player->username->encode37();
            bool ignore = false;
            if (int2 <= 1) {
                if (!isQuickChat && ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat)) {
                    ignore = true;
                } else {
                    for (int idx = 0; idx < IgnoreList::size; idx++) {
                        if (IgnoreList::encodedUsernames[idx] == username37) {
                            ignore = true;
                            break;
                        }
                    }
                }
            }
            if (!ignore && Player::inTutorialIsland == 0) {
                chatBuffer->offset = 0;
                inboundBuffer->igdata(chatLen, chatBuffer->data);
                chatBuffer->offset = 0;
                int phraseId = -1;
                jvm::Ref<JagString> message;
                if (isQuickChat) {
                    jvm::Ref<QuickChatPhrase> phrase = QuickChatPhraseType::decodePhrase(chatBuffer);
                    int1 &= 0x7FFF;
                    phraseId = phrase->id;
                    message = phrase->type->decodeMessage(chatBuffer);
                } else {
                    message = Font::escape(formatChatMessage(chatBuffer)->encodeMessage());
                }
                player->chatMessage = message->trim();
                player->chatEffect = int1 & 0xFF;
                player->chatLoops = 150;
                player->chatColor = int1 >> 8;
                if (int2 == 2) {
                    Chat::add(phraseId, isQuickChat ? 17 : 1, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG1, player->getName()}));
                } else if (int2 == 1) {
                    Chat::add(phraseId, isQuickChat ? 17 : 1, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG0, player->getName()}));
                } else {
                    Chat::add(phraseId, isQuickChat ? 17 : 2, message, nullptr, player->getName());
                }
            }
        }
        inboundBuffer->offset = savedOffset + chatLen;
    }
    if ((flags & 0x1) != 0) {
        int1 = inboundBuffer->gsmarts();
        int2 = inboundBuffer->g1add();
        player->addHit(int2, client::loop, int1);
        if (player == PlayerList::self) PadControls::hurt(int1);  // not in Java
        player->hitpointsBarVisibleUntil = client::loop + 300;
        player->hitpointsBar = inboundBuffer->g1sub();
    }
    if ((flags & 0x8) != 0) {
        int1 = inboundBuffer->g2();
        if (int1 == 65535) {
            int1 = -1;
        }
        int2 = inboundBuffer->g1();
        Player::animate(int2, int1, player);
    }
    if ((flags & 0x4) != 0) {
        int1 = inboundBuffer->g1add();
        jvm::JArray<int8_t> bytes = jvm::JArray<int8_t>(int1);
        jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
        inboundBuffer->gdata(int1, bytes);
        PlayerList::appearanceCache[id] = buffer;
        player->decodeAppearance(buffer);
    }
    if ((flags & 0x2) != 0) {
        player->faceEntity = inboundBuffer->g2add();
        if (player->faceEntity == 65535) {
            player->faceEntity = -1;
        }
    }
    if ((flags & 0x400) != 0) {
        player->forceMoveStartX = inboundBuffer->g1neg();
        player->forceMoveStartY = inboundBuffer->g1();
        player->forceMoveDestX = inboundBuffer->g1add();
        player->forceMoveDestY = inboundBuffer->g1();
        player->forceMoveCyclesToStart = inboundBuffer->ig2() + client::loop;
        player->forceMoveCyclesToDest = inboundBuffer->ig2() + client::loop;
        player->forceMoveDirection = inboundBuffer->g1neg();
        player->movementQueueSize = 1;
        player->seqMovementSteps = 0;
    }
    if ((flags & 0x20) != 0) {
        player->chatMessage = inboundBuffer->gjstr();
        if (player->chatMessage->charAt(0) == 126) {
            player->chatMessage = player->chatMessage->substring(1);
            Chat::add(player->getName(), 2, player->chatMessage);
        } else if (player == PlayerList::self) {
            Chat::add(player->getName(), 2, player->chatMessage);
        }
        player->chatEffect = 0;
        player->chatColor = 0;
        player->chatLoops = 150;
    }
    if ((flags & 0x200) != 0) {
        int1 = inboundBuffer->gsmarts();
        int2 = inboundBuffer->g1sub();
        player->addHit(int2, client::loop, int1);
        if (player == PlayerList::self) PadControls::hurt(int1);  // not in Java
    }
    if ((flags & 0x800) != 0) {
        int1 = inboundBuffer->g1neg();
        jvm::JArray<int> seqIds = jvm::JArray<int>(int1);
        jvm::JArray<int> delays = jvm::JArray<int>(int1);
        jvm::JArray<int> slotMasks = jvm::JArray<int>(int1);
        for (int i = 0; i < int1; i++) {
            int seqId = inboundBuffer->ig2();
            if (seqId == 65535) {
                seqId = -1;
            }
            seqIds[i] = seqId;
            delays[i] = inboundBuffer->g1add();
            slotMasks[i] = inboundBuffer->g2();
        }
        Player::applySlotAnimations(delays, seqIds, player, slotMasks);
    }
    if ((flags & 0x100) != 0) {
        int1 = inboundBuffer->ig2();
        if (int1 == 65535) {
            int1 = -1;
        }
        int2 = inboundBuffer->mg4();
        bool shouldApply = (int1 == -1) || (player->spotAnimId == -1) || ([&]() -> bool { int seq1 = SeqTypeList::get(SpotAnimTypeList::get(int1)->seqId)->priority; return seq1 >= SeqTypeList::get(SpotAnimTypeList::get(player->spotAnimId)->seqId)->priority; }());
        if (shouldApply) {
            player->spotAnimStart = (int2 & 0xFFFF) + client::loop;
            player->spotAnimDelayClock = 0;
            player->spotAnimFrame = 0;
            player->spotAnimId = int1;
            if (player->spotAnimStart > client::loop) {
                player->spotAnimFrame = -1;
            }
            player->spotAnimY = int2 >> 16;
            player->spotAnimNextFrame = 1;
            if (player->spotAnimId != -1 && client::loop == player->spotAnimStart) {
                savedOffset = SpotAnimTypeList::get(player->spotAnimId)->seqId;
                if (savedOffset != -1) {
                    jvm::Ref<SeqType> seq = SeqTypeList::get(savedOffset);
                    if (seq != nullptr && seq->frames != nullptr) {
                        SoundPlayer::playSeqSound(player->yFine, seq, player->xFine, player == PlayerList::self, 0);
                    }
                }
            }
        }
    }
    if ((flags & 0x40) != 0) {
        player->faceX = inboundBuffer->g2();
        player->faceY = inboundBuffer->ig2add();
    }
}

void Protocol::readPlayerInfoPacket() {
    extendedCount = 0;
    removedCount = 0;
    readSelfPlayerInfo();
    readPlayerInfo();
    readNewPlayerInfo();
    readExtendedPlayerInfo();
    int i = 0;
    for (i = 0; i < removedCount; i++) {
        int playerId = removedIds[i];
        if (client::loop != PlayerList::players[playerId]->lastSeenLoop) {
            if (PlayerList::players[playerId]->soundRadius > 0) {
                AreaSoundManager::remove(PlayerList::players[playerId]);
            }
            PlayerList::players[playerId] = nullptr;
        }
    }
    if (length != inboundBuffer->offset) {
        throw jvm::RuntimeException(jvm::String("gpp1 pos:") + jvm::str(inboundBuffer->offset) + jvm::String(" psize:") + jvm::str(length));
    }
    for (i = 0; i < PlayerList::size; i++) {
        if (PlayerList::players[PlayerList::ids[i]] == nullptr) {
            throw jvm::RuntimeException(jvm::String("gpp2 pos:") + jvm::str(i) + jvm::String(" size:") + jvm::str(PlayerList::size));
        }
    }
}

void Protocol::readSelfPlayerInfo() {
    inboundBuffer->accessBits();
    int upated = inboundBuffer->gBits(1);
    if (upated == 0) {
        return;
    }
    int type = inboundBuffer->gBits(2);
    if (type == 0) {
        extendedIds[extendedCount++] = 2047;
        return;
    }
    int dir = 0;
    int hasExtended = 0;
    if (type == 1) {
        dir = inboundBuffer->gBits(3);
        PlayerList::self->move(1, dir);
        hasExtended = inboundBuffer->gBits(1);
        if (hasExtended == 1) {
            extendedIds[extendedCount++] = 2047;
        }
    } else if (type == 2) {
        if (inboundBuffer->gBits(1) == 1) {
            dir = inboundBuffer->gBits(3);
            PlayerList::self->move(2, dir);
            hasExtended = inboundBuffer->gBits(3);
            PlayerList::self->move(2, hasExtended);
        } else {
            dir = inboundBuffer->gBits(3);
            PlayerList::self->move(0, dir);
        }
        dir = inboundBuffer->gBits(1);
        if (dir == 1) {
            extendedIds[extendedCount++] = 2047;
        }
    } else if (type == 3) {
        dir = inboundBuffer->gBits(7);
        hasExtended = inboundBuffer->gBits(1);
        Player::plane = inboundBuffer->gBits(2);
        int hasExt = inboundBuffer->gBits(1);
        if (hasExt == 1) {
            extendedIds[extendedCount++] = 2047;
        }
        int x = inboundBuffer->gBits(7);
        PlayerList::self->teleport(x, hasExtended == 1, dir);
    }
}

void Protocol::readPlayerInfo() {
    int count = inboundBuffer->gBits(8);
    int i = 0;
    if (PlayerList::size > count) {
        for (i = count; i < PlayerList::size; i++) {
            removedIds[removedCount++] = PlayerList::ids[i];
        }
    }
    if (count > PlayerList::size) {
        throw jvm::RuntimeException(jvm::String("gppov1"));
    }
    PlayerList::size = 0;
    for (i = 0; i < count; i++) {
        int playerId = PlayerList::ids[i];
        jvm::Ref<Player> player = PlayerList::players[playerId];
        int updated = inboundBuffer->gBits(1);
        if (updated == 0) {
            PlayerList::ids[PlayerList::size++] = playerId;
            player->lastSeenLoop = client::loop;
        } else {
            int moveType = inboundBuffer->gBits(2);
            if (moveType == 0) {
                PlayerList::ids[PlayerList::size++] = playerId;
                player->lastSeenLoop = client::loop;
                extendedIds[extendedCount++] = playerId;
            } else {
                int dir = 0;
                int hasExtended = 0;
                if (moveType == 1) {
                    PlayerList::ids[PlayerList::size++] = playerId;
                    player->lastSeenLoop = client::loop;
                    dir = inboundBuffer->gBits(3);
                    player->move(1, dir);
                    hasExtended = inboundBuffer->gBits(1);
                    if (hasExtended == 1) {
                        extendedIds[extendedCount++] = playerId;
                    }
                } else if (moveType == 2) {
                    PlayerList::ids[PlayerList::size++] = playerId;
                    player->lastSeenLoop = client::loop;
                    if (inboundBuffer->gBits(1) == 1) {
                        dir = inboundBuffer->gBits(3);
                        player->move(2, dir);
                        hasExtended = inboundBuffer->gBits(3);
                        player->move(2, hasExtended);
                    } else {
                        dir = inboundBuffer->gBits(3);
                        player->move(0, dir);
                    }
                    dir = inboundBuffer->gBits(1);
                    if (dir == 1) {
                        extendedIds[extendedCount++] = playerId;
                    }
                } else if (moveType == 3) {
                    removedIds[removedCount++] = playerId;
                }
            }
        }
    }
}

void Protocol::readNewPlayerInfo() {
    while (true) {
        if (inboundBuffer->availableBits(length) >= 11) {
            int playerId = inboundBuffer->gBits(11);
            if (playerId != 2047) {
                bool isNew = false;
                if (PlayerList::players[playerId] == nullptr) {
                    PlayerList::players[playerId] = jvm::jnew<Player>();
                    isNew = true;
                    if (PlayerList::appearanceCache[playerId] != nullptr) {
                        PlayerList::players[playerId]->decodeAppearance(PlayerList::appearanceCache[playerId]);
                    }
                }
                PlayerList::ids[PlayerList::size++] = playerId;
                jvm::Ref<Player> player = PlayerList::players[playerId];
                player->lastSeenLoop = client::loop;
                int hasExtended = inboundBuffer->gBits(1);
                if (hasExtended == 1) {
                    extendedIds[extendedCount++] = playerId;
                }
                int dy = inboundBuffer->gBits(5);
                int angle = PathingEntity::ANGLES[inboundBuffer->gBits(3)];
                if (dy > 15) {
                    dy -= 32;
                }
                if (isNew) {
                    player->targetAngle = player->currentAngle = angle;
                }
                int discardWalk = inboundBuffer->gBits(1);
                int dx = inboundBuffer->gBits(5);
                if (dx > 15) {
                    dx -= 32;
                }
                player->teleport(dy + PlayerList::self->movementQueueX[0], discardWalk == 1, PlayerList::self->movementQueueY[0] + dx);
                continue;
            }
        }
        inboundBuffer->accessBytes();
        return;
    }
}

void Protocol::readExtendedPlayerInfo() {
    for (int i = 0; i < extendedCount; i++) {
        int id = extendedIds[i];
        jvm::Ref<Player> player = PlayerList::players[id];
        int flags = inboundBuffer->g1();
        if ((flags & 0x10) != 0) {
            flags += inboundBuffer->g1() << 8;
        }
        readExtendedPlayerInfo(flags, id, player);
    }
}

bool Protocol::readPacketInternal() {
    if (socket == nullptr) {
        return false;
    }
    int available = socket->available();
    if (available == 0) {
        return false;
    }
    if (opcode == -1) {
        available--;
        socket->read(0, 1, inboundBuffer->data);
        inboundBuffer->offset = 0;
        opcode = inboundBuffer->g1isaac();
        length = PACKET_LENGTHS[opcode];
    }
    if (length == -1) {
        if (available <= 0) {
            return false;
        }
        socket->read(0, 1, inboundBuffer->data);
        available--;
        length = inboundBuffer->data[0] & 0xFF;
    } else if (length == -2) {
        if (available <= 1) {
            return false;
        }
        available -= 2;
        socket->read(0, 2, inboundBuffer->data);
        inboundBuffer->offset = 0;
        length = inboundBuffer->g2();
    }
    if (length > available) {
        return false;
    }
    inboundBuffer->offset = 0;
    socket->read(0, length, inboundBuffer->data);
    opcode4 = opcode3;
    opcode3 = opcode2;
    opcode2 = opcode;
    LoginManager::ticksSinceLastPacket = 0;
    if (opcode == ServerProt::VARP_SMALL) {
        int id = inboundBuffer->g2add();
        int8_t value = inboundBuffer->g1bneg();
        VarpDomain::set((int)value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::RUN_CS2) {
        int tracknum = inboundBuffer->g2();
        jvm::Ref<JagString> argTypes = inboundBuffer->gjstr();
        jvm::JArray<jvm::Ref<jvm::JObject> > scriptArgs = jvm::JArray<jvm::Ref<jvm::JObject> >(argTypes->length() + 1);
        for (int i = argTypes->length() - 1; i >= 0; i--) {
            if (argTypes->charAt(i) == 115) {
                scriptArgs[i + 1] = inboundBuffer->gjstr();
            } else {
                scriptArgs[i + 1] = jvm::Ref<jvm::JObject>(jvm::boxInt(inboundBuffer->g4()));
            }
        }
        scriptArgs[0] = jvm::Ref<jvm::JObject>(jvm::boxInt(inboundBuffer->g4()));
        setVerifyId(tracknum);
        jvm::Ref<HookRequest> request = jvm::jnew<HookRequest>();
        request->arguments = scriptArgs;
        ScriptRunner::run(request);
        PadKeys::script(jvm::jcast<jvm::JInteger>(scriptArgs[0])->value);  // not in Java
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_GAME) {
        jvm::Ref<JagString> message = inboundBuffer->gjstr();
        if (message->endsWith(TRADEREQ)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 4, LocalizedText::TRADEREQ);
            }
        } else if (message->endsWith(CHALREQ)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                jvm::Ref<JagString> detail = [&]() -> jvm::Ref<JagString> { int seq1 = message->length() - 9; return message->substring(seq1, message->indexOf(JagString::COLON) + 1); }();
                Chat::add(name, 8, detail);
            }
        } else if (message->endsWith(ASSISTREQ)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 10, JagString::EMPTY);
            }
        } else if (message->endsWith(CLAN)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(CLAN), 0);
            Chat::add(JagString::EMPTY, 11, name);
        } else if (message->endsWith(TRADE)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(TRADE), 0);
            if (Player::inTutorialIsland == 0) {
                Chat::add(JagString::EMPTY, 12, name);
            }
        } else if (message->endsWith(ASSIST)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(ASSIST), 0);
            if (Player::inTutorialIsland == 0) {
                Chat::add(JagString::EMPTY, 13, name);
            }
        } else if (message->endsWith(DUELSTAKE)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 14, JagString::EMPTY);
            }
        } else if (message->endsWith(DUELFRIEND)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 15, JagString::EMPTY);
            }
        } else if (message->endsWith(CLAN_REQUEST_SUFFIX)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 16, JagString::EMPTY);
            }
        } else if (message->endsWith(ALLY_REQUEST_SUFFIX)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            int64_t name37 = name->encode37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                jvm::Ref<JagString> detail = [&]() -> jvm::Ref<JagString> { int seq2 = message->length() - 9; return message->substring(seq2, message->indexOf(JagString::COLON) + 1); }();
                Chat::add(name, 21, detail);
            }
        } else {
            Chat::add(JagString::EMPTY, 0, message);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETTEXT3) {
        int id = inboundBuffer->ig2();
        int tracknum = inboundBuffer->g2add();
        jvm::Ref<JagString> value = inboundBuffer->gjstr();
        setVerifyId(tracknum);
        DelayedStateChange::setVarcStrServer(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_ZONE_PARTIAL_ENCLOSED) {
        SceneGraph::currentChunkY = inboundBuffer->g1add();
        SceneGraph::currentChunkX = inboundBuffer->g1sub();
        while (length > inboundBuffer->offset) {
            opcode = inboundBuffer->g1();
            readZonePacket();
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLEAR_MINIMAP_FLAG) {
        opcode = -1;
        LoginManager::mapFlagX = 0;
        return true;
    } else if (opcode == ServerProt::IF_SETSCROLLPOS) {
        int id = inboundBuffer->mg4();
        int pos = inboundBuffer->ig2();
        int tracknum = inboundBuffer->g2();
        setVerifyId(tracknum);
        DelayedStateChange::setComponentScrollServer(pos, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLAN_QUICK_CHAT) {
        int64_t name37 = inboundBuffer->g8();
        inboundBuffer->g1b();
        int64_t clan37 = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int rights = inboundBuffer->g1();
        int quickchatId = inboundBuffer->g2();
        bool ignored = false;
        int64_t messageId = ((int64_t)top << 32) + bot;
        int n = 0;
        while (true) {
            if (n < 100) {
                if (messageId != Chat::recentMessages[n]) {
                    n++;
                    continue;
                }
                ignored = true;
                break;
            }
            if (rights <= 1) {
                for (n = 0; n < IgnoreList::size; n++) {
                    if (IgnoreList::encodedUsernames[n] == name37) {
                        ignored = true;
                        goto check_break1;
                    }
                }
            }
            break;
        }
        check_break1:;
        if (!ignored && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            jvm::Ref<JagString> message = QuickChatPhraseTypeList::get(quickchatId)->decodeMessage(inboundBuffer);
            if ((rights == 2) || (rights == 3)) {
                [&]() { jvm::Ref<JagString> seq3 = Base37::decode37(clan37)->toTitleCase(); Chat::add(quickchatId, 20, message, seq3, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG1, Base37::decode37(name37)->toTitleCase()})); }();
            } else if (rights == 1) {
                [&]() { jvm::Ref<JagString> seq4 = Base37::decode37(clan37)->toTitleCase(); Chat::add(quickchatId, 20, message, seq4, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG0, Base37::decode37(name37)->toTitleCase()})); }();
            } else {
                [&]() { jvm::Ref<JagString> seq5 = Base37::decode37(clan37)->toTitleCase(); Chat::add(quickchatId, 20, message, seq5, Base37::decode37(name37)->toTitleCase()); }();
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::JOIN_CLAN_CHAT) {
        ClanChat::transmitAt = InterfaceList::transmitTimer;
        int64_t owner37 = inboundBuffer->g8();
        if (owner37 == INT64_C(0)) {
            ClanChat::owner = nullptr;
            opcode = -1;
            ClanChat::name = nullptr;
            ClanChat::members = nullptr;
            ClanChat::size = 0;
            return true;
        }
        int64_t name37 = inboundBuffer->g8();
        ClanChat::name = Base37::decode37(name37);
        ClanChat::owner = Base37::decode37(owner37);
        ClanChat::minKick = inboundBuffer->g1b();
        int clanSize = inboundBuffer->g1();
        if (clanSize == 255) {
            opcode = -1;
            return true;
        }
        ClanChat::size = clanSize;
        jvm::JArray<jvm::Ref<ClanMember> > members = jvm::JArray<jvm::Ref<ClanMember> >(100);
        for (int i = 0; i < ClanChat::size; i++) {
            members[i] = jvm::jnew<ClanMember>();
            members[i]->key = inboundBuffer->g8();
            members[i]->username = Base37::decode37(members[i]->key);
            members[i]->world = inboundBuffer->g2();
            members[i]->rank = inboundBuffer->g1b();
            members[i]->worldName = inboundBuffer->gjstr();
            if (members[i]->key == Player::name37) {
                ClanChat::rank = members[i]->rank;
            }
        }
        int count = ClanChat::size;
        while (count > 0) {
            bool sorted = true;
            count--;
            for (int i = 0; i < count; i++) {
                if (members[i]->username->compareTo(members[i + 1]->username) > 0) {
                    sorted = false;
                    jvm::Ref<ClanMember> member = members[i];
                    members[i] = members[i + 1];
                    members[i + 1] = member;
                }
            }
            if (sorted) {
                break;
            }
        }
        ClanChat::members = members;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::LAST_LOGIN_INFO) {
        int ip32 = inboundBuffer->img4();
        Player::lastLogAddress = GameShell::signLink->getReverseDns(ip32);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::PLAYER_INFO) {
        readPlayerInfoPacket();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETTEXT2) {
        int tracknum = inboundBuffer->g2();
        jvm::Ref<JagString> text = inboundBuffer->gjstr();
        int id = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::setVarcStrServer(text, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CHAT_FILTER_SETTINGS) {
        Chat::publicFilter = inboundBuffer->g1();
        Chat::privateFilter = inboundBuffer->g1();
        Chat::tradeFilter = inboundBuffer->g1();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_INTERACTION) {
        int cursor = inboundBuffer->ig2add();
        if (cursor == 65535) {
            cursor = -1;
        }
        int top = inboundBuffer->g1();
        int optId = inboundBuffer->g1();
        jvm::Ref<JagString> option = inboundBuffer->gjstr();
        if (optId >= 1 && optId <= 8) {
            if (option->equalsIgnoreCase(MiniMenu::NULL_)) {
                option = nullptr;
            }
            Player::options[optId - 1] = option;
            Player::cursors[optId - 1] = cursor;
            Player::secondaryOptions[optId - 1] = top == 0;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::VARP_LARGE) {
        int value = inboundBuffer->g4();
        int id = inboundBuffer->g2add();
        VarpDomain::set(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETHIDE) {
        int parent = inboundBuffer->g1neg();
        int tracknum = inboundBuffer->g2();
        int reset = inboundBuffer->ig4();
        setVerifyId(tracknum);
        DelayedStateChange::setComponentHiddenServer(reset, parent);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_OPENSUB) {
        int parent = inboundBuffer->ig2add();
        int reset = inboundBuffer->g1add();
        int tracknum = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        if (reset == 2) {
            WorldMap::reset();
        }
        InterfaceList::topLevelInterface = parent;
        InterfaceList::resetAnimations(parent);
        InterfaceList::layoutTopLevel(false);
        InterfaceList::runOnLoadScripts(InterfaceList::topLevelInterface);
        for (int i = 0; i < 100; i++) {
            InterfaceList::rectangleDirty[i] = true;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLIENT_SETVARC_LARGE) {
        int tracknum = inboundBuffer->ig2add();
        int value = inboundBuffer->g4();
        int id = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::updateVarC(id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_QUICKCHAT_PRIVATE_ECHO) {
        int64_t name37 = inboundBuffer->g8();
        int chatId = inboundBuffer->g2();
        jvm::Ref<JagString> message = QuickChatPhraseTypeList::get(chatId)->decodeMessage(inboundBuffer);
        Chat::add(chatId, 19, message, nullptr, Base37::decode37(name37)->toTitleCase());
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_UID192) {
        writeRandom(inboundBuffer);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::RESET_CLIENT_VARCACHE) {
        VarpDomain::reset();
        InterfaceList::redrawActiveInterfaces();
        VarpDomain::updatedVarpsWriterIndex += 32;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_LOOKAT) {
        int tracknum = inboundBuffer->g2();
        int tx = inboundBuffer->g1();
        int tz = inboundBuffer->g1();
        int cy = inboundBuffer->g2();
        int step = inboundBuffer->g1();
        int dur = inboundBuffer->g1();
        setVerifyId(tracknum);
        Camera::setLockedLookAt(cy, tz, step, tx, dur);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETANIM) {
        int id = inboundBuffer->mg4();
        int value = inboundBuffer->ig2b();
        int tracknum = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::setComponentAnimServer(id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::WIDGETSTRUCT_SETTING) {
        int value = inboundBuffer->ig2add();
        int parent = inboundBuffer->ig4();
        int tracknum = inboundBuffer->g2add();
        int end = inboundBuffer->ig2();
        if (end == 65535) {
            end = -1;
        }
        int start = inboundBuffer->g2add();
        if (start == 65535) {
            start = -1;
        }
        setVerifyId(tracknum);
        jvm::Ref<ServerActiveProperties> properties;
        for (int slot = start; slot <= end; slot++) {
            int64_t ptr = (int64_t)slot + ((int64_t)parent << 32);
            jvm::Ref<ServerActiveProperties> prev = jvm::jcast<ServerActiveProperties>(InterfaceList::properties->get(ptr));
            if (prev != nullptr) {
                properties = jvm::jnew<ServerActiveProperties>(prev->events, value);
                prev->unlink();
            } else if (slot == -1) {
                properties = jvm::jnew<ServerActiveProperties>(InterfaceList::getComponent(parent)->properties->events, value);
            } else {
                properties = jvm::jnew<ServerActiveProperties>(0, value);
            }
            InterfaceList::properties->put(properties, ptr);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SPOTANIM_ENTITY) {
        int delay = inboundBuffer->g2();
        int height = inboundBuffer->ig2();
        int target = inboundBuffer->img4();
        int gfxId = inboundBuffer->ig2add();
        if (target >> 30 == 0) {
            jvm::Ref<SeqType> seq;
            if (target >> 29 != 0) {
                int npcId = target & 0xFFFF;
                jvm::Ref<Npc> npc = NpcList::npcs[npcId];
                if (npc != nullptr) {
                    if (gfxId == 65535) {
                        gfxId = -1;
                    }
                    bool animated = (gfxId == -1) || (npc->spotAnimId == -1) || ([&]() -> bool { int seq6 = SeqTypeList::get(SpotAnimTypeList::get(gfxId)->seqId)->priority; return seq6 >= SeqTypeList::get(SpotAnimTypeList::get(npc->spotAnimId)->seqId)->priority; }());
                    if (animated) {
                        npc->spotAnimDelayClock = 0;
                        npc->spotAnimId = gfxId;
                        npc->spotAnimStart = client::loop + delay;
                        npc->spotAnimFrame = 0;
                        if (npc->spotAnimStart > client::loop) {
                            npc->spotAnimFrame = -1;
                        }
                        npc->spotAnimY = height;
                        npc->spotAnimNextFrame = 1;
                        if (npc->spotAnimId != -1 && client::loop == npc->spotAnimStart) {
                            int seqId = SpotAnimTypeList::get(npc->spotAnimId)->seqId;
                            if (seqId != -1) {
                                seq = SeqTypeList::get(seqId);
                                if (seq->frames != nullptr) {
                                    SoundPlayer::playSeqSound(npc->yFine, seq, npc->xFine, false, 0);
                                }
                            }
                        }
                    }
                }
            } else if (target >> 28 != 0) {
                int playerId = target & 0xFFFF;
                jvm::Ref<Player> player;
                if (PlayerList::selfId == playerId) {
                    player = PlayerList::self;
                } else {
                    player = PlayerList::players[playerId];
                }
                if (player != nullptr) {
                    if (gfxId == 65535) {
                        gfxId = -1;
                    }
                    bool animated = (gfxId == -1) || (player->spotAnimId == -1) || ([&]() -> bool { int seq7 = SeqTypeList::get(SpotAnimTypeList::get(gfxId)->seqId)->priority; return seq7 >= SeqTypeList::get(SpotAnimTypeList::get(player->spotAnimId)->seqId)->priority; }());
                    if (animated) {
                        player->spotAnimStart = delay + client::loop;
                        player->spotAnimY = height;
                        player->spotAnimId = gfxId;
                        player->spotAnimNextFrame = 1;
                        player->spotAnimDelayClock = 0;
                        player->spotAnimFrame = 0;
                        if (player->spotAnimStart > client::loop) {
                            player->spotAnimFrame = -1;
                        }
                        if (player->spotAnimId != -1 && player->spotAnimStart == client::loop) {
                            int seqId = SpotAnimTypeList::get(player->spotAnimId)->seqId;
                            if (seqId != -1) {
                                seq = SeqTypeList::get(seqId);
                                if (seq->frames != nullptr) {
                                    SoundPlayer::playSeqSound(player->yFine, seq, player->xFine, player == PlayerList::self, 0);
                                }
                            }
                        }
                    }
                }
            }
        } else {
            int plane = (target >> 28) & 0x3;
            int posX = ((target >> 14) & 0x3FFF) - Camera::originX;
            int posY = (target & 0x3FFF) - Camera::originY;
            if (posX >= 0 && posY >= 0 && posX < 104 && posY < 104) {
                posY = posY * 128 + 64;
                posX = posX * 128 + 64;
                jvm::Ref<SpotAnim> spotAnim = jvm::jnew<SpotAnim>(gfxId, plane, posX, posY, SceneGraph::getTileHeight(plane, posX, posY) - height, delay, client::loop);
                SceneGraph::spotanims->addTail(jvm::jnew<SpotAnimNode>(spotAnim));
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::INTERFACE_ANIMATE_ROTATE) {
        int ptr = inboundBuffer->mg4();
        int tracknum = inboundBuffer->g2add();
        int pitchStep = inboundBuffer->g2();
        int yawStep = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::setComponentModelRotationSpeedServer(yawStep + (pitchStep << 16), ptr);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_STAT) {
        InterfaceList::redrawActiveInterfaces();
        int level = inboundBuffer->g1add();
        int xp = inboundBuffer->img4();
        int skill = inboundBuffer->g1();
        PlayerSkillXpTable::experience[skill] = xp;
        PlayerSkillXpTable::boostedLevels[skill] = level;
        PlayerSkillXpTable::baseLevels[skill] = 1;
        for (int i = 0; i < 98; i++) {
            if (PlayerSkillXpTable::xpLevelLookup[i] <= xp) {
                PlayerSkillXpTable::baseLevels[skill] = i + 2;
            }
        }
        (void)0;
        PlayerSkillXpTable::updatedStats[PlayerSkillXpTable::updatedStatsWriterIndex++ & 0x1F] = skill;
        opcode = -1;
        return true;
    } else if ((opcode == ServerProt::MAP_PROJANIM) || (opcode == ServerProt::MAP_PROJANIM_3) || (opcode == ServerProt::SOUND_AREA) || (opcode == ServerProt::OBJ_COUNT) || (opcode == ServerProt::LOC_ADD_CHANGE) || (opcode == ServerProt::OBJ_ADD) || (opcode == ServerProt::SPOTANIM_SPECIFIC) || (opcode == ServerProt::MAP_PROJANIM_2) || (opcode == ServerProt::OBJ_DEL) || (opcode == ServerProt::OBJ_REVEAL) || (opcode == ServerProt::LOC_ANIM) || (opcode == ServerProt::LOC_DEL) || (opcode == ServerProt::LOC_ADD)) {
        readZonePacket();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_CLOSESUB) {
        int tracknum = inboundBuffer->g2();
        int id = inboundBuffer->g4();
        setVerifyId(tracknum);
        jvm::Ref<ComponentPointer> pointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)id));
        if (pointer != nullptr) {
            InterfaceList::closeInterface(true, pointer);
        }
        if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
            InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
            Cs1ScriptRunner::pleaseWaitComponent = nullptr;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_FORCEANGLE) {
        int yaw = inboundBuffer->ig2();
        int tracknum = inboundBuffer->g2();
        int pitch = inboundBuffer->g2();
        setVerifyId(tracknum);
        Camera::yawTarget = (double)yaw;
        Camera::pitchTarget = (double)pitch;
        if (Camera::cameraType == 2) {
            Camera::cameraPitch = jvm::d2i(Camera::pitchTarget);
            Camera::cameraYaw = jvm::d2i(Camera::yawTarget);
        }
        Camera::clampCameraAngle();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETANGLE) {
        int pitch = inboundBuffer->g2();
        int tracknum = inboundBuffer->g2add();
        int scale = inboundBuffer->ig2add();
        int yaw = inboundBuffer->ig2add();
        int ptr = inboundBuffer->g4();
        setVerifyId(tracknum);
        DelayedStateChange::updateView(scale, ptr, yaw, pitch);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_ZONE_FULL_FOLLOWS) {
        SceneGraph::currentChunkX = inboundBuffer->g1();
        SceneGraph::currentChunkY = inboundBuffer->g1neg();
        for (int x = SceneGraph::currentChunkX; x < SceneGraph::currentChunkX + 8; x++) {
            for (int y = SceneGraph::currentChunkY; y < SceneGraph::currentChunkY + 8; y++) {
                if (SceneGraph::objStacks[Player::plane][x][y] != nullptr) {
                    SceneGraph::objStacks[Player::plane][x][y] = nullptr;
                    spawnGroundObject(y, x);
                }
            }
        }
        for (jvm::Ref<ChangeLocRequest> loc = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->head()); loc != nullptr; loc = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->next())) {
            if (loc->x >= SceneGraph::currentChunkX && SceneGraph::currentChunkX + 8 > loc->x && loc->y >= SceneGraph::currentChunkY && loc->y < SceneGraph::currentChunkY + 8 && loc->level == Player::plane) {
                loc->resetLoops = 0;
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_INV_CLEAR) {
        int id = inboundBuffer->mg4();
        jvm::Ref<Component> component = InterfaceList::getComponent(id);
        for (int i = 0; i < component->objTypes.length(); i++) {
            component->objTypes[i] = -1;
            component->objTypes[i] = 0;
        }
        InterfaceList::redraw(component);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETMODEL) {
        int id = inboundBuffer->ig4();
        int tracknum = inboundBuffer->ig2add();
        int modelId = inboundBuffer->g2add();
        if (modelId == 65535) {
            modelId = -1;
        }
        setVerifyId(tracknum);
        DelayedStateChange::updateComponentModel(-1, 1, id, modelId);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_MINIMAP_STATE) {
        MiniMap::state = inboundBuffer->g1();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::TELEPORT_LOCAL_PLAYER) {
        int pos1 = inboundBuffer->g1sub();
        int flags = inboundBuffer->g1add();
        int pos2 = inboundBuffer->g1();
        Player::plane = flags >> 1;
        PlayerList::self->teleport(pos1, (flags & 0x1) == 1, pos2);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_FRIENDLIST) {
        int64_t name37 = inboundBuffer->g8();
        int worldId = inboundBuffer->g2();
        int x = inboundBuffer->g1();
        bool ignored = true;
        if (name37 < INT64_C(0)) {
            name37 &= INT64_C(9223372036854775807);
            ignored = false;
        }
        jvm::Ref<JagString> worldName = JagString::EMPTY;
        if (worldId > 0) {
            worldName = inboundBuffer->gjstr();
        }
        jvm::Ref<JagString> name = Base37::decode37(name37)->toTitleCase();
        for (int i = 0; i < FriendsList::size; i++) {
            if (name37 == FriendsList::encodedUsernames[i]) {
                if (worldId != FriendsList::worlds[i]) {
                    FriendsList::worlds[i] = worldId;
                    if (worldId > 0) {
                        Chat::add(JagString::EMPTY, 5, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{name, LocalizedText::FRIENDLOGIN}));
                    }
                    if (worldId == 0) {
                        Chat::add(JagString::EMPTY, 5, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{name, LocalizedText::FRIENDLOGOUT}));
                    }
                }
                FriendsList::worldNames[i] = worldName;
                FriendsList::ranks[i] = x;
                name = nullptr;
                FriendsList::sameGame[i] = ignored;
                break;
            }
        }
        if (name != nullptr && FriendsList::size < 200) {
            FriendsList::encodedUsernames[FriendsList::size] = name37;
            FriendsList::usernames[FriendsList::size] = name;
            FriendsList::worlds[FriendsList::size] = worldId;
            FriendsList::worldNames[FriendsList::size] = worldName;
            FriendsList::ranks[FriendsList::size] = x;
            FriendsList::sameGame[FriendsList::size] = ignored;
            FriendsList::size++;
        }
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        int friendCount = FriendsList::size;
        while (friendCount > 0) {
            friendCount--;
            bool sorting = true;
            for (int i = 0; i < friendCount; i++) {
                if ((FriendsList::worlds[i] != Player::worldId && Player::worldId == FriendsList::worlds[i + 1]) || (FriendsList::worlds[i] == 0 && FriendsList::worlds[i + 1] != 0)) {
                    sorting = false;
                    int tmpWorld = FriendsList::worlds[i];
                    FriendsList::worlds[i] = FriendsList::worlds[i + 1];
                    FriendsList::worlds[i + 1] = tmpWorld;
                    jvm::Ref<JagString> tmpWorldName = FriendsList::worldNames[i];
                    FriendsList::worldNames[i] = FriendsList::worldNames[i + 1];
                    FriendsList::worldNames[i + 1] = tmpWorldName;
                    jvm::Ref<JagString> tmpUsername = FriendsList::usernames[i];
                    FriendsList::usernames[i] = FriendsList::usernames[i + 1];
                    FriendsList::usernames[i + 1] = tmpUsername;
                    int64_t tmpEncoded = FriendsList::encodedUsernames[i];
                    FriendsList::encodedUsernames[i] = FriendsList::encodedUsernames[i + 1];
                    FriendsList::encodedUsernames[i + 1] = tmpEncoded;
                    int tmpRank = FriendsList::ranks[i];
                    FriendsList::ranks[i] = FriendsList::ranks[i + 1];
                    FriendsList::ranks[i + 1] = tmpRank;
                    bool tmpSameGame = FriendsList::sameGame[i];
                    FriendsList::sameGame[i] = FriendsList::sameGame[i + 1];
                    FriendsList::sameGame[i + 1] = tmpSameGame;
                }
            }
            if (sorting) {
                break;
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_WALK_TEXT) {
        if (length == 0) {
            MiniMenu::walkText = LocalizedText::WALKHERE;
        } else {
            MiniMenu::walkText = inboundBuffer->gjstr();
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::FORCE_VARP_REFRESH) {
        for (int i = 0; i < VarpDomain::activeVarps.length(); i++) {
            if (VarpDomain::varp[i] != VarpDomain::activeVarps[i]) {
                VarpDomain::activeVarps[i] = VarpDomain::varp[i];
                VarpDomain::refreshMagicVarp(i);
                VarpDomain::updatedVarps[VarpDomain::updatedVarpsWriterIndex++ & 0x1F] = i;
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAMERA_DETACH) {
        int tracknum = inboundBuffer->g2();
        int type = inboundBuffer->g1();
        int modelId = inboundBuffer->g1();
        int counter = inboundBuffer->g2();
        int speed = inboundBuffer->g1();
        int accel = inboundBuffer->g1();
        setVerifyId(tracknum);
        Camera::setLockedPosition(true, speed, counter, accel, modelId, type);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_QUICKCHAT_PRIVATE) {
        int64_t name = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int rights = inboundBuffer->g1();
        int chatId = inboundBuffer->g2();
        bool ignore = false;
        int64_t messageId = ((int64_t)top << 32) + bot;
        int ix = 0;
        while (true) {
            if (ix < 100) {
                if (messageId != Chat::recentMessages[ix]) {
                    ix++;
                    continue;
                }
                ignore = true;
                break;
            }
            if (rights <= 1) {
                for (ix = 0; ix < IgnoreList::size; ix++) {
                    if (name == IgnoreList::encodedUsernames[ix]) {
                        ignore = true;
                        goto check_break2;
                    }
                }
            }
            break;
        }
        check_break2:;
        if (!ignore && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            jvm::Ref<JagString> message = QuickChatPhraseTypeList::get(chatId)->decodeMessage(inboundBuffer);
            if (rights == 2) {
                Chat::add(chatId, 18, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG1, Base37::decode37(name)->toTitleCase()}));
            } else if (rights == 1) {
                Chat::add(chatId, 18, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG0, Base37::decode37(name)->toTitleCase()}));
            } else {
                Chat::add(chatId, 18, message, nullptr, Base37::decode37(name)->toTitleCase());
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SWITCH_WIDGET) {
        int source = inboundBuffer->img4();
        int tracknum = inboundBuffer->g2add();
        int target = inboundBuffer->img4();
        setVerifyId(tracknum);
        jvm::Ref<ComponentPointer> src = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)source));
        jvm::Ref<ComponentPointer> tgt = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)target));
        if (tgt != nullptr) {
            InterfaceList::closeInterface((src == nullptr) || (tgt->interfaceId != src->interfaceId), tgt);
        }
        if (src != nullptr) {
            src->unlink();
            InterfaceList::openInterfaces->put(src, (int64_t)target);
        }
        jvm::Ref<Component> component = InterfaceList::getComponent(source);
        if (component != nullptr) {
            InterfaceList::redraw(component);
        }
        component = InterfaceList::getComponent(target);
        if (component != nullptr) {
            InterfaceList::redraw(component);
            InterfaceList::layoutComponent(component, true);
        }
        if (InterfaceList::topLevelInterface != -1) {
            InterfaceList::runScripts(1, InterfaceList::topLevelInterface);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_SHAKE) {
        int tracknum = inboundBuffer->g2();
        int cameraId = inboundBuffer->g1();
        int jitter = inboundBuffer->g1();
        int amplitude = inboundBuffer->g1();
        int frequency = inboundBuffer->g1();
        int shake4 = inboundBuffer->g2();
        setVerifyId(tracknum);
        Camera::customCameraActive[cameraId] = true;
        Camera::cameraJitter[cameraId] = jitter;
        Camera::cameraAmplitude[cameraId] = amplitude;
        Camera::cameraFrequency[cameraId] = frequency;
        cameraShakePhase[cameraId] = shake4;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETCOLOUR) {
        int id = inboundBuffer->img4();
        int tracknum = inboundBuffer->g2add();
        int color = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::setColor(color, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_REBOOT_TIMER) {
        Player::rebootTimer = inboundBuffer->g2() * 30;
        opcode = -1;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (opcode == ServerProt::REFLECTION_CHEAT_CHECK) {
        ReflectionCheck::push(GameShell::signLink, inboundBuffer, length);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLIENT_SETVARC_SMALL) {
        int tracknum = inboundBuffer->ig2();
        int value = inboundBuffer->g1neg();
        int id = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::updateVarC(id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_RUNENERGY) {
        InterfaceList::redrawActiveInterfaces();
        Player::runEnergy = inboundBuffer->g1();
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::GAME_FRAME_UNK) {
        if (InterfaceList::topLevelInterface != -1) {
            InterfaceList::runScripts(0, InterfaceList::topLevelInterface);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::DELETE_INVENTORY) {
        int id = inboundBuffer->ig2();
        Inv::delete_(id);
        Inv::updatedInventories[Inv::updatedInventoriesWriterIndex++ & 0x1F] = id & 0x7FFF;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::NPC_ANIM_SPECIFIC) {
        int npcId = inboundBuffer->ig2();
        int value = inboundBuffer->g1sub();
        int seqId = inboundBuffer->g2();
        jvm::Ref<Npc> npc = NpcList::npcs[npcId];
        if (npc != nullptr) {
            animateNpc(value, seqId, npc);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_RUNWEIGHT) {
        InterfaceList::redrawActiveInterfaces();
        Player::weight = inboundBuffer->g2b();
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_PRIVATE_ECHO) {
        int64_t name37 = inboundBuffer->g8();
        jvm::Ref<JagString> message = Font::escape(formatChatMessage(inboundBuffer)->encodeMessage());
        Chat::add(Base37::decode37(name37)->toTitleCase(), 6, message);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::URL_OPEN) {
        if (GameShell::fullScreenFrame != nullptr) {
            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
        }
        jvm::JArray<int8_t> data = jvm::JArray<int8_t>(length);
        inboundBuffer->gBytesIsaac(data, length);
        jvm::Ref<JagString> url = JagString::decodeString(data, length, 0);
        if (GameShell::frame == nullptr && ((SignLink::clientMode == 3) || !jvm::startsWith(SignLink::osName, jvm::String("win")) || client::haveIe6)) {
            ScriptRunner::openUrl(url, true);
        } else {
            ScriptRunner::url = url;
            newTab = true;
            openUrlRequest = GameShell::signLink->openUrl(jvm::newStringLatin1(url->toByteArray()));
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::GENERATE_CHAT_HEAD_FROM_BODY) {
        int tracknum = inboundBuffer->g2add();
        int id = inboundBuffer->mg4();
        int value1 = inboundBuffer->ig2add();
        int value2 = inboundBuffer->ig2();
        int value3 = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::updateComponentModel(value1, 7, id, (value2 << 16) | value3);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::VARBIT_SMALL) {
        int value = inboundBuffer->g1add();
        int id = inboundBuffer->ig2();
        VarpDomain::setVarbit(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_OPENTOP) {
        int type = inboundBuffer->g1();
        int pointer = inboundBuffer->mg4();
        int tracknum = inboundBuffer->g2add();
        int component = inboundBuffer->g2();
        setVerifyId(tracknum);
        jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)pointer));
        if (ptr != nullptr) {
            InterfaceList::closeInterface(ptr->interfaceId != component, ptr);
        }
        openTopLevelInterface(component, pointer, type);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::RESET_ANIMS) {
        for (int i = 0; i < PlayerList::players.length(); i++) {
            if (PlayerList::players[i] != nullptr) {
                PlayerList::players[i]->seqId = -1;
            }
        }
        for (int i = 0; i < NpcList::npcs.length(); i++) {
            if (NpcList::npcs[i] != nullptr) {
                NpcList::npcs[i]->seqId = -1;
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::HINT_ARROW) {
        int flags = inboundBuffer->g1();
        jvm::Ref<MapMarker> mapMarker = jvm::jnew<MapMarker>();
        int slot = flags >> 6;
        mapMarker->type = flags & 0x3F;
        mapMarker->arrowSpriteId = inboundBuffer->g1();
        if (mapMarker->arrowSpriteId >= 0 && mapMarker->arrowSpriteId < Sprites::headhints.length()) {
            if ((mapMarker->type == 1) || (mapMarker->type == 10)) {
                mapMarker->actorTargetId = inboundBuffer->g2();
                inboundBuffer->offset += 3;
            } else if (mapMarker->type >= 2 && mapMarker->type <= 6) {
                if (mapMarker->type == 2) {
                    mapMarker->targetXFine = 64;
                    mapMarker->targetYFine = 64;
                }
                if (mapMarker->type == 3) {
                    mapMarker->targetXFine = 0;
                    mapMarker->targetYFine = 64;
                }
                if (mapMarker->type == 4) {
                    mapMarker->targetXFine = 128;
                    mapMarker->targetYFine = 64;
                }
                if (mapMarker->type == 5) {
                    mapMarker->targetXFine = 64;
                    mapMarker->targetYFine = 0;
                }
                if (mapMarker->type == 6) {
                    mapMarker->targetXFine = 64;
                    mapMarker->targetYFine = 128;
                }
                mapMarker->type = 2;
                mapMarker->targetX = inboundBuffer->g2();
                mapMarker->targetY = inboundBuffer->g2();
                mapMarker->targetHeight = inboundBuffer->g1();
            }
            mapMarker->playerModelId = inboundBuffer->g2();
            if (mapMarker->playerModelId == 65535) {
                mapMarker->playerModelId = -1;
            }
            MiniMap::hintMapMarkers[slot] = mapMarker;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_IGNORELIST) {
        IgnoreList::size = length / 8;
        for (int i = 0; i < IgnoreList::size; i++) {
            IgnoreList::encodedUsernames[i] = inboundBuffer->g8();
            IgnoreList::usernames[i] = Base37::decode37(IgnoreList::encodedUsernames[i]);
        }
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::NPC_INFO) {
        readNpcPacket();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETPOSITION) {
        int tracknum = inboundBuffer->g2add();
        int ptr = inboundBuffer->ig4();
        int x = inboundBuffer->g2b();
        int y = inboundBuffer->g2badd();
        setVerifyId(tracknum);
        DelayedStateChange::setComponentPositionServer(x, ptr, y);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::LOC_ANIM_SPECIFIC) {
        int slot = inboundBuffer->g1sub();
        int type = slot >> 2;
        int rotation = slot & 0x3;
        int type2 = Loc::LAYERS[type];
        int seqId = inboundBuffer->g2();
        int pos = inboundBuffer->g4();
        if (seqId == 65535) {
            seqId = -1;
        }
        int y = pos & 0x3FFF;
        int x = (pos >> 14) & 0x3FFF;
        x -= Camera::originX;
        y -= Camera::originY;
        int plane = (pos >> 28) & 0x3;
        SceneGraph::addLoc(plane, rotation, type, y, type2, x, seqId);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_PRIVATE) {
        int64_t name37 = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int rights = inboundBuffer->g1();
        bool ignored = false;
        int64_t messageId = bot + ((int64_t)top << 32);
        int ix = 0;
        while (true) {
            if (ix >= 100) {
                if (rights <= 1) {
                    if ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat) {
                        ignored = true;
                    } else {
                        for (ix = 0; ix < IgnoreList::size; ix++) {
                            if (name37 == IgnoreList::encodedUsernames[ix]) {
                                ignored = true;
                                goto check_break3;
                            }
                        }
                    }
                }
                break;
            }
            if (messageId == Chat::recentMessages[ix]) {
                ignored = true;
                break;
            }
            ix++;
        }
        check_break3:;
        if (!ignored && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            jvm::Ref<JagString> message = Font::escape(formatChatMessage(inboundBuffer)->encodeMessage());
            if ((rights == 2) || (rights == 3)) {
                Chat::add(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG1, Base37::decode37(name37)->toTitleCase()}), 7, message);
            } else if (rights == 1) {
                Chat::add(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG0, Base37::decode37(name37)->toTitleCase()}), 7, message);
            } else {
                Chat::add(Base37::decode37(name37)->toTitleCase(), 3, message);
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_CLANCHANNEL) {
        int64_t name37 = inboundBuffer->g8();
        inboundBuffer->g1b();
        int64_t chat37 = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int64_t messageId = ((int64_t)top << 32) + bot;
        int rights = inboundBuffer->g1();
        bool ignored = false;
        int ix = 0;
        while (true) {
            if (ix >= 100) {
                if (rights <= 1) {
                    if ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat) {
                        ignored = true;
                    } else {
                        for (ix = 0; ix < IgnoreList::size; ix++) {
                            if (IgnoreList::encodedUsernames[ix] == name37) {
                                ignored = true;
                                goto check_break4;
                            }
                        }
                    }
                }
                break;
            }
            if (Chat::recentMessages[ix] == messageId) {
                ignored = true;
                break;
            }
            ix++;
        }
        check_break4:;
        if (!ignored && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            jvm::Ref<JagString> message = Font::escape(formatChatMessage(inboundBuffer)->encodeMessage());
            if ((rights == 2) || (rights == 3)) {
                [&]() { jvm::Ref<JagString> seq8 = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG1, Base37::decode37(name37)->toTitleCase()}); Chat::addClanChannelMessage(message, seq8, Base37::decode37(chat37)->toTitleCase()); }();
            } else if (rights == 1) {
                [&]() { jvm::Ref<JagString> seq9 = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{IMG0, Base37::decode37(name37)->toTitleCase()}); Chat::addClanChannelMessage(message, seq9, Base37::decode37(chat37)->toTitleCase()); }();
            } else {
                [&]() { jvm::Ref<JagString> seq10 = Base37::decode37(name37)->toTitleCase(); Chat::addClanChannelMessage(message, seq10, Base37::decode37(chat37)->toTitleCase()); }();
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::REBUILD_REGION) {
        readRebuildPacket(true);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SYNTH_SOUND) {
        int trackId = inboundBuffer->g2();
        int volume = inboundBuffer->g1();
        if (trackId == 65535) {
            trackId = -1;
        }
        int delay = inboundBuffer->g2();
        SoundPlayer::play(volume, trackId, delay);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETPLAYERHEAD) {
        int tracknum = inboundBuffer->ig2add();
        int id = inboundBuffer->img4();
        setVerifyId(tracknum);
        int set = 0;
        if (PlayerList::self->appearance != nullptr) {
            set = PlayerList::self->appearance->getAppearanceHash();
        }
        DelayedStateChange::updateComponentModel(-1, 3, id, set);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETTEXT1) {
        int id = inboundBuffer->mg4();
        jvm::Ref<JagString> text = inboundBuffer->gjstr();
        int tracknum = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::setComponentTextServer(text, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::VARBIT_LARGE) {
        int value = inboundBuffer->ig4();
        int id = inboundBuffer->ig2add();
        VarpDomain::setVarbit(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_INV_PARTIAL) {
        int componentHash = inboundBuffer->g4();
        int containerId = inboundBuffer->g2();
        if (componentHash < -70000) {
            containerId += 32768;
        }
        jvm::Ref<Component> component;
        if (componentHash < 0) {
            component = nullptr;
        } else {
            component = InterfaceList::getComponent(componentHash);
        }
        while (inboundBuffer->offset < length) {
            int slot = inboundBuffer->gsmarts();
            int amount = inboundBuffer->g2();
            int id = 0;
            if (amount != 0) {
                id = inboundBuffer->g1();
                if (id == 255) {
                    id = inboundBuffer->g4();
                }
            }
            if (component != nullptr && slot >= 0 && component->objTypes.length() > slot) {
                component->objTypes[slot] = amount;
                component->objCounts[slot] = id;
            }
            Inv::updateContainer(amount - 1, slot, id, containerId);
        }
        if (component != nullptr) {
            InterfaceList::redraw(component);
        }
        InterfaceList::redrawActiveInterfaces();
        Inv::updatedInventories[Inv::updatedInventoriesWriterIndex++ & 0x1F] = containerId & 0x7FFF;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_RESET) {
        int tracknum = inboundBuffer->g2();
        setVerifyId(tracknum);
        Camera::resetCameraEffects();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::LOGOUT) {
        LoginManager::processLogout();
        opcode = -1;
        return false;
    } else if (opcode == ServerProt::GRAND_EXCHANGE_OFFERS) {
        int offer = inboundBuffer->g1();
        if (inboundBuffer->g1() == 0) {
            StockMarketManager::offers[offer] = jvm::jnew<StockMarketOffer>();
        } else {
            inboundBuffer->offset--;
            StockMarketManager::offers[offer] = jvm::jnew<StockMarketOffer>(jvm::Ref<Buffer>(inboundBuffer));
        }
        opcode = -1;
        StockMarketManager::transmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (opcode == ServerProt::IF_SETNPCHEAD) {
        int npcId = inboundBuffer->g2add();
        int id = inboundBuffer->ig4();
        if (npcId == 65535) {
            npcId = -1;
        }
        int tracknum = inboundBuffer->ig2();
        setVerifyId(tracknum);
        DelayedStateChange::updateComponentModel(-1, 2, id, npcId);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::REBUILD_NORMAL) {
        readRebuildPacket(false);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_INTERFACE_SETTINGS) {
        int tracknum = inboundBuffer->ig2();
        int end = inboundBuffer->ig2();
        if (end == 65535) {
            end = -1;
        }
        int pointer = inboundBuffer->g4();
        int start = inboundBuffer->g2add();
        int accessMask = inboundBuffer->img4();
        if (start == 65535) {
            start = -1;
        }
        setVerifyId(tracknum);
        for (int slot = start; slot <= end; slot++) {
            int64_t key = ((int64_t)pointer << 32) + ((int64_t)slot);
            jvm::Ref<ServerActiveProperties> properties = jvm::jcast<ServerActiveProperties>(InterfaceList::properties->get(key));
            jvm::Ref<ServerActiveProperties> target;
            if (properties != nullptr) {
                target = jvm::jnew<ServerActiveProperties>(accessMask, properties->targetParam);
                properties->unlink();
            } else if (slot == -1) {
                target = jvm::jnew<ServerActiveProperties>(accessMask, InterfaceList::getComponent(pointer)->properties->targetParam);
            } else {
                target = jvm::jnew<ServerActiveProperties>(accessMask, -1);
            }
            InterfaceList::properties->put(target, key);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::FRIENDLIST_LOADED) {
        FriendsList::state = inboundBuffer->g1();
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_CLAN) {
        int64_t name37 = inboundBuffer->g8();
        int worldId = inboundBuffer->g2();
        int8_t rights = inboundBuffer->g1b();
        bool ignored = (INT64_MIN & name37) != INT64_C(0);
        if (ignored) {
            if (ClanChat::size == 0) {
                opcode = -1;
                return true;
            }
            name37 &= INT64_C(9223372036854775807);
            int i = 0;
            for (i = 0; ClanChat::size > i && ((name37 != ClanChat::members[i]->key) || (worldId != ClanChat::members[i]->world)); i++) {
            }
            if (i < ClanChat::size) {
                while (ClanChat::size - 1 > i) {
                    ClanChat::members[i] = ClanChat::members[i + 1];
                    i++;
                }
                ClanChat::size--;
                ClanChat::members[ClanChat::size] = nullptr;
            }
        } else {
            jvm::Ref<JagString> worldName = inboundBuffer->gjstr();
            jvm::Ref<ClanMember> member = jvm::jnew<ClanMember>();
            member->key = name37;
            member->username = Base37::decode37(member->key);
            member->rank = rights;
            member->worldName = worldName;
            member->world = worldId;
            int n = 0;
            for (n = ClanChat::size - 1; n >= 0; n--) {
                int m = ClanChat::members[n]->username->compareTo(member->username);
                if (m == 0) {
                    ClanChat::members[n]->world = worldId;
                    ClanChat::members[n]->rank = rights;
                    ClanChat::members[n]->worldName = worldName;
                    if (name37 == Player::name37) {
                        ClanChat::rank = rights;
                    }
                    ClanChat::transmitAt = InterfaceList::transmitTimer;
                    opcode = -1;
                    return true;
                }
                if (m < 0) {
                    break;
                }
            }
            if (ClanChat::members.length() <= ClanChat::size) {
                opcode = -1;
                return true;
            }
            for (int i = ClanChat::size - 1; i > n; i--) {
                ClanChat::members[i + 1] = ClanChat::members[i];
            }
            if (ClanChat::size == 0) {
                ClanChat::members = jvm::JArray<jvm::Ref<ClanMember> >(100);
            }
            ClanChat::members[n + 1] = member;
            if (Player::name37 == name37) {
                ClanChat::rank = rights;
            }
            ClanChat::size++;
        }
        opcode = -1;
        ClanChat::transmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (opcode == ServerProt::IF_SETOBJECT) {
        int slot = inboundBuffer->g4();
        int id = inboundBuffer->mg4();
        int itemId = inboundBuffer->ig2add();
        if (itemId == 65535) {
            itemId = -1;
        }
        int tracknum = inboundBuffer->ig2();
        setVerifyId(tracknum);
        jvm::Ref<Component> component = InterfaceList::getComponent(id);
        jvm::Ref<ObjType> objType;
        if (component->if3) {
            DelayedStateChange::setComponentObjServer(id, slot, itemId);
            objType = ObjTypeList::get(itemId);
            DelayedStateChange::updateView(objType->zoom2d, id, objType->yAngle2D, objType->xAngle2D);
            DelayedStateChange::setComponentModelOffsetServer(id, objType->zAngle2D, objType->yOffset2D, objType->xOffset2D);
        } else if (itemId == -1) {
            component->modelType = 0;
            opcode = -1;
            return true;
        } else {
            objType = ObjTypeList::get(itemId);
            component->modelXAngle = objType->xAngle2D;
            component->modelZoom = jvm::idiv(objType->zoom2d * 100, slot);
            component->modelType = 4;
            component->modelId = itemId;
            component->modelYAngle = objType->yAngle2D;
            InterfaceList::redraw(component);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_INV_FULL) {
        int componentHash = inboundBuffer->g4();
        int containerId = inboundBuffer->g2();
        if (componentHash < -70000) {
            containerId += 32768;
        }
        jvm::Ref<Component> component;
        if (componentHash >= 0) {
            component = InterfaceList::getComponent(componentHash);
        } else {
            component = nullptr;
        }
        if (component != nullptr) {
            for (int i = 0; i < component->objTypes.length(); i++) {
                component->objTypes[i] = 0;
                component->objCounts[i] = 0;
            }
        }
        Inv::clearContainer(containerId);
        int total = inboundBuffer->g2();
        for (int slot = 0; slot < total; slot++) {
            int amount = inboundBuffer->g1sub();
            if (amount == 255) {
                amount = inboundBuffer->g4();
            }
            int itemId = inboundBuffer->g2();
            if (component != nullptr && slot < component->objTypes.length()) {
                component->objTypes[slot] = itemId;
                component->objCounts[slot] = amount;
            }
            Inv::updateContainer(itemId - 1, slot, amount, containerId);
        }
        if (component != nullptr) {
            InterfaceList::redraw(component);
        }
        InterfaceList::redrawActiveInterfaces();
        Inv::updatedInventories[Inv::updatedInventoriesWriterIndex++ & 0x1F] = containerId & 0x7FFF;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_SETTINGS_STRING) {
        saveSettingsCookie(inboundBuffer->gjstr());
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_ZONE_PARTIAL_FOLLOWS) {
        SceneGraph::currentChunkX = inboundBuffer->g1neg();
        SceneGraph::currentChunkY = inboundBuffer->g1();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MIDI_SONG) {
        int id = inboundBuffer->ig2add();
        if (id == 65535) {
            id = -1;
        }
        MusicPlayer::playSong(id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MIDI_JINGLE) {
        int volume = inboundBuffer->ig3();
        int id = inboundBuffer->ig2();
        if (id == 65535) {
            id = -1;
        }
        MusicPlayer::playJingle(volume, id);
        opcode = -1;
        return true;
    } else {
        TracingException::report(jvm::String("T1 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length), nullptr);
        LoginManager::processLogout();
        return true;
    }
}

bool Protocol::readPacket() {
    try {
        return readPacketInternal();
    } catch (const jvm::IOException& ex) {
        jvm::printStackTrace(ex);
        handleConnectionLost();
        return true;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        jvm::String errorMsg = jvm::String("T2 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length) + jvm::String(",") + jvm::str((Camera::originX + PlayerList::self->movementQueueX[0])) + jvm::String(",") + jvm::str((PlayerList::self->movementQueueY[0] + Camera::originY)) + jvm::String(" - ");
        for (int i = 0; i < length && i < 50; i++) {
            errorMsg = errorMsg + jvm::str(inboundBuffer->data[i]) + jvm::String(",");
        }
        TracingException::report(errorMsg, ex);
        LoginManager::processLogout();
        return true;
    }
}

void Protocol::loop() {
    if (logoutOnDisconnectTimer > 0) {
        logoutOnDisconnectTimer--;
    }
    if (Player::rebootTimer > 1) {
        Player::rebootTimer--;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
    }
    if (LoginManager::pingFailed) {
        LoginManager::pingFailed = false;
        handleConnectionLost();
        return;
    }
    for (int i = 0; i < 100 && Protocol::readPacket(); i++) {
    }
    if (client::gameState != 30) {
        return;
    }
    ReflectionCheck::loop(outboundBuffer);
    jvm::Ref<jvm::JObject> mouseRecorder = MouseRecorder::instance->lock;
    int offset = 0;
    int type = 0;
    int i = 0;
    int y = 0;
    int x = 0;
    int dx = 0;
    int dy = 0;
    {
        JSYNCHRONIZED(jvm::monitorOf(mouseRecorder));
        if (!MouseRecorder::enabled) {
            MouseRecorder::instance->samples = 0;
        } else if ((Mouse::clickButton != 0) || (MouseRecorder::instance->samples >= 40)) {
            outboundBuffer->p1isaac(ClientProt::EVENT_MOUSE_MOVE);
            type = 0;
            outboundBuffer->p1(0);
            offset = outboundBuffer->offset;
            for (i = 0; MouseRecorder::instance->samples > i && Protocol::outboundBuffer->offset - offset < 240; i++) {
                type++;
                y = MouseRecorder::instance->y[i];
                x = MouseRecorder::instance->x[i];
                if (y < 0) {
                    y = 0;
                } else if (y > 65534) {
                    y = 65534;
                }
                if (x < 0) {
                    x = 0;
                } else if (x > 65534) {
                    x = 65534;
                }
                bool outsideWindow = false;
                if (MouseRecorder::instance->y[i] == -1 && MouseRecorder::instance->x[i] == -1) {
                    outsideWindow = true;
                    y = -1;
                    x = -1;
                }
                if ((MouseRecorder::mouseRecorderPrevX != x) || (y != MouseRecorder::mouseRecorderPrevY)) {
                    dx = x - MouseRecorder::mouseRecorderPrevX;
                    MouseRecorder::mouseRecorderPrevX = x;
                    dy = y - MouseRecorder::mouseRecorderPrevY;
                    MouseRecorder::mouseRecorderPrevY = y;
                    if (mouseIdleSamples < 8 && dx >= -32 && dx <= 31 && dy >= -32 && dy <= 31) {
                        dy += 32;
                        dx += 32;
                        outboundBuffer->p2(dy + (mouseIdleSamples << 12) + (dx << 6));
                        mouseIdleSamples = 0;
                    } else if (mouseIdleSamples < 32 && dx >= -128 && dx <= 127 && dy >= -128 && dy <= 127) {
                        outboundBuffer->p1(mouseIdleSamples + 128);
                        dy += 128;
                        dx += 128;
                        outboundBuffer->p2((dx << 8) + dy);
                        mouseIdleSamples = 0;
                    } else if (mouseIdleSamples < 32) {
                        outboundBuffer->p1(mouseIdleSamples + 192);
                        if (outsideWindow) {
                            outboundBuffer->p4(INT32_MIN);
                        } else {
                            outboundBuffer->p4(x | (y << 16));
                        }
                        mouseIdleSamples = 0;
                    } else {
                        outboundBuffer->p2(mouseIdleSamples + 57344);
                        if (outsideWindow) {
                            outboundBuffer->p4(INT32_MIN);
                        } else {
                            outboundBuffer->p4(x | (y << 16));
                        }
                        mouseIdleSamples = 0;
                    }
                } else if (mouseIdleSamples < 2047) {
                    mouseIdleSamples++;
                }
            }
            outboundBuffer->psize1(outboundBuffer->offset - offset);
            if (MouseRecorder::instance->samples > type) {
                MouseRecorder::instance->samples -= type;
                for (i = 0; i < MouseRecorder::instance->samples; i++) {
                    MouseRecorder::instance->x[i] = MouseRecorder::instance->x[type + i];
                    MouseRecorder::instance->y[i] = MouseRecorder::instance->y[type + i];
                }
            } else {
                MouseRecorder::instance->samples = 0;
            }
        }
    }
    if (Mouse::clickButton != 0) {
        int64_t loops = (Mouse::clickTime - Mouse::prevClickTime) / INT64_C(50);
        type = Mouse::clickY;
        if (type < 0) {
            type = 0;
        } else if (type > 65535) {
            type = 65535;
        }
        if (loops > INT64_C(32767)) {
            loops = INT64_C(32767);
        }
        i = Mouse::clickX;
        Mouse::prevClickTime = Mouse::clickTime;
        int8_t button = (int8_t)0;
        if (i < 0) {
            i = 0;
        } else if (i > 65535) {
            i = 65535;
        }
        x = (int)loops;
        if (Mouse::clickButton == 2) {
            button = (int8_t)1;
        }
        outboundBuffer->p1isaac(ClientProt::EVENT_MOUSE_CLICK);
        outboundBuffer->ip2add((button << 15) | x);
        outboundBuffer->mp4(i | (type << 16));
    }
    if (cameraSendCooldown > 0) {
        cameraSendCooldown--;
    }
    if (Preferences::keyboardCameraEnabled) {
        for (i = 0; i < InterfaceList::keyQueueSize; i++) {
            offset = InterfaceList::keyCodes[i];
            if ((offset == 98) || (offset == 99) || (offset == 96) || (offset == 97)) {
                cameraPositionChanged = true;
                break;
            }
        }
    } else if (Keyboard::pressedKeys[Keyboard::KEY_LEFT] || Keyboard::pressedKeys[Keyboard::KEY_RIGHT] || Keyboard::pressedKeys[Keyboard::KEY_UP] || Keyboard::pressedKeys[Keyboard::KEY_DOWN]) {
        cameraPositionChanged = true;
    }
    if (cameraPositionChanged && Protocol::cameraSendCooldown <= 0) {
        cameraSendCooldown = 20;
        cameraPositionChanged = false;
        outboundBuffer->p1isaac(ClientProt::EVENT_CAMERA_POSITION);
        outboundBuffer->p2add(jvm::d2i(Camera::pitchTarget));
        outboundBuffer->ip2(jvm::d2i(Camera::yawTarget));
    }
    if (GameShell::focus && !prevFocus) {
        prevFocus = true;
        outboundBuffer->p1isaac(ClientProt::EVENT_APPLET_FOCUS);
        outboundBuffer->p1(1);
    }
    if (!GameShell::focus && Protocol::prevFocus) {
        prevFocus = false;
        outboundBuffer->p1isaac(ClientProt::EVENT_APPLET_FOCUS);
        outboundBuffer->p1(0);
    }
    if (!Preferences::sentToServer) {
        outboundBuffer->p1isaac(98);
        outboundBuffer->p4(Preferences::toInt());
        Preferences::sentToServer = true;
    }
    SceneGraph::checkPlaneChange();
    if (client::gameState != 30) {
        return;
    }
    ChangeLocRequest::loop();
    AttachLocRequest::loop();
    SoundPlayer::loop();
    LoginManager::ticksSinceLastPacket++;
    if (LoginManager::ticksSinceLastPacket > 750) {
        handleConnectionLost();
        return;
    }
    PlayerList::processAllPlayers();
    NpcList::processAllNpcs();
    OverheadChat::loop();
    if (WorldMap::component != nullptr) {
        WorldMap::updateZoomAndScroll();
    }
    for (i = VarpDomain::poll(true); i != -1; i = VarpDomain::poll(false)) {
        VarpDomain::refreshMagicVarp(i);
        VarpDomain::updatedVarps[VarpDomain::updatedVarpsWriterIndex++ & 0x1F] = i;
    }
    int modelId = 0;
    for (jvm::Ref<DelayedStateChange> change = DelayedStateChange::poll(); change != nullptr; change = DelayedStateChange::poll()) {
        type = change->getType();
        i = change->getId();
        if (type == 1) {
            VarcDomain::varcs[i] = change->intArg1;
            VarcDomain::updatedVarcs[VarcDomain::updatedVarcsWriterIndex++ & 0x1F] = i;
        } else if (type == 2) {
            VarcDomain::varcstrs[i] = change->stringArg;
            VarcDomain::updatedVarcstrs[VarcDomain::updatedVarcstrsWriterIndex++ & 0x1F] = i;
        } else {
            jvm::Ref<Component> component;
            if (type == 3) {
                component = InterfaceList::getComponent(i);
                if (!change->stringArg->strEquals(component->text)) {
                    component->text = change->stringArg;
                    InterfaceList::redraw(component);
                }
            } else if (type == 4) {
                component = InterfaceList::getComponent(i);
                x = change->intArg1;
                dx = change->intArg2;
                modelId = change->intArg3;
                if ((component->modelType != x) || (component->modelId != modelId) || (dx != component->modelFrameCycle)) {
                    component->modelId = modelId;
                    component->modelFrameCycle = dx;
                    component->modelType = x;
                    InterfaceList::redraw(component);
                }
            } else if (type == 5) {
                component = InterfaceList::getComponent(i);
                if ((component->modelSeqId != change->intArg1) || (change->intArg1 == -1)) {
                    component->seqNextFrame = 1;
                    component->seqCycle = 0;
                    component->modelSeqId = change->intArg1;
                    component->seqFrame = 0;
                    InterfaceList::redraw(component);
                }
            } else if (type == 6) {
                y = change->intArg1;
                x = (y >> 10) & 0x1F;
                dx = y & 0x1F;
                modelId = (y >> 5) & 0x1F;
                jvm::Ref<Component> comp = InterfaceList::getComponent(i);
                dy = (dx << 3) + (modelId << 11) + (x << 19);
                if (dy != comp->color) {
                    comp->color = dy;
                    InterfaceList::redraw(comp);
                }
            } else if (type == 7) {
                component = InterfaceList::getComponent(i);
                bool hidden = change->intArg1 == 1;
                if (component != nullptr && hidden != component->hidden) {
                    component->hidden = hidden;
                    InterfaceList::redraw(component);
                }
            } else if (type == 8) {
                component = InterfaceList::getComponent(i);
                if ((change->intArg1 != component->modelXAngle) || (component->modelYAngle != change->intArg3) || (change->intArg2 != component->modelZoom)) {
                    component->modelXAngle = change->intArg1;
                    component->modelZoom = change->intArg2;
                    component->modelYAngle = change->intArg3;
                    if (component->objId != -1) {
                        if (component->modelViewportWidth > 0) {
                            component->modelZoom = jvm::idiv(component->modelZoom * 32, component->modelViewportWidth);
                        } else if (component->baseWidth > 0) {
                            component->modelZoom = jvm::idiv(component->modelZoom * 32, component->baseWidth);
                        }
                    }
                    InterfaceList::redraw(component);
                }
            } else if (type == 9) {
                component = InterfaceList::getComponent(i);
                if ((change->intArg1 != component->objId) || (component->objCount != change->intArg3)) {
                    component->objId = change->intArg1;
                    component->objCount = change->intArg3;
                    InterfaceList::redraw(component);
                }
            } else if (type == 10) {
                component = InterfaceList::getComponent(i);
                if ((component->modelXOffset != change->intArg1) || (change->intArg3 != component->modelZOffset) || (component->modelYOffset != change->intArg2)) {
                    component->modelZOffset = change->intArg3;
                    component->modelYOffset = change->intArg2;
                    component->modelXOffset = change->intArg1;
                    InterfaceList::redraw(component);
                }
            } else if (type == 11) {
                component = InterfaceList::getComponent(i);
                component->x = component->baseX = change->intArg1;
                component->yMode = (int8_t)0;
                component->xMode = (int8_t)0;
                component->y = component->baseY = change->intArg3;
                InterfaceList::redraw(component);
            } else if (type == 12) {
                component = InterfaceList::getComponent(i);
                int scrollY = change->intArg1;
                if (component != nullptr && component->type == 0) {
                    if (scrollY > component->scrollMaxV - component->height) {
                        scrollY = component->scrollMaxV - component->height;
                    }
                    if (scrollY < 0) {
                        scrollY = 0;
                    }
                    if (scrollY != component->scrollY) {
                        component->scrollY = scrollY;
                        InterfaceList::redraw(component);
                    }
                }
            } else if (type == 13) {
                component = InterfaceList::getComponent(i);
                component->modelRotationSpeed = change->intArg1;
            }
        }
    }
    if (Cross::type != 0) {
        Cross::milliseconds += 20;
        if (Cross::milliseconds >= 400) {
            Cross::type = 0;
        }
    }
    sceneDelta++;
    if (MiniMenu::pressedInventoryComponent != nullptr) {
        MiniMenu::itemInteractionTick++;
        if (MiniMenu::itemInteractionTick >= 15) {
            InterfaceList::redraw(MiniMenu::pressedInventoryComponent);
            MiniMenu::pressedInventoryComponent = nullptr;
        }
    }
    jvm::Ref<Component> component;
    if (InterfaceList::clickedInventoryComponent != nullptr) {
        InterfaceList::redraw(InterfaceList::clickedInventoryComponent);
        if ((InterfaceList::clickedInventoryComponentX + 5 < Mouse::lastMouseX) || (Mouse::lastMouseX < InterfaceList::clickedInventoryComponentX - 5) || (InterfaceList::clickedInventoryComponentY + 5 < Mouse::lastMouseY) || (InterfaceList::clickedInventoryComponentY - 5 > Mouse::lastMouseY)) {
            InterfaceList::draggingClickedInventoryObject = true;
        }
        InterfaceList::clickedInventoryComponentCycle++;
        if (Mouse::pressedButton == 0) {
            if (InterfaceList::draggingClickedInventoryObject && InterfaceList::clickedInventoryComponentCycle >= 5) {
                if (InterfaceList::clickedInventoryComponent == InterfaceList::mouseOverInventoryInterface && InterfaceList::mouseOverInventoryObjectIndex != MiniMenu::clickedInventoryIndex) {
                    component = InterfaceList::clickedInventoryComponent;
                    int8_t inserting = (int8_t)0;
                    if (VarpDomain::inserting == 1 && component->clientCode == 206) {
                        inserting = (int8_t)1;
                    }
                    if (component->objTypes[MiniMenu::clickedInventoryIndex] <= 0) {
                        inserting = (int8_t)0;
                    }
                    if (InterfaceList::getServerActiveProperties(component)->isObjReplaceEnabled()) {
                        int newIndex = InterfaceList::mouseOverInventoryObjectIndex;
                        int currentIndex = MiniMenu::clickedInventoryIndex;
                        component->objTypes[currentIndex] = component->objTypes[newIndex];
                        component->objCounts[currentIndex] = component->objCounts[newIndex];
                        component->objTypes[newIndex] = -1;
                        component->objCounts[newIndex] = 0;
                    } else if (inserting == 1) {
                        int currentIndex = MiniMenu::clickedInventoryIndex;
                        int newIndex = InterfaceList::mouseOverInventoryObjectIndex;
                        while (currentIndex != newIndex) {
                            if (currentIndex > newIndex) {
                                component->swapObjs(currentIndex - 1, currentIndex);
                                currentIndex--;
                            } else {
                                component->swapObjs(currentIndex + 1, currentIndex);
                                currentIndex++;
                            }
                        }
                    } else {
                        component->swapObjs(MiniMenu::clickedInventoryIndex, InterfaceList::mouseOverInventoryObjectIndex);
                    }
                    outboundBuffer->p1isaac(231);
                    outboundBuffer->p2(InterfaceList::mouseOverInventoryObjectIndex);
                    outboundBuffer->ip4(InterfaceList::clickedInventoryComponent->id);
                    outboundBuffer->p2add(MiniMenu::clickedInventoryIndex);
                    outboundBuffer->p1sub((int)inserting);
                }
            } else if (((VarpDomain::mouseButtons == 1) || MiniMenu::isComponentOptionAction(MiniMenu::size - 1)) && MiniMenu::size > 2) {
                ScriptRunner::layoutMiniMenu();
            } else if (MiniMenu::size > 0) {
                MiniMenu::processClick();
            }
            Mouse::clickButton = 0;
            MiniMenu::itemInteractionTick = 10;
            InterfaceList::clickedInventoryComponent = nullptr;
        }
    }
    InterfaceList::dragParentFound = false;
    InterfaceList::dragTargetComponent = nullptr;
    InterfaceList::dragSourceFound = false;
    InterfaceList::keyQueueSize = 0;
    component = InterfaceList::hoveredComponent;
    InterfaceList::hoveredComponent = nullptr;
    jvm::Ref<Component> prevTooltip = tooltipComponent;
    tooltipComponent = nullptr;
    while (Keyboard::nextKey() && InterfaceList::keyQueueSize < 128) {
        InterfaceList::keyCodes[InterfaceList::keyQueueSize] = Keyboard::keyCode;
        InterfaceList::keyChars[InterfaceList::keyQueueSize] = Keyboard::keyChar;
        InterfaceList::keyQueueSize++;
    }
    WorldMap::component = nullptr;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::processSubInterface(0, 0, 0, GameShell::canvasWidth, InterfaceList::topLevelInterface, 0, GameShell::canvasHeight);
    }
    InterfaceList::transmitTimer++;
    while (true) {
        jvm::Ref<Component> priorityComponent;
        jvm::Ref<Component> prioritySource;
        jvm::Ref<HookRequest> priorityRequest;
        do {
            priorityRequest = jvm::jcast<HookRequest>(InterfaceList::highPriorityRequests->removeHead());
            if (priorityRequest == nullptr) {
                while (true) {
                    do {
                        priorityRequest = jvm::jcast<HookRequest>(InterfaceList::mediumPriorityRequests->removeHead());
                        if (priorityRequest == nullptr) {
                            while (true) {
                                do {
                                    priorityRequest = jvm::jcast<HookRequest>(InterfaceList::lowPriorityRequests->removeHead());
                                    if (priorityRequest == nullptr) {
                                        if (WorldMap::component == nullptr) {
                                            InterfaceList::worldMapDragState = 0;
                                        }
                                        if (Cs1ScriptRunner::draggedComponent != nullptr) {
                                            Cs1ScriptRunner::updateComponentDrag();
                                        }
                                        if (LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MouseWheel::wheelRotation != 0) {
                                            y = Player::plane - MouseWheel::wheelRotation;
                                            if (y < 0) {
                                                y = 0;
                                            } else if (y > 3) {
                                                y = 3;
                                            }
                                            Cheat::teleport(PlayerList::self->movementQueueX[0] + Camera::originX, PlayerList::self->movementQueueY[0] + Camera::originY, y);
                                        }
                                        if (LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT]) {
                                            if (MiniMenu::clickTileX != -1) {
                                                Cheat::teleport(Camera::originX + MiniMenu::clickTileX, Camera::originY - -MiniMenu::clickTileY, Player::plane);
                                            }
                                            viewportWalkState = 0;
                                            MiniMenu::minimapWalkState = 0;
                                        } else if (MiniMenu::minimapWalkState == 2) {
                                            if (MiniMenu::clickTileX != -1) {
                                                outboundBuffer->p1isaac(131);
                                                outboundBuffer->mp4(MiniMenu::targetInterfaceId);
                                                outboundBuffer->p2add(Camera::originX + MiniMenu::clickTileX);
                                                outboundBuffer->ip2add(MiniMenu::targetChildId);
                                                outboundBuffer->p2add(MiniMenu::clickTileY + Camera::originY);
                                                Cross::type = 1;
                                                Cross::milliseconds = 0;
                                                Cross::y = Mouse::clickY;
                                                Cross::x = Mouse::clickX;
                                            }
                                            MiniMenu::minimapWalkState = 0;
                                        } else if (viewportWalkState == 2) {
                                            if (MiniMenu::clickTileX != -1) {
                                                outboundBuffer->p1isaac(179);
                                                outboundBuffer->p2(Camera::originY + MiniMenu::clickTileY);
                                                outboundBuffer->p2(MiniMenu::clickTileX + Camera::originX);
                                                Cross::milliseconds = 0;
                                                Cross::type = 1;
                                                Cross::x = Mouse::clickX;
                                                Cross::y = Mouse::clickY;
                                            }
                                            viewportWalkState = 0;
                                        } else if (MiniMenu::clickTileX != -1 && MiniMenu::minimapWalkState == 0 && Protocol::viewportWalkState == 0) {
                                            bool pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, true, 0, MiniMenu::clickTileX, 0, 0, 0, MiniMenu::clickTileY, PlayerList::self->movementQueueX[0]);
                                            if (pathFound) {
                                                Cross::y = Mouse::clickY;
                                                Cross::milliseconds = 0;
                                                Cross::x = Mouse::clickX;
                                                Cross::type = 1;
                                            }
                                        }
                                        MiniMenu::clickTileX = -1;
                                        processDefaultAction();
                                        if (InterfaceList::hoveredComponent != component) {
                                            if (component != nullptr) {
                                                InterfaceList::redraw(component);
                                            }
                                            if (InterfaceList::hoveredComponent != nullptr) {
                                                InterfaceList::redraw(InterfaceList::hoveredComponent);
                                            }
                                        }
                                        if (prevTooltip != tooltipComponent && Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY == tooltipTimer) {
                                            if (prevTooltip != nullptr) {
                                                InterfaceList::redraw(prevTooltip);
                                            }
                                            if (tooltipComponent != nullptr) {
                                                InterfaceList::redraw(tooltipComponent);
                                            }
                                        }
                                        if (tooltipComponent == nullptr) {
                                            if (tooltipTimer > 0) {
                                                tooltipTimer--;
                                            }
                                        } else if (tooltipTimer < Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY) {
                                            tooltipTimer++;
                                            if (Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY == tooltipTimer) {
                                                InterfaceList::redraw(tooltipComponent);
                                            }
                                        }
                                        if (Camera::cameraType == 1) {
                                            Camera::updatePlayerCamera();
                                        } else if (Camera::cameraType == 2) {
                                            Camera::updateLockedCamera();
                                        } else {
                                            Camera::updateLoginScreenCamera();
                                        }
                                        for (y = 0; y < 5; y++) {
                                            int phase = cameraShakePhase[y]++;
                                        }
                                        y = Mouse::getIdleLoops();
                                        x = Keyboard::getIdleLoops();
                                        if (y > 15000 && x > 15000) {
                                            logoutOnDisconnectTimer = 250;
                                            Mouse::setIdleLoops(14500);
                                            outboundBuffer->p1isaac(245);
                                        }
                                        if (openUrlRequest != nullptr && Protocol::openUrlRequest->status == 1) {
                                            if (openUrlRequest->result != nullptr) {
                                                ScriptRunner::openUrl(ScriptRunner::url, newTab);
                                            }
                                            ScriptRunner::url = nullptr;
                                            openUrlRequest = nullptr;
                                            newTab = false;
                                        }
                                        ticksSinceWrite++;
                                        MiniMap::jitterTimer++;
                                        cameraJitterTimer++;
                                        if (cameraJitterTimer > 500) {
                                            cameraJitterTimer = 0;
                                            modelId = jvm::d2i((jvm::mathRandom() * 8.0));
                                            if ((modelId & 0x4) == 4) {
                                                Camera::yawDrift += yawDriftDelta;
                                            }
                                            if ((modelId & 0x2) == 2) {
                                                Camera::cameraOffsetY += cameraYOffsetDelta;
                                            }
                                            if ((modelId & 0x1) == 1) {
                                                Camera::cameraOffsetX += Camera::offsetXDelta;
                                            }
                                        }
                                        if (MiniMap::jitterTimer > 500) {
                                            MiniMap::jitterTimer = 0;
                                            modelId = jvm::d2i((jvm::mathRandom() * 8.0));
                                            if ((modelId & 0x1) == 1) {
                                                MiniMap::compassAngleOffset += MiniMap::angleJitterStep;
                                            }
                                            if ((modelId & 0x2) == 2) {
                                                MiniMap::zoomOffset += MiniMap::zoomJitterStep;
                                            }
                                        }
                                        if (Camera::cameraOffsetX < -50) {
                                            Camera::offsetXDelta = 2;
                                        }
                                        if (MiniMap::compassAngleOffset < -60) {
                                            MiniMap::angleJitterStep = 2;
                                        }
                                        if (MiniMap::zoomOffset < -20) {
                                            MiniMap::zoomJitterStep = 1;
                                        }
                                        if (Camera::cameraOffsetY < -55) {
                                            cameraYOffsetDelta = 2;
                                        }
                                        if (Camera::cameraOffsetY > 55) {
                                            cameraYOffsetDelta = -2;
                                        }
                                        if (Camera::yawDrift < -40) {
                                            yawDriftDelta = 1;
                                        }
                                        if (Camera::cameraOffsetX > 50) {
                                            Camera::offsetXDelta = -2;
                                        }
                                        if (Camera::yawDrift > 40) {
                                            yawDriftDelta = -1;
                                        }
                                        if (MiniMap::zoomOffset > 10) {
                                            MiniMap::zoomJitterStep = -1;
                                        }
                                        if (MiniMap::compassAngleOffset > 60) {
                                            MiniMap::angleJitterStep = -2;
                                        }
                                        if (ticksSinceWrite > 50) {
                                            outboundBuffer->p1isaac(93);
                                        }
                                        if (verifyIdChanged) {
                                            transmitVerifyId();
                                            verifyIdChanged = false;
                                        }
                                        try {
                                            if (socket != nullptr && Protocol::outboundBuffer->offset > 0) {
                                                socket->write(outboundBuffer->data, outboundBuffer->offset);
                                                ticksSinceWrite = 0;
                                                outboundBuffer->offset = 0;
                                            }
                                        } catch (const jvm::IOException&) {
                                            handleConnectionLost();
                                        }
                                        return;
                                    }
                                    prioritySource = priorityRequest->source;
                                    if (prioritySource->createdComponentId < 0) {
                                        break;
                                    }
                                    priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
                                } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (prioritySource->createdComponentId >= priorityComponent->createdComponents.length()) || (prioritySource != priorityComponent->createdComponents[prioritySource->createdComponentId]));
                                ScriptRunner::run(priorityRequest);
                            }
                        }
                        prioritySource = priorityRequest->source;
                        if (prioritySource->createdComponentId < 0) {
                            break;
                        }
                        priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
                    } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (priorityComponent->createdComponents.length() <= prioritySource->createdComponentId) || (priorityComponent->createdComponents[prioritySource->createdComponentId] != prioritySource));
                    ScriptRunner::run(priorityRequest);
                }
            }
            prioritySource = priorityRequest->source;
            if (prioritySource->createdComponentId < 0) {
                break;
            }
            priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
        } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (prioritySource->createdComponentId >= priorityComponent->createdComponents.length()) || (priorityComponent->createdComponents[prioritySource->createdComponentId] != prioritySource));
        ScriptRunner::run(priorityRequest);
    }
}

void Protocol::npcCombat() {
    for (int i = 0; i < extendedCount; i++) {
        int extendedId = extendedIds[i];
        jvm::Ref<Npc> npc = NpcList::npcs[extendedId];
        int flags = inboundBuffer->g1();
        int val1 = 0;
        int val2 = 0;
        if ((flags & 0x8) != 0) {
            flags += inboundBuffer->g1() << 8;
        }
        bool hasHitsplat = (flags & 0x40) != 0;
        if (hasHitsplat) {
            val1 = inboundBuffer->g1();
            val2 = inboundBuffer->g1neg();
            npc->addHit(val2, client::loop, val1);
            npc->hitpointsBarVisibleUntil = client::loop + 300;
            npc->hitpointsBar = inboundBuffer->g1sub();
        }
        bool hasSecondaryHitsplat = (flags & 0x2) != 0;
        if (hasSecondaryHitsplat) {
            val1 = inboundBuffer->g1neg();
            val2 = inboundBuffer->g1sub();
            npc->addHit(val2, client::loop, val1);
        }
        bool hasAnimation = (flags & 0x10) != 0;
        if (hasAnimation) {
            val1 = inboundBuffer->g2();
            val2 = inboundBuffer->g1();
            if (val1 == 65535) {
                val1 = -1;
            }
            animateNpc(val2, val1, npc);
        }
        bool hasFaceEntity = (flags & 0x4) != 0;
        if (hasFaceEntity) {
            npc->faceEntity = inboundBuffer->g2add();
            if (npc->faceEntity == 65535) {
                npc->faceEntity = -1;
            }
        }
        bool isKillingBlow = (flags & 0x80) != 0;
        if (isKillingBlow) {
            (void)0;
            val1 = inboundBuffer->g2add();
            if (val1 == 65535) {
                val1 = -1;
            }
            val2 = inboundBuffer->ig4();
            bool shouldApply = (val1 == -1) || (npc->spotAnimId == -1) || ([&]() -> bool { int seq1 = SeqTypeList::get(SpotAnimTypeList::get(val1)->seqId)->priority; return seq1 >= SeqTypeList::get(SpotAnimTypeList::get(npc->spotAnimId)->seqId)->priority; }());
            if (shouldApply) {
                npc->spotAnimId = val1;
                npc->spotAnimStart = (val2 & 0xFFFF) + client::loop;
                npc->spotAnimDelayClock = 0;
                npc->spotAnimFrame = 0;
                npc->spotAnimY = val2 >> 16;
                npc->spotAnimNextFrame = 1;
                if (npc->spotAnimStart > client::loop) {
                    npc->spotAnimFrame = -1;
                }
                if (npc->spotAnimId != -1 && npc->spotAnimStart == client::loop) {
                    int seqId = SpotAnimTypeList::get(npc->spotAnimId)->seqId;
                    if (seqId != -1) {
                        jvm::Ref<SeqType> seqType = SeqTypeList::get(seqId);
                        if (seqType->frames != nullptr) {
                            SoundPlayer::playSeqSound(npc->yFine, seqType, npc->xFine, false, 0);
                        }
                    }
                }
            }
        }
        bool hasSound = (flags & 0x1) != 0;
        if (hasSound) {
            if (npc->type->hasAreaSound()) {
                AreaSoundManager::remove(npc);
            }
            npc->setNpcType(NpcTypeList::get(inboundBuffer->ig2()));
            npc->setSize(npc->type->size);
            npc->basTypeId = npc->type->bastypeid;
            if (npc->type->hasAreaSound()) {
                AreaSoundManager::add(npc->movementQueueY[0], nullptr, 0, npc, npc->movementQueueX[0], Player::plane, nullptr);
            }
        }
        bool hasChatMessage = (flags & 0x20) != 0;
        if (hasChatMessage) {
            npc->chatMessage = inboundBuffer->gjstr();
            npc->chatLoops = 100;
        }
        if ((flags & 0x100) != 0) {
            val1 = inboundBuffer->g1neg();
            jvm::JArray<int> seqIds = jvm::JArray<int>(val1);
            jvm::JArray<int> delays = jvm::JArray<int>(val1);
            jvm::JArray<int> slotMasks = jvm::JArray<int>(val1);
            for (int i1 = 0; i1 < val1; i1++) {
                int seqId = inboundBuffer->ig2();
                if (seqId == 65535) {
                    seqId = -1;
                }
                seqIds[i1] = seqId;
                delays[i1] = inboundBuffer->g1sub();
                slotMasks[i1] = inboundBuffer->g2();
            }
            updateNpcSlotAnimations(slotMasks, npc, delays, seqIds);
        }
        bool hasFaceLocation = (flags & 0x200) != 0;
        if (hasFaceLocation) {
            npc->faceX = inboundBuffer->g2add();
            npc->faceY = inboundBuffer->g2();
        }
    }
}

void Protocol::readNpcPacket() {
    extendedCount = 0;
    removedCount = 0;
    clearAreaNPCs();
    loadAreaNPCs();
    npcCombat();
    int i = 0;
    for (i = 0; i < removedCount; i++) {
        int removedId = removedIds[i];
        if (NpcList::npcs[removedId]->lastSeenLoop != client::loop) {
            if (NpcList::npcs[removedId]->type->hasAreaSound()) {
                AreaSoundManager::remove(NpcList::npcs[removedId]);
            }
            NpcList::npcs[removedId]->setNpcType(nullptr);
            NpcList::npcs[removedId] = nullptr;
        }
    }
    if (length != inboundBuffer->offset) {
        throw jvm::RuntimeException(jvm::String("gnp1 pos:") + jvm::str(inboundBuffer->offset) + jvm::String(" psize:") + jvm::str(length));
    }
    for (i = 0; i < NpcList::size; i++) {
        if (NpcList::npcs[NpcList::ids[i]] == nullptr) {
            throw jvm::RuntimeException(jvm::String("gnp2 pos:") + jvm::str(i) + jvm::String(" size:") + jvm::str(NpcList::size));
        }
    }
}

void Protocol::clearAreaNPCs() {
    inboundBuffer->accessBits();
    int npcsInArea = inboundBuffer->gBits(8);
    int i = 0;
    if (NpcList::size > npcsInArea) {
        for (i = npcsInArea; i < NpcList::size; i++) {
            removedIds[removedCount++] = NpcList::ids[i];
        }
    }
    if (NpcList::size < npcsInArea) {
        throw jvm::RuntimeException(jvm::String("gnpov1"));
    }
    NpcList::size = 0;
    for (i = 0; i < npcsInArea; i++) {
        int id = NpcList::ids[i];
        jvm::Ref<Npc> npc = NpcList::npcs[id];
        int updated = inboundBuffer->gBits(1);
        if (updated == 0) {
            NpcList::ids[NpcList::size++] = id;
            npc->lastSeenLoop = client::loop;
        } else {
            int moveType = inboundBuffer->gBits(2);
            if (moveType == 0) {
                NpcList::ids[NpcList::size++] = id;
                npc->lastSeenLoop = client::loop;
                extendedIds[extendedCount++] = id;
            } else {
                int dir = 0;
                int hasExtended = 0;
                if (moveType == 1) {
                    NpcList::ids[NpcList::size++] = id;
                    npc->lastSeenLoop = client::loop;
                    dir = inboundBuffer->gBits(3);
                    npc->move(1, dir);
                    hasExtended = inboundBuffer->gBits(1);
                    if (hasExtended == 1) {
                        extendedIds[extendedCount++] = id;
                    }
                } else if (moveType == 2) {
                    NpcList::ids[NpcList::size++] = id;
                    npc->lastSeenLoop = client::loop;
                    if (inboundBuffer->gBits(1) == 1) {
                        dir = inboundBuffer->gBits(3);
                        npc->move(2, dir);
                        hasExtended = inboundBuffer->gBits(3);
                        npc->move(2, hasExtended);
                    } else {
                        dir = inboundBuffer->gBits(3);
                        npc->move(0, dir);
                    }
                    dir = inboundBuffer->gBits(1);
                    if (dir == 1) {
                        extendedIds[extendedCount++] = id;
                    }
                } else if (moveType == 3) {
                    removedIds[removedCount++] = id;
                }
            }
        }
    }
}

void Protocol::loadAreaNPCs() {
    while (true) {
        if (inboundBuffer->availableBits(length) >= 27) {
            int npcIndex = inboundBuffer->gBits(15);
            if (npcIndex != 32767) {
                bool isNew = false;
                if (NpcList::npcs[npcIndex] == nullptr) {
                    isNew = true;
                    NpcList::npcs[npcIndex] = jvm::jnew<Npc>();
                }
                jvm::Ref<Npc> npc = NpcList::npcs[npcIndex];
                NpcList::ids[NpcList::size++] = npcIndex;
                npc->lastSeenLoop = client::loop;
                if (npc->type != nullptr && npc->type->hasAreaSound()) {
                    AreaSoundManager::remove(npc);
                }
                int discardWalk = inboundBuffer->gBits(1);
                int angle = PathingEntity::ANGLES[inboundBuffer->gBits(3)];
                if (isNew) {
                    npc->targetAngle = npc->currentAngle = angle;
                }
                int hasExtended = inboundBuffer->gBits(1);
                if (hasExtended == 1) {
                    extendedIds[extendedCount++] = npcIndex;
                }
                int dy = inboundBuffer->gBits(5);
                npc->setNpcType(NpcTypeList::get(inboundBuffer->gBits(14)));
                if (dy > 15) {
                    dy -= 32;
                }
                int dx = inboundBuffer->gBits(5);
                if (dx > 15) {
                    dx -= 32;
                }
                npc->setSize(npc->type->size);
                npc->basTypeId = npc->type->bastypeid;
                npc->turnSpeed = npc->type->rotationspeed;
                if (npc->turnSpeed == 0) {
                    npc->currentAngle = 0;
                }
                npc->teleport(npc->getSize(), PlayerList::self->movementQueueX[0] + dx, dy + PlayerList::self->movementQueueY[0], discardWalk == 1);
                if (npc->type->hasAreaSound()) {
                    AreaSoundManager::add(npc->movementQueueY[0], nullptr, 0, npc, npc->movementQueueX[0], Player::plane, nullptr);
                }
                continue;
            }
        }
        inboundBuffer->accessBytes();
        return;
    }
}

bool Protocol::setVerifyId(int id) {
    verifyId = (id + 1) & 0xFFFF;
    verifyIdChanged = true;
    return true;
}

void Protocol::transmitVerifyId() {
    outboundBuffer->p1isaac(ClientProt::TRANSMITVAR_VERIFYID);
    outboundBuffer->p2(verifyId);
}

void Protocol::writeRandom(jvm::Ref<Buffer> buffer) {
    if (client::uid != nullptr) {
        try {
            client::uid->seek(INT64_C(0));
            client::uid->write(buffer->data, buffer->offset, 24);
        } catch (const jvm::Exception&) {
        }
    }
    buffer->offset += 24;
}

void Protocol::handleConnectionLost() {
    if (logoutOnDisconnectTimer > 0) {
        LoginManager::processLogout();
    } else {
        previousSocket = socket;
        socket = nullptr;
        client::setGameState(40);
    }
}

jvm::Ref<JagString> Protocol::formatChatMessage(jvm::Ref<Buffer> buffer) {
    return decodeHuffmanMessage(buffer);
}

jvm::Ref<JagString> Protocol::decodeHuffmanMessage(jvm::Ref<Buffer> buffer) {
    try {
        int msgLen = buffer->gsmarts();
        if (msgLen > 32767) {
            msgLen = 32767;
        }
        jvm::JArray<int8_t> decoded = jvm::JArray<int8_t>(msgLen);
        buffer->offset += WordPack::codec->decode(0, msgLen, decoded, buffer->data, buffer->offset);
        return JagString::decodeString(decoded, msgLen, 0);
    } catch (const jvm::Exception&) {
        return WordPack::CABBAGE;
    }
}

void Protocol::updateNpcSlotAnimations(jvm::JArray<int> seqIds, jvm::Ref<Npc> npc, jvm::JArray<int> delays, jvm::JArray<int> masks) {
    for (int i = 0; i < masks.length(); i++) {
        int seqId = masks[i];
        int mask = seqIds[i];
        int delay = delays[i];
        for (int slot = 0; mask != 0 && npc->slotAnimations.length() > slot; slot++) {
            if ((mask & 0x1) != 0) {
                if (seqId == -1) {
                    npc->slotAnimations[slot] = nullptr;
                } else {
                    jvm::Ref<SeqType> seq = SeqTypeList::get(seqId);
                    jvm::Ref<SlotAnimation> slotAnim = npc->slotAnimations[slot];
                    int exactMove = seq->exactmove;
                    if (slotAnim != nullptr) {
                        if (seqId == slotAnim->seqId) {
                            if (exactMove == 0) {
                                slotAnim = npc->slotAnimations[slot] = nullptr;
                            } else if (exactMove == 1) {
                                slotAnim->currentFrame = 0;
                                slotAnim->replayCount = 0;
                                slotAnim->nextFrame = 1;
                                slotAnim->delayClock = 0;
                                slotAnim->startDelay = delay;
                                SoundPlayer::playSeqSound(npc->yFine, seq, npc->xFine, false, 0);
                            } else if (exactMove == 2) {
                                slotAnim->replayCount = 0;
                            }
                        } else if (seq->priority >= SeqTypeList::get(slotAnim->seqId)->priority) {
                            slotAnim = npc->slotAnimations[slot] = nullptr;
                        }
                    }
                    if (slotAnim == nullptr) {
                        slotAnim = npc->slotAnimations[slot] = jvm::jnew<SlotAnimation>();
                        slotAnim->nextFrame = 1;
                        slotAnim->delayClock = 0;
                        slotAnim->startDelay = delay;
                        slotAnim->seqId = seqId;
                        slotAnim->replayCount = 0;
                        slotAnim->currentFrame = 0;
                        SoundPlayer::playSeqSound(npc->yFine, seq, npc->xFine, false, 0);
                    }
                }
            }
            mask = jvm::iushr(mask, 0x1);
        }
    }
}

void Protocol::animateNpc(int delay, int animationId, jvm::Ref<Npc> npc) {
    if (npc->seqId == animationId && animationId != -1) {
        jvm::Ref<SeqType> seqType = SeqTypeList::get(animationId);
        int exactMove = seqType->exactmove;
        if (exactMove == 1) {
            npc->seqNextFrame = 1;
            npc->seqFrame = 0;
            npc->seqDelayClock = 0;
            npc->seqReplayCount = 0;
            npc->seqDelay = delay;
            SoundPlayer::playSeqSound(npc->yFine, seqType, npc->xFine, false, npc->seqFrame);
        }
        if (exactMove == 2) {
            npc->seqReplayCount = 0;
        }
    } else if ((animationId == -1) || (npc->seqId == -1) || ([&]() -> bool { int seq1 = SeqTypeList::get(animationId)->priority; return seq1 >= SeqTypeList::get(npc->seqId)->priority; }())) {
        npc->seqDelayClock = 0;
        npc->seqId = animationId;
        npc->seqNextFrame = 1;
        npc->seqReplayCount = 0;
        npc->seqDelay = delay;
        npc->seqMovementSteps = npc->movementQueueSize;
        npc->seqFrame = 0;
        if (npc->seqId != -1) {
            SoundPlayer::playSeqSound(npc->yFine, SeqTypeList::get(npc->seqId), npc->xFine, false, npc->seqFrame);
        }
    }
}

void Protocol::saveSettingsCookie(jvm::Ref<JagString> value) {
    client::settings = value;
    if (GameShell::signLink->applet == nullptr) {
        return;
    }
    try {
        jvm::Ref<JagString> prefix = COOKIE_PREFIX_KEY->fromParameters(GameShell::signLink->applet);
        jvm::Ref<JagString> host = COOKIE_HOST_KEY->fromParameters(GameShell::signLink->applet);
        jvm::Ref<JagString> cookie = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{prefix, COOKIE_SETTINGS_PREFIX, value, COOKIE_PATH_DOMAIN, host});
        if (value->length() == 0) {
            cookie = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{cookie, COOKIE_EXPIRE_IMMEDIATELY});
        } else {
            cookie = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{cookie, COOKIE_EXPIRES_PREFIX, DateUtil::getDateString(MonotonicClock::currentTimeMillis() + INT64_C(94608000000)), COOKIE_MAX_AGE_PREFIX, JagString::parseLong(INT64_C(94608000))});
        }
        JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COOKIE_SET_JS, cookie, COOKIE_SUFFIX})->evalInBrowser(GameShell::signLink->applet);
    } catch (const jvm::Throwable&) {
    }
}

void Protocol::spawnGroundObject(int tileX, int tileY) {
    jvm::Ref<LinkedList> stack = SceneGraph::objStacks[Player::plane][tileY][tileX];
    if (stack == nullptr) {
        SceneGraph::removeObjStack(Player::plane, tileY, tileX);
        return;
    }
    int bestValue = -99999999;
    jvm::Ref<ObjStackNode> bestNode = nullptr;
    jvm::Ref<ObjStackNode> node;
    for (node = jvm::jcast<ObjStackNode>(stack->head()); node != nullptr; node = jvm::jcast<ObjStackNode>(stack->next())) {
        jvm::Ref<ObjType> objType = ObjTypeList::get(node->value->type);
        int value = objType->cost;
        if (objType->stackable == 1) {
            value *= node->value->amount + 1;
        }
        if (bestValue < value) {
            bestValue = value;
            bestNode = node;
        }
    }
    if (bestNode == nullptr) {
        SceneGraph::removeObjStack(Player::plane, tileY, tileX);
        return;
    }
    stack->addHead(bestNode);
    jvm::Ref<ObjStack> secondObj = nullptr;
    jvm::Ref<ObjStack> thirdObj = nullptr;
    for (node = jvm::jcast<ObjStackNode>(stack->head()); node != nullptr; node = jvm::jcast<ObjStackNode>(stack->next())) {
        jvm::Ref<ObjStack> obj = node->value;
        if (obj->type != bestNode->value->type) {
            if (secondObj == nullptr) {
                secondObj = obj;
            }
            if (obj->type != secondObj->type && thirdObj == nullptr) {
                thirdObj = obj;
            }
        }
    }
    int64_t key = (int64_t)((tileX << 7) + tileY + 1610612736);
    SceneGraph::setObjStack(Player::plane, tileY, tileX, SceneGraph::getTileHeight(Player::plane, tileY * 128 + 64, tileX * 128 + 64), bestNode->value, key, secondObj, thirdObj);
}

jvm::Ref<ComponentPointer> Protocol::openTopLevelInterface(int interfaceId, int parentComponentId, int type) {
    jvm::Ref<ComponentPointer> ptr = jvm::jnew<ComponentPointer>();
    ptr->type = type;
    ptr->interfaceId = interfaceId;
    InterfaceList::openInterfaces->put(ptr, (int64_t)parentComponentId);
    InterfaceList::resetAnimations(interfaceId);
    jvm::Ref<Component> parent = InterfaceList::getComponent(parentComponentId);
    if (parent != nullptr) {
        InterfaceList::redraw(parent);
    }
    if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
        InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
        Cs1ScriptRunner::pleaseWaitComponent = nullptr;
    }
    int menuSize = MiniMenu::size;
    int maxWidth = 0;
    for (maxWidth = 0; maxWidth < menuSize; maxWidth++) {
        if (InterfaceList::isInterfaceAction(MiniMenu::actions[maxWidth])) {
            MiniMenu::remove(maxWidth);
        }
    }
    if (MiniMenu::size == 1) {
        Cs1ScriptRunner::isMenuOpen = false;
        InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
    } else {
        InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
        maxWidth = Fonts::b12Full->getStringWidth(LocalizedText::CHOOSE_OPTION);
        for (int j = 0; j < MiniMenu::size; j++) {
            int opWidth = Fonts::b12Full->getStringWidth(MiniMenu::getOp(j));
            if (opWidth > maxWidth) {
                maxWidth = opWidth;
            }
        }
        InterfaceList::menuWidth = maxWidth + 8;
        InterfaceList::menuHeight = MiniMenu::size * 15 + (InterfaceList::useStyledMenu ? 26 : 22);
    }
    if (parent != nullptr) {
        InterfaceList::layoutComponent(parent, false);
    }
    InterfaceList::runOnLoadScripts(interfaceId);
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::runScripts(1, InterfaceList::topLevelInterface);
    }
    return ptr;
}

void Protocol::processDefaultAction() {
    if ((InterfaceList::clickedInventoryComponent != nullptr) || (Cs1ScriptRunner::draggedComponent != nullptr)) {
        return;
    }
    int button = Mouse::clickButton;
    int mouseY = 0;
    int menuW = 0;
    if (!Cs1ScriptRunner::isMenuOpen) {
        if (button == 1 && MiniMenu::size > 0) {
            int16_t action = MiniMenu::actions[MiniMenu::size - 1];
            if ((action == 25) || (action == 23) || (action == 48) || (action == 7) || (action == 13) || (action == 47) || (action == 5) || (action == 43) || (action == 35) || (action == 58) || (action == 22) || (action == 1006)) {
                mouseY = MiniMenu::intArgs1[MiniMenu::size - 1];
                menuW = MiniMenu::intArgs2[MiniMenu::size - 1];
                jvm::Ref<Component> comp = InterfaceList::getComponent(menuW);
                jvm::Ref<ServerActiveProperties> props = InterfaceList::getServerActiveProperties(comp);
                if (props->isObjSwapEnabled() || props->isObjReplaceEnabled()) {
                    InterfaceList::clickedInventoryComponentCycle = 0;
                    InterfaceList::draggingClickedInventoryObject = false;
                    if (InterfaceList::clickedInventoryComponent != nullptr) {
                        InterfaceList::redraw(InterfaceList::clickedInventoryComponent);
                    }
                    InterfaceList::clickedInventoryComponent = InterfaceList::getComponent(menuW);
                    InterfaceList::clickedInventoryComponentX = Mouse::clickX;
                    InterfaceList::clickedInventoryComponentY = Mouse::clickY;
                    InterfaceList::mouseOverInventoryObjectIndex = mouseY;
                    InterfaceList::redraw(InterfaceList::clickedInventoryComponent);
                    return;
                }
            }
        }
        if (button == 1 && ((VarpDomain::mouseButtons == 1 && MiniMenu::size > 2) || MiniMenu::isComponentOptionAction(MiniMenu::size - 1))) {
            button = 2;
        }
        if ((button == 2 && MiniMenu::size > 0) || (MiniMenu::clickProcessingState == 1)) {
            ScriptRunner::layoutMiniMenu();
        }
        if ((button == 1 && MiniMenu::size > 0) || (MiniMenu::clickProcessingState == 2)) {
            MiniMenu::processClick();
        }
        return;
    }
    int menuX = 0;
    if (button != 1) {
        mouseY = Mouse::lastMouseY;
        menuX = Mouse::lastMouseX;
        if ((menuX < InterfaceList::menuX - 10) || (menuX > InterfaceList::menuWidth + InterfaceList::menuX + 10) || (InterfaceList::menuY - 10 > mouseY) || (mouseY > InterfaceList::menuHeight + InterfaceList::menuY + 10)) {
            Cs1ScriptRunner::isMenuOpen = false;
            InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
        }
    }
    if (button != 1) {
        return;
    }
    menuX = InterfaceList::menuX;
    mouseY = InterfaceList::menuY;
    menuW = InterfaceList::menuWidth;
    int clickX = Mouse::clickX;
    int clickY = Mouse::clickY;
    int selectedIdx = -1;
    for (int idx = 0; idx < MiniMenu::size; idx++) {
        int entryY = 0;
        if (InterfaceList::useStyledMenu) {
            entryY = (MiniMenu::size - idx - 1) * 15 + mouseY + 35;
        } else {
            entryY = (MiniMenu::size - idx - 1) * 15 + mouseY + 31;
        }
        if (clickX > menuX && menuX + menuW > clickX && entryY - 13 < clickY && entryY + 3 > clickY) {
            selectedIdx = idx;
        }
    }
    if (selectedIdx != -1) {
        MiniMenu::doAction(selectedIdx);
    }
    Cs1ScriptRunner::isMenuOpen = false;
    InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
}

// static initializers, in Java's textual order
void Protocol::clinit() {
    inboundBuffer = jvm::jnew<Packet>(65536);
    chatBuffer = jvm::jnew<Buffer>(jvm::JArray<int8_t>(5000));
    outboundBuffer = jvm::jnew<Packet>(5000);
    removedIds = jvm::JArray<int>(1000);
    extendedIds = jvm::JArray<int>(2048);
    PACKET_LENGTHS = jvm::JArray<int>{-1, 0, 8, 0, 2, 0, 0, 0, 0, 12, 0, 1, 0, 3, 7, 0, 15, 6, 0, 0, 4, 7, -2, -1, 2, 0, 2, 8, 0, 0, 0, 0,
        -2, 5, 0, 0, 8, 3, 6, 0, 0, 0, -1, 0, -1, 0, 0, 6, -2, 0, 12, 0, 0, 0, -1, -2, 10, 0, 0, 0, 3, 0, -1,
        0, 0, 5, 6, 0, 0, 8, -1, -1, 0, 8, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 6, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
        0, 5, 0, 0, 0, 0, 5, 0, 0, -2, 0, 0, 0, 0, 0, 12, 2, 0, -2, -2, 20, 0, 0, 10, 0, 15, 0, -1, 0, 8, -2,
        0, 0, 0, 8, 0, 12, 0, 0, 7, 0, 0, 0, 0, 0, -1, -1, 0, 4, 5, 0, 0, 0, 6, 0, 0, 0, 0, 8, 9, 0, 0, 0, 2,
        -1, 0, -2, 0, 4, 14, 0, 0, 0, 24, 0, -2, 5, 0, 0, 0, 10, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 2,
        1, 0, 0, 2, -1, 1, 0, 0, 0, 0, 14, 0, 0, 0, 0, 10, 5, 0, 0, 0, 0, 0, -2, 0, 0, 9, 0, 0, 8, 0, 0, 0, 0,
        -2, 6, 0, 0, 0, -2, 0, 3, 0, 1, 7, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 3, 0, 0};
    ASSIST = JagString::parse(jvm::String(":assist:"));
    TRADEREQ = JagString::parse(jvm::String(":tradereq:"));
    CLAN = JagString::parse(jvm::String(":clan:"));
    DUELFRIEND = JagString::parse(jvm::String(":duelfriend:"));
    TRADE = JagString::parse(jvm::String(":trade:"));
    buildAreaChunks = jvm::newArray3D<int>(4, 13, 13);
    IMG0 = JagString::parse(jvm::String("<img=0>"));
    CHALREQ = JagString::parse(jvm::String(":chalreq:"));
    DUELSTAKE = JagString::parse(jvm::String(":duelstake:"));
    COOKIE_PREFIX_KEY = JagString::parse(jvm::String("cookieprefix"));
    COOKIE_HOST_KEY = JagString::parse(jvm::String("cookiehost"));
    COOKIE_SETTINGS_PREFIX = JagString::parse(jvm::String("settings="));
    COOKIE_PATH_DOMAIN = JagString::parse(jvm::String("; version=1; path=)4; domain="));
    COOKIE_EXPIRE_IMMEDIATELY = JagString::parse(jvm::String("; Expires=Thu)1 01)2Jan)21970 00:00:00 GMT; Max)2Age=0"));
    COOKIE_EXPIRES_PREFIX = JagString::parse(jvm::String("; Expires="));
    COOKIE_SET_JS = JagString::parse(jvm::String("document)3cookie=(R"));
    COOKIE_SUFFIX = JagString::parse(jvm::String("(R"));
    COOKIE_MAX_AGE_PREFIX = JagString::parse(jvm::String("; Max)2Age="));
    cameraShakePhase = jvm::JArray<int>(5);
    ASSISTREQ = JagString::parse(jvm::String(":assistreq:"));
    CLAN_REQUEST_SUFFIX = JagString::parse(jvm::String(":clanreq:"));
    ALLY_REQUEST_SUFFIX = JagString::parse(jvm::String(":allyreq:"));
    IMG1 = JagString::parse(jvm::String("<img=1>"));
}

} // namespace rt4
