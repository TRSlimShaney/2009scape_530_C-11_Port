// rt4/Protocol.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Protocol --------------------------------------------------------------

jvm::Ref<Packet> Protocol::inboundBuffer;
jvm::Ref<Buffer> Protocol::chatBuffer;
jvm::Ref<Packet> Protocol::outboundBuffer;
jvm::JArray<jint> Protocol::removedIds;
jvm::JArray<jint> Protocol::extendedIds;
jvm::JArray<jint> Protocol::PACKET_LENGTHS;
jvm::Ref<JagString> Protocol::ASSIST;
jvm::Ref<JagString> Protocol::TRADEREQ;
jvm::Ref<JagString> Protocol::CLAN;
jvm::Ref<JagString> Protocol::DUELFRIEND;
jvm::Ref<JagString> Protocol::TRADE;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > Protocol::buildAreaChunks;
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
jvm::JArray<jint> Protocol::cameraShakePhase;
jvm::Ref<JagString> Protocol::ASSISTREQ;
jvm::Ref<JagString> Protocol::CLAN_REQUEST_SUFFIX;
jvm::Ref<JagString> Protocol::ALLY_REQUEST_SUFFIX;
jvm::Ref<JagString> Protocol::IMG1;
jvm::Ref<BufferedSocket> Protocol::socket;
jvm::Ref<PrivilegedRequest> Protocol::socketRequest;
jint Protocol::verifyId = 0;
jint Protocol::opcode = 0;
jint Protocol::length = 0;
jint Protocol::extendedCount = 0;
jint Protocol::removedCount = 0;
jint Protocol::mouseIdleSamples = 0;
jboolean Protocol::verifyIdChanged = false;
jint Protocol::opcode4 = 0;
jint Protocol::opcode3 = 0;
jint Protocol::opcode2 = 0;
jint Protocol::cameraYOffsetDelta = 2;
jvm::Ref<Component> Protocol::tooltipComponent;
jint Protocol::cameraJitterTimer = 0;
jint Protocol::tooltipTimer = 0;
jboolean Protocol::cameraPositionChanged = true;
jint Protocol::logoutOnDisconnectTimer = 0;
jvm::Ref<BufferedSocket> Protocol::previousSocket;
jint Protocol::sceneDelta = 0;
jint Protocol::cameraSendCooldown = 0;
jint Protocol::viewportWalkState = 0;
jboolean Protocol::prevFocus = true;
jint Protocol::yawDriftDelta = 1;
jvm::Ref<PrivilegedRequest> Protocol::openUrlRequest;
jboolean Protocol::newTab;
jint Protocol::ticksSinceWrite = 0;

Protocol::Protocol() {
}

Protocol::~Protocol() {
}

// client!g.b (B)V
void Protocol::readZonePacket() {
    if (Protocol::opcode == ServerProt::LOC_DEL) {
        jint packed = Protocol::inboundBuffer->g1neg();
        jint rotation = packed & 0x3;
        jint shape = packed >> 2;
        jint layer = Loc::LAYERS[shape];
        jint coords = Protocol::inboundBuffer->g1();
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            ChangeLocRequest::push(Player::plane, tileY, rotation, tileX, -1, -1, layer, shape, 0);
        }
    } else if (Protocol::opcode == ServerProt::OBJ_REVEAL) {
        jint objId = Protocol::inboundBuffer->ig2();
        jint coords = Protocol::inboundBuffer->g1();
        jint tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint amount = Protocol::inboundBuffer->g2add();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            jvm::Ref<ObjStack> obj = jvm::jnew<ObjStack>();
            obj->amount = amount;
            obj->type = objId;
            if (SceneGraph::objStacks[Player::plane][tileX][tileY] == nullptr) {
                SceneGraph::objStacks[Player::plane][tileX][tileY] = jvm::jnew<LinkedList>();
            }
            SceneGraph::objStacks[Player::plane][tileX][tileY]->addTail(jvm::jnew<ObjStackNode>(obj));
            Protocol::spawnGroundObject(tileY, tileX);
        }
    } else if (Protocol::opcode == ServerProt::MAP_PROJANIM_3) {
        jint coords = Protocol::inboundBuffer->g1();
        jint srcX = SceneGraph::currentChunkX * 2 + ((coords >> 4) & 0xF);
        jint srcY = (coords & 0xF) + SceneGraph::currentChunkY * 2;
        jint dstX = srcX + Protocol::inboundBuffer->g1b();
        jint dstY = Protocol::inboundBuffer->g1b() + srcY;
        jint targetId = Protocol::inboundBuffer->g2b();
        jint spotAnimId = Protocol::inboundBuffer->g2();
        jint srcHeight = Protocol::inboundBuffer->g1() * 4;
        jint dstHeight = Protocol::inboundBuffer->g1() * 4;
        jint startDelay = Protocol::inboundBuffer->g2();
        jint endDelay = Protocol::inboundBuffer->g2();
        jint startAngle = Protocol::inboundBuffer->g1();
        if (startAngle == 255) {
            startAngle = -1;
        }
        jint arc = Protocol::inboundBuffer->g1();
        if (srcX >= 0 && srcY >= 0 && srcX < 208 && srcY < 208 && dstX >= 0 && dstY >= 0 && dstX < 208 && dstY < 208 && spotAnimId != 65535) {
            dstY *= 64;
            dstX = dstX * 64;
            srcY = srcY * 64;
            srcX = srcX * 64;
            jvm::Ref<ProjAnim> proj = jvm::jnew<ProjAnim>(spotAnimId, Player::plane, srcX, srcY, SceneGraph::getTileHeight(Player::plane, srcX, srcY) - srcHeight, client::loop + startDelay, endDelay + client::loop, startAngle, arc, targetId, dstHeight);
            proj->setTarget(dstY, client::loop + startDelay, -dstHeight + SceneGraph::getTileHeight(Player::plane, dstX, dstY), dstX);
            SceneGraph::projectiles->addTail(jvm::jnew<ProjAnimNode>(proj));
        }
    } else if (Protocol::opcode == ServerProt::SPOTANIM_SPECIFIC) {
        jint coords = Protocol::inboundBuffer->g1();
        jint tileX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        jint tileY = SceneGraph::currentChunkY + (coords & 0x7);
        jint spotAnimId = Protocol::inboundBuffer->g2();
        jint height = Protocol::inboundBuffer->g1();
        jint delay = Protocol::inboundBuffer->g2();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            tileX = tileX * 128 + 64;
            tileY = tileY * 128 + 64;
            jvm::Ref<SpotAnim> spotAnim = jvm::jnew<SpotAnim>(spotAnimId, Player::plane, tileX, tileY, SceneGraph::getTileHeight(Player::plane, tileX, tileY) - height, delay, client::loop);
            SceneGraph::spotanims->addTail(jvm::jnew<SpotAnimNode>(spotAnim));
        }
    } else if (Protocol::opcode == ServerProt::LOC_ADD) {
        jint packed = Protocol::inboundBuffer->g1add();
        jint shape = packed >> 2;
        jint rotation = packed & 0x3;
        jint layer = Loc::LAYERS[shape];
        jint coords = Protocol::inboundBuffer->g1();
        jint tileX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        jint tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        jint locId = Protocol::inboundBuffer->g2add();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            ChangeLocRequest::push(Player::plane, tileY, rotation, tileX, -1, locId, layer, shape, 0);
        }
    } else if (Protocol::opcode == ServerProt::LOC_ANIM) {
        jint coords = Protocol::inboundBuffer->g1sub();
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint tileY = SceneGraph::currentChunkY + (coords & 0x7);
        jint packed = Protocol::inboundBuffer->g1sub();
        jint shape = packed >> 2;
        jint rotation = packed & 0x3;
        jint layer = Loc::LAYERS[shape];
        jint seqId = Protocol::inboundBuffer->ig2();
        if (seqId == 65535) {
            seqId = -1;
        }
        SceneGraph::addLoc(Player::plane, rotation, shape, tileY, layer, tileX, seqId);
    } else if (Protocol::opcode == ServerProt::LOC_ADD_CHANGE) {
        jint packed = Protocol::inboundBuffer->g1();
        jint shape = packed >> 2;
        jint rotation = packed & 0x3;
        jint coords = Protocol::inboundBuffer->g1();
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint tileY = (coords & 0x7) + SceneGraph::currentChunkY;
        jbyte xFine = Protocol::inboundBuffer->g1badd();
        jbyte yFine = Protocol::inboundBuffer->g1badd();
        jbyte zFine = Protocol::inboundBuffer->g1bsub();
        jint locId = Protocol::inboundBuffer->g2add();
        jint seqId = Protocol::inboundBuffer->ig2();
        jbyte tileAlign = Protocol::inboundBuffer->g1b();
        jint duration = Protocol::inboundBuffer->g2();
        jint ambience = Protocol::inboundBuffer->ig2badd();
        if (!GlRenderer::enabled) {
            AttachLocRequest::push((jint)tileAlign, duration, ambience, seqId, tileY, (jint)zFine, rotation, (jint)xFine, tileX, shape, (jint)yFine, locId);
        }
    } else if (Protocol::opcode == ServerProt::OBJ_COUNT) {
        jint coords = Protocol::inboundBuffer->g1();
        jint tileY = SceneGraph::currentChunkY + (coords & 0x7);
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint objId = Protocol::inboundBuffer->g2();
        jint oldAmount = Protocol::inboundBuffer->g2();
        jint newAmount = Protocol::inboundBuffer->g2();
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
                Protocol::spawnGroundObject(tileY, tileX);
            }
        }
    } else if (Protocol::opcode == ServerProt::OBJ_ADD) {
        jint ownerId = Protocol::inboundBuffer->ig2add();
        jint coords = Protocol::inboundBuffer->g1neg();
        jint tileY = SceneGraph::currentChunkY + (coords & 0x7);
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint amount = Protocol::inboundBuffer->ig2();
        jint objId = Protocol::inboundBuffer->ig2();
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104 && PlayerList::selfId != ownerId) {
            jvm::Ref<ObjStack> obj = jvm::jnew<ObjStack>();
            obj->amount = amount;
            obj->type = objId;
            if (SceneGraph::objStacks[Player::plane][tileX][tileY] == nullptr) {
                SceneGraph::objStacks[Player::plane][tileX][tileY] = jvm::jnew<LinkedList>();
            }
            SceneGraph::objStacks[Player::plane][tileX][tileY]->addTail(jvm::jnew<ObjStackNode>(obj));
            Protocol::spawnGroundObject(tileY, tileX);
        }
    } else if (Protocol::opcode == ServerProt::MAP_PROJANIM_2) {
        jint coords = Protocol::inboundBuffer->g1();
        jint srcX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        jint srcY = (coords & 0x7) + SceneGraph::currentChunkY;
        jint dstX = srcX + Protocol::inboundBuffer->g1b();
        jint dstY = Protocol::inboundBuffer->g1b() + srcY;
        jint targetId = Protocol::inboundBuffer->g2b();
        jint spotAnimId = Protocol::inboundBuffer->g2();
        jint srcHeight = Protocol::inboundBuffer->g1() * 4;
        jint dstHeight = Protocol::inboundBuffer->g1() * 4;
        jint startDelay = Protocol::inboundBuffer->g2();
        jint endDelay = Protocol::inboundBuffer->g2();
        jint startAngle = Protocol::inboundBuffer->g1();
        jint arc = Protocol::inboundBuffer->g1();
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
    } else if (Protocol::opcode == ServerProt::MAP_PROJANIM) {
        jint coords = Protocol::inboundBuffer->g1();
        jint srcY = SceneGraph::currentChunkY * 2 + (coords & 0xF);
        jint srcX = SceneGraph::currentChunkX * 2 + ((coords >> 4) & 0xF);
        jint dstX = Protocol::inboundBuffer->g1b() + srcX;
        jint dstY = Protocol::inboundBuffer->g1b() + srcY;
        jint targetId = Protocol::inboundBuffer->g2b();
        jint srcTargetId = Protocol::inboundBuffer->g2b();
        jint spotAnimId = Protocol::inboundBuffer->g2();
        jint srcHeight = (jint)Protocol::inboundBuffer->g1b();
        jint dstHeight = Protocol::inboundBuffer->g1() * 4;
        jint startDelay = Protocol::inboundBuffer->g2();
        jint endDelay = Protocol::inboundBuffer->g2();
        jint startAngle = Protocol::inboundBuffer->g1();
        jint arc = Protocol::inboundBuffer->g1();
        if (startAngle == 255) {
            startAngle = -1;
        }
        if (srcX >= 0 && srcY >= 0 && srcX < 208 && srcY < 208 && dstX >= 0 && dstY >= 0 && dstX < 208 && dstY < 208 && spotAnimId != 65535) {
            dstX = dstX * 64;
            srcX *= 64;
            dstY *= 64;
            srcY *= 64;
            if (targetId != 0) {
                jint slotIdx = 0;
                jvm::Ref<PathingEntity> entity;
                jint entityData = 0;
                jint entityIdx = 0;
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
                        jint zOffset = basType->modelRotateTranslate[slotIdx][2];
                        jint sinAngle = MathUtils::sin[entity->currentAngle];
                        jint cosAngle = MathUtils::cos[entity->currentAngle];
                        jint rotatedX = (entityIdx * cosAngle + zOffset * sinAngle) >> 16;
                        jint rotatedZ = (cosAngle * zOffset - entityIdx * sinAngle) >> 16;
                        srcY += rotatedZ;
                        srcX += rotatedX;
                    }
                }
            }
            jvm::Ref<ProjAnim> proj = jvm::jnew<ProjAnim>(spotAnimId, Player::plane, srcX, srcY, SceneGraph::getTileHeight(Player::plane, srcX, srcY) - srcHeight, startDelay + client::loop, endDelay + client::loop, startAngle, arc, srcTargetId, dstHeight);
            proj->setTarget(dstY, startDelay + client::loop, -dstHeight + SceneGraph::getTileHeight(Player::plane, dstX, dstY), dstX);
            SceneGraph::projectiles->addTail(jvm::jnew<ProjAnimNode>(proj));
        }
    } else if (Protocol::opcode == ServerProt::SOUND_AREA) {
        jint coords = Protocol::inboundBuffer->g1();
        jint tileX = SceneGraph::currentChunkX + ((coords >> 4) & 0x7);
        jint tileY = SceneGraph::currentChunkY + (coords & 0x7);
        jint soundId = Protocol::inboundBuffer->g2();
        if (soundId == 65535) {
            soundId = -1;
        }
        jint packed = Protocol::inboundBuffer->g1();
        jint radius = (packed >> 4) & 0xF;
        jint delay = Protocol::inboundBuffer->g1();
        jint loops = packed & 0x7;
        if (tileX >= 0 && tileY >= 0 && tileX < 104 && tileY < 104) {
            jint range = radius + 1;
            if (PlayerList::self->movementQueueX[0] >= tileX - range && range + tileX >= PlayerList::self->movementQueueX[0] && PlayerList::self->movementQueueY[0] >= tileY - range && PlayerList::self->movementQueueY[0] <= range + tileY && Preferences::ambientSoundsVolume != 0 && loops > 0 && SoundPlayer::size < 50 && soundId != -1) {
                SoundPlayer::ids[SoundPlayer::size] = soundId;
                SoundPlayer::loops[SoundPlayer::size] = loops;
                SoundPlayer::delays[SoundPlayer::size] = delay;
                SoundPlayer::sounds[SoundPlayer::size] = nullptr;
                SoundPlayer::positions[SoundPlayer::size] = radius + (tileX << 16) + (tileY << 8);
                SoundPlayer::size++;
            }
        }
    } else if (Protocol::opcode == ServerProt::OBJ_DEL) {
        jint coords = Protocol::inboundBuffer->g1sub();
        jint tileY = SceneGraph::currentChunkY + (coords & 0x7);
        jint tileX = ((coords >> 4) & 0x7) + SceneGraph::currentChunkX;
        jint objId = Protocol::inboundBuffer->g2();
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
                Protocol::spawnGroundObject(tileY, tileX);
            }
        }
    }
}

// client!g.a (IZ)V
void Protocol::readRebuildPacket(jboolean dynamic) {
    SceneGraph::dynamicMapRegion = dynamic;
    jint var1 = 0;
    jint var2 = 0;
    jint var3 = 0;
    jint var4 = 0;
    jint var5 = 0;
    jint var6 = 0;
    jint var7 = 0;
    jint var8 = 0;
    jint var9 = 0;
    if (!SceneGraph::dynamicMapRegion) {
        var1 = Protocol::inboundBuffer->g2add();
        var2 = (Protocol::length - Protocol::inboundBuffer->offset) / 16;
        LoginManager::regionsXteaKeys = jvm::newArray2D<jint>(var2, 4);
        for (var3 = 0; var3 < var2; var3++) {
            for (var4 = 0; var4 < 4; var4++) {
                LoginManager::regionsXteaKeys[var3][var4] = Protocol::inboundBuffer->mg4();
            }
        }
        var3 = Protocol::inboundBuffer->g1sub();
        var4 = Protocol::inboundBuffer->g2();
        var5 = Protocol::inboundBuffer->g2add();
        var6 = Protocol::inboundBuffer->g2add();
        LoginManager::regionBitPacked = jvm::JArray<jint>(var2);
        LoginManager::mapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var2);
        LoginManager::npcSpawnsFilesBuffer = nullptr;
        LoginManager::underWaterMapFileIds = jvm::JArray<jint>(var2);
        LoginManager::locationMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var2);
        LoginManager::underWaterLocationsMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var2);
        LoginManager::npcSpawnsFileIds = nullptr;
        LoginManager::mapFileIds = jvm::JArray<jint>(var2);
        LoginManager::underWaterMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var2);
        LoginManager::locationsMapFileIds = jvm::JArray<jint>(var2);
        LoginManager::underWaterLocationsMapFileIds = jvm::JArray<jint>(var2);
        var2 = 0;
        jboolean isBlacklisted = ((var4 / 8 == 48) || (var4 / 8 == 49)) && var5 / 8 == 48;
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
    var1 = Protocol::inboundBuffer->ig2add();
    var2 = Protocol::inboundBuffer->ig2add();
    var3 = Protocol::inboundBuffer->g1sub();
    var4 = Protocol::inboundBuffer->ig2add();
    Protocol::inboundBuffer->accessBits();
    jint k = 0;
    for (var5 = 0; var5 < 4; var5++) {
        for (var6 = 0; var6 < 13; var6++) {
            for (k = 0; k < 13; k++) {
                var7 = Protocol::inboundBuffer->gBits(1);
                if (var7 == 1) {
                    Protocol::buildAreaChunks[var5][var6][k] = Protocol::inboundBuffer->gBits(26);
                } else {
                    Protocol::buildAreaChunks[var5][var6][k] = -1;
                }
            }
        }
    }
    Protocol::inboundBuffer->accessBytes();
    var5 = (Protocol::length - Protocol::inboundBuffer->offset) / 16;
    LoginManager::regionsXteaKeys = jvm::newArray2D<jint>(var5, 4);
    for (var6 = 0; var6 < var5; var6++) {
        for (k = 0; k < 4; k++) {
            LoginManager::regionsXteaKeys[var6][k] = Protocol::inboundBuffer->mg4();
        }
    }
    var6 = Protocol::inboundBuffer->g2();
    LoginManager::underWaterLocationsMapFileIds = jvm::JArray<jint>(var5);
    LoginManager::locationsMapFileIds = jvm::JArray<jint>(var5);
    LoginManager::mapFileIds = jvm::JArray<jint>(var5);
    LoginManager::underWaterLocationsMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var5);
    LoginManager::npcSpawnsFileIds = nullptr;
    LoginManager::underWaterMapFileIds = jvm::JArray<jint>(var5);
    LoginManager::locationMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var5);
    LoginManager::mapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var5);
    LoginManager::regionBitPacked = jvm::JArray<jint>(var5);
    LoginManager::npcSpawnsFilesBuffer = nullptr;
    LoginManager::underWaterMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(var5);
    var5 = 0;
    for (k = 0; k < 4; k++) {
        for (var7 = 0; var7 < 13; var7++) {
            for (var8 = 0; var8 < 13; var8++) {
                var9 = Protocol::buildAreaChunks[k][var7][var8];
                if (var9 != -1) {
                    jint cx = (var9 >> 14) & 0x3FF;
                    jint cy = (var9 >> 3) & 0x7FF;
                    jint regionId = cy / 8 + ((cx / 8) << 8);
                    jint m = 0;
                    for (m = 0; m < var5; m++) {
                        if (regionId == LoginManager::regionBitPacked[m]) {
                            regionId = -1;
                            break;
                        }
                    }
                    if (regionId != -1) {
                        LoginManager::regionBitPacked[var5] = regionId;
                        jint rcy = regionId & 0xFF;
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

// client!gk.a (IIBLclient!e;)V
void Protocol::readExtendedPlayerInfo(jint flags, jint id, jvm::Ref<Player> player) {
    jint int1 = 0;
    jint int2 = 0;
    jint savedOffset = 0;
    if ((flags & 0x80) != 0) {
        int1 = Protocol::inboundBuffer->ig2();
        int2 = Protocol::inboundBuffer->g1();
        jint chatLen = Protocol::inboundBuffer->g1();
        savedOffset = Protocol::inboundBuffer->offset;
        jboolean isQuickChat = (int1 & 0x8000) != 0;
        if (player->username != nullptr && player->appearance != nullptr) {
            jlong username37 = player->username->encode37();
            jboolean ignore = false;
            if (int2 <= 1) {
                if (!isQuickChat && ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat)) {
                    ignore = true;
                } else {
                    for (jint idx = 0; idx < IgnoreList::size; idx++) {
                        if (IgnoreList::encodedUsernames[idx] == username37) {
                            ignore = true;
                            break;
                        }
                    }
                }
            }
            if (!ignore && Player::inTutorialIsland == 0) {
                Protocol::chatBuffer->offset = 0;
                Protocol::inboundBuffer->igdata(chatLen, Protocol::chatBuffer->data);
                Protocol::chatBuffer->offset = 0;
                jint phraseId = -1;
                jvm::Ref<JagString> message;
                if (isQuickChat) {
                    jvm::Ref<QuickChatPhrase> phrase = QuickChatPhraseType::decodePhrase(Protocol::chatBuffer);
                    int1 &= 0x7FFF;
                    phraseId = phrase->id;
                    message = phrase->type->decodeMessage(Protocol::chatBuffer);
                } else {
                    message = Font::escape(Protocol::formatChatMessage(Protocol::chatBuffer)->encodeMessage());
                }
                player->chatMessage = message->trim();
                player->chatEffect = int1 & 0xFF;
                player->chatLoops = 150;
                player->chatColor = int1 >> 8;
                if (int2 == 2) {
                    Chat::add(phraseId, isQuickChat ? 17 : 1, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG1, player->getName()}));
                } else if (int2 == 1) {
                    Chat::add(phraseId, isQuickChat ? 17 : 1, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG0, player->getName()}));
                } else {
                    Chat::add(phraseId, isQuickChat ? 17 : 2, message, nullptr, player->getName());
                }
            }
        }
        Protocol::inboundBuffer->offset = savedOffset + chatLen;
    }
    if ((flags & 0x1) != 0) {
        int1 = Protocol::inboundBuffer->gsmarts();
        int2 = Protocol::inboundBuffer->g1add();
        player->addHit(int2, client::loop, int1);
        if (player == PlayerList::self) PadControls::hurt(int1);  // not in Java
        player->hitpointsBarVisibleUntil = client::loop + 300;
        player->hitpointsBar = Protocol::inboundBuffer->g1sub();
    }
    if ((flags & 0x8) != 0) {
        int1 = Protocol::inboundBuffer->g2();
        if (int1 == 65535) {
            int1 = -1;
        }
        int2 = Protocol::inboundBuffer->g1();
        Player::animate(int2, int1, player);
    }
    if ((flags & 0x4) != 0) {
        int1 = Protocol::inboundBuffer->g1add();
        jvm::JArray<jbyte> bytes = jvm::JArray<jbyte>(int1);
        jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
        Protocol::inboundBuffer->gdata(int1, bytes);
        PlayerList::appearanceCache[id] = buffer;
        player->decodeAppearance(buffer);
    }
    if ((flags & 0x2) != 0) {
        player->faceEntity = Protocol::inboundBuffer->g2add();
        if (player->faceEntity == 65535) {
            player->faceEntity = -1;
        }
    }
    if ((flags & 0x400) != 0) {
        player->forceMoveStartX = Protocol::inboundBuffer->g1neg();
        player->forceMoveStartY = Protocol::inboundBuffer->g1();
        player->forceMoveDestX = Protocol::inboundBuffer->g1add();
        player->forceMoveDestY = Protocol::inboundBuffer->g1();
        player->forceMoveCyclesToStart = Protocol::inboundBuffer->ig2() + client::loop;
        player->forceMoveCyclesToDest = Protocol::inboundBuffer->ig2() + client::loop;
        player->forceMoveDirection = Protocol::inboundBuffer->g1neg();
        player->movementQueueSize = 1;
        player->seqMovementSteps = 0;
    }
    if ((flags & 0x20) != 0) {
        player->chatMessage = Protocol::inboundBuffer->gjstr();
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
        int1 = Protocol::inboundBuffer->gsmarts();
        int2 = Protocol::inboundBuffer->g1sub();
        player->addHit(int2, client::loop, int1);
        if (player == PlayerList::self) PadControls::hurt(int1);  // not in Java
    }
    if ((flags & 0x800) != 0) {
        int1 = Protocol::inboundBuffer->g1neg();
        jvm::JArray<jint> seqIds = jvm::JArray<jint>(int1);
        jvm::JArray<jint> delays = jvm::JArray<jint>(int1);
        jvm::JArray<jint> slotMasks = jvm::JArray<jint>(int1);
        for (jint i = 0; i < int1; i++) {
            jint seqId = Protocol::inboundBuffer->ig2();
            if (seqId == 65535) {
                seqId = -1;
            }
            seqIds[i] = seqId;
            delays[i] = Protocol::inboundBuffer->g1add();
            slotMasks[i] = Protocol::inboundBuffer->g2();
        }
        Player::applySlotAnimations(delays, seqIds, player, slotMasks);
    }
    if ((flags & 0x100) != 0) {
        int1 = Protocol::inboundBuffer->ig2();
        if (int1 == 65535) {
            int1 = -1;
        }
        int2 = Protocol::inboundBuffer->mg4();
        jboolean shouldApply = (int1 == -1) || (player->spotAnimId == -1) || ([&]() -> jboolean { jint seq1 = SeqTypeList::get(SpotAnimTypeList::get(int1)->seqId)->priority; return seq1 >= SeqTypeList::get(SpotAnimTypeList::get(player->spotAnimId)->seqId)->priority; }());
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
        player->faceX = Protocol::inboundBuffer->g2();
        player->faceY = Protocol::inboundBuffer->ig2add();
    }
}

// client!fb.b (B)V
void Protocol::readPlayerInfoPacket() {
    Protocol::extendedCount = 0;
    Protocol::removedCount = 0;
    Protocol::readSelfPlayerInfo();
    Protocol::readPlayerInfo();
    Protocol::readNewPlayerInfo();
    Protocol::readExtendedPlayerInfo();
    jint i = 0;
    for (i = 0; i < Protocol::removedCount; i++) {
        jint playerId = Protocol::removedIds[i];
        if (client::loop != PlayerList::players[playerId]->lastSeenLoop) {
            if (PlayerList::players[playerId]->soundRadius > 0) {
                AreaSoundManager::remove(PlayerList::players[playerId]);
            }
            PlayerList::players[playerId] = nullptr;
        }
    }
    if (Protocol::length != Protocol::inboundBuffer->offset) {
        throw jvm::RuntimeException(jvm::String("gpp1 pos:") + jvm::str(Protocol::inboundBuffer->offset) + jvm::String(" psize:") + jvm::str(Protocol::length));
    }
    for (i = 0; i < PlayerList::size; i++) {
        if (PlayerList::players[PlayerList::ids[i]] == nullptr) {
            throw jvm::RuntimeException(jvm::String("gpp2 pos:") + jvm::str(i) + jvm::String(" size:") + jvm::str(PlayerList::size));
        }
    }
}

// client!bg.a (B)V
void Protocol::readSelfPlayerInfo() {
    Protocol::inboundBuffer->accessBits();
    jint upated = Protocol::inboundBuffer->gBits(1);
    if (upated == 0) {
        return;
    }
    jint type = Protocol::inboundBuffer->gBits(2);
    if (type == 0) {
        Protocol::extendedIds[Protocol::extendedCount++] = 2047;
        return;
    }
    jint dir = 0;
    jint hasExtended = 0;
    if (type == 1) {
        dir = Protocol::inboundBuffer->gBits(3);
        PlayerList::self->move(1, dir);
        hasExtended = Protocol::inboundBuffer->gBits(1);
        if (hasExtended == 1) {
            Protocol::extendedIds[Protocol::extendedCount++] = 2047;
        }
    } else if (type == 2) {
        if (Protocol::inboundBuffer->gBits(1) == 1) {
            dir = Protocol::inboundBuffer->gBits(3);
            PlayerList::self->move(2, dir);
            hasExtended = Protocol::inboundBuffer->gBits(3);
            PlayerList::self->move(2, hasExtended);
        } else {
            dir = Protocol::inboundBuffer->gBits(3);
            PlayerList::self->move(0, dir);
        }
        dir = Protocol::inboundBuffer->gBits(1);
        if (dir == 1) {
            Protocol::extendedIds[Protocol::extendedCount++] = 2047;
        }
    } else if (type == 3) {
        dir = Protocol::inboundBuffer->gBits(7);
        hasExtended = Protocol::inboundBuffer->gBits(1);
        Player::plane = Protocol::inboundBuffer->gBits(2);
        jint hasExt = Protocol::inboundBuffer->gBits(1);
        if (hasExt == 1) {
            Protocol::extendedIds[Protocol::extendedCount++] = 2047;
        }
        jint x = Protocol::inboundBuffer->gBits(7);
        PlayerList::self->teleport(x, hasExtended == 1, dir);
    }
}

// client!dc.b (Z)V
void Protocol::readPlayerInfo() {
    jint count = Protocol::inboundBuffer->gBits(8);
    jint i = 0;
    if (PlayerList::size > count) {
        for (i = count; i < PlayerList::size; i++) {
            Protocol::removedIds[Protocol::removedCount++] = PlayerList::ids[i];
        }
    }
    if (count > PlayerList::size) {
        throw jvm::RuntimeException(jvm::String("gppov1"));
    }
    PlayerList::size = 0;
    for (i = 0; i < count; i++) {
        jint playerId = PlayerList::ids[i];
        jvm::Ref<Player> player = PlayerList::players[playerId];
        jint updated = Protocol::inboundBuffer->gBits(1);
        if (updated == 0) {
            PlayerList::ids[PlayerList::size++] = playerId;
            player->lastSeenLoop = client::loop;
        } else {
            jint moveType = Protocol::inboundBuffer->gBits(2);
            if (moveType == 0) {
                PlayerList::ids[PlayerList::size++] = playerId;
                player->lastSeenLoop = client::loop;
                Protocol::extendedIds[Protocol::extendedCount++] = playerId;
            } else {
                jint dir = 0;
                jint hasExtended = 0;
                if (moveType == 1) {
                    PlayerList::ids[PlayerList::size++] = playerId;
                    player->lastSeenLoop = client::loop;
                    dir = Protocol::inboundBuffer->gBits(3);
                    player->move(1, dir);
                    hasExtended = Protocol::inboundBuffer->gBits(1);
                    if (hasExtended == 1) {
                        Protocol::extendedIds[Protocol::extendedCount++] = playerId;
                    }
                } else if (moveType == 2) {
                    PlayerList::ids[PlayerList::size++] = playerId;
                    player->lastSeenLoop = client::loop;
                    if (Protocol::inboundBuffer->gBits(1) == 1) {
                        dir = Protocol::inboundBuffer->gBits(3);
                        player->move(2, dir);
                        hasExtended = Protocol::inboundBuffer->gBits(3);
                        player->move(2, hasExtended);
                    } else {
                        dir = Protocol::inboundBuffer->gBits(3);
                        player->move(0, dir);
                    }
                    dir = Protocol::inboundBuffer->gBits(1);
                    if (dir == 1) {
                        Protocol::extendedIds[Protocol::extendedCount++] = playerId;
                    }
                } else if (moveType == 3) {
                    Protocol::removedIds[Protocol::removedCount++] = playerId;
                }
            }
        }
    }
}

// client!se.a (I)V
void Protocol::readNewPlayerInfo() {
    while (true) {
        if (Protocol::inboundBuffer->availableBits(Protocol::length) >= 11) {
            jint playerId = Protocol::inboundBuffer->gBits(11);
            if (playerId != 2047) {
                jboolean isNew = false;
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
                jint hasExtended = Protocol::inboundBuffer->gBits(1);
                if (hasExtended == 1) {
                    Protocol::extendedIds[Protocol::extendedCount++] = playerId;
                }
                jint dy = Protocol::inboundBuffer->gBits(5);
                jint angle = PathingEntity::ANGLES[Protocol::inboundBuffer->gBits(3)];
                if (dy > 15) {
                    dy -= 32;
                }
                if (isNew) {
                    player->targetAngle = player->currentAngle = angle;
                }
                jint discardWalk = Protocol::inboundBuffer->gBits(1);
                jint dx = Protocol::inboundBuffer->gBits(5);
                if (dx > 15) {
                    dx -= 32;
                }
                player->teleport(dy + PlayerList::self->movementQueueX[0], discardWalk == 1, PlayerList::self->movementQueueY[0] + dx);
                continue;
            }
        }
        Protocol::inboundBuffer->accessBytes();
        return;
    }
}

// client!tm.a (I)V
void Protocol::readExtendedPlayerInfo() {
    for (jint i = 0; i < Protocol::extendedCount; i++) {
        jint id = Protocol::extendedIds[i];
        jvm::Ref<Player> player = PlayerList::players[id];
        jint flags = Protocol::inboundBuffer->g1();
        if ((flags & 0x10) != 0) {
            flags += Protocol::inboundBuffer->g1() << 8;
        }
        Protocol::readExtendedPlayerInfo(flags, id, player);
    }
}

// client!ac.a (B)Z
jboolean Protocol::readPacketInternal() {
    if (Protocol::socket == nullptr) {
        return false;
    }
    jint available = Protocol::socket->available();
    if (available == 0) {
        return false;
    }
    if (Protocol::opcode == -1) {
        available--;
        Protocol::socket->read(0, 1, Protocol::inboundBuffer->data);
        Protocol::inboundBuffer->offset = 0;
        Protocol::opcode = Protocol::inboundBuffer->g1isaac();
        Protocol::length = Protocol::PACKET_LENGTHS[Protocol::opcode];
    }
    if (Protocol::length == -1) {
        if (available <= 0) {
            return false;
        }
        Protocol::socket->read(0, 1, Protocol::inboundBuffer->data);
        available--;
        Protocol::length = Protocol::inboundBuffer->data[0] & 0xFF;
    } else if (Protocol::length == -2) {
        if (available <= 1) {
            return false;
        }
        available -= 2;
        Protocol::socket->read(0, 2, Protocol::inboundBuffer->data);
        Protocol::inboundBuffer->offset = 0;
        Protocol::length = Protocol::inboundBuffer->g2();
    }
    if (Protocol::length > available) {
        return false;
    }
    Protocol::inboundBuffer->offset = 0;
    Protocol::socket->read(0, Protocol::length, Protocol::inboundBuffer->data);
    Protocol::opcode4 = Protocol::opcode3;
    Protocol::opcode3 = Protocol::opcode2;
    Protocol::opcode2 = Protocol::opcode;
    LoginManager::ticksSinceLastPacket = 0;
    if (Protocol::opcode == ServerProt::VARP_SMALL) {
        jint id = Protocol::inboundBuffer->g2add();
        jbyte value = Protocol::inboundBuffer->g1bneg();
        VarpDomain::set((jint)value, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::RUN_CS2) {
        jint tracknum = Protocol::inboundBuffer->g2();
        jvm::Ref<JagString> argTypes = Protocol::inboundBuffer->gjstr();
        jvm::JArray<jvm::Ref<jvm::JObject> > scriptArgs = jvm::JArray<jvm::Ref<jvm::JObject> >(argTypes->length() + 1);
        for (jint i = argTypes->length() - 1; i >= 0; i--) {
            if (argTypes->charAt(i) == 115) {
                scriptArgs[i + 1] = Protocol::inboundBuffer->gjstr();
            } else {
                scriptArgs[i + 1] = jvm::Ref<jvm::JObject>(jvm::boxInt(Protocol::inboundBuffer->g4()));
            }
        }
        scriptArgs[0] = jvm::Ref<jvm::JObject>(jvm::boxInt(Protocol::inboundBuffer->g4()));
        Protocol::setVerifyId(tracknum);
        jvm::Ref<HookRequest> request = jvm::jnew<HookRequest>();
        request->arguments = scriptArgs;
        ScriptRunner::run(request);
        PadKeys::script(jvm::jcast<jvm::JInteger>(scriptArgs[0])->value);  // not in Java
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MESSAGE_GAME) {
        jvm::Ref<JagString> message = Protocol::inboundBuffer->gjstr();
        if (message->endsWith(Protocol::TRADEREQ)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 4, LocalizedText::TRADEREQ);
            }
        } else if (message->endsWith(Protocol::CHALREQ)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                jvm::Ref<JagString> detail = [&]() -> jvm::Ref<JagString> { jint seq1 = message->length() - 9; return message->substring(seq1, message->indexOf(JagString::COLON) + 1); }();
                Chat::add(name, 8, detail);
            }
        } else if (message->endsWith(Protocol::ASSISTREQ)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 10, JagString::EMPTY);
            }
        } else if (message->endsWith(Protocol::CLAN)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(Protocol::CLAN), 0);
            Chat::add(JagString::EMPTY, 11, name);
        } else if (message->endsWith(Protocol::TRADE)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(Protocol::TRADE), 0);
            if (Player::inTutorialIsland == 0) {
                Chat::add(JagString::EMPTY, 12, name);
            }
        } else if (message->endsWith(Protocol::ASSIST)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(Protocol::ASSIST), 0);
            if (Player::inTutorialIsland == 0) {
                Chat::add(JagString::EMPTY, 13, name);
            }
        } else if (message->endsWith(Protocol::DUELSTAKE)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 14, JagString::EMPTY);
            }
        } else if (message->endsWith(Protocol::DUELFRIEND)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 15, JagString::EMPTY);
            }
        } else if (message->endsWith(Protocol::CLAN_REQUEST_SUFFIX)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 16, JagString::EMPTY);
            }
        } else if (message->endsWith(Protocol::ALLY_REQUEST_SUFFIX)) {
            jvm::Ref<JagString> name = message->substring(message->indexOf(JagString::COLON), 0);
            jlong name37 = name->encode37();
            jboolean ignored = false;
            for (jint i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                jvm::Ref<JagString> detail = [&]() -> jvm::Ref<JagString> { jint seq2 = message->length() - 9; return message->substring(seq2, message->indexOf(JagString::COLON) + 1); }();
                Chat::add(name, 21, detail);
            }
        } else {
            Chat::add(JagString::EMPTY, 0, message);
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETTEXT3) {
        jint id = Protocol::inboundBuffer->ig2();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jvm::Ref<JagString> value = Protocol::inboundBuffer->gjstr();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setVarcStrServer(value, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_ZONE_PARTIAL_ENCLOSED) {
        SceneGraph::currentChunkY = Protocol::inboundBuffer->g1add();
        SceneGraph::currentChunkX = Protocol::inboundBuffer->g1sub();
        while (Protocol::length > Protocol::inboundBuffer->offset) {
            Protocol::opcode = Protocol::inboundBuffer->g1();
            Protocol::readZonePacket();
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CLEAR_MINIMAP_FLAG) {
        Protocol::opcode = -1;
        LoginManager::mapFlagX = 0;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETSCROLLPOS) {
        jint id = Protocol::inboundBuffer->mg4();
        jint pos = Protocol::inboundBuffer->ig2();
        jint tracknum = Protocol::inboundBuffer->g2();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setComponentScrollServer(pos, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CLAN_QUICK_CHAT) {
        jlong name37 = Protocol::inboundBuffer->g8();
        Protocol::inboundBuffer->g1b();
        jlong clan37 = Protocol::inboundBuffer->g8();
        jint top = Protocol::inboundBuffer->g2();
        jint bot = Protocol::inboundBuffer->g3();
        jint rights = Protocol::inboundBuffer->g1();
        jint quickchatId = Protocol::inboundBuffer->g2();
        jboolean ignored = false;
        jlong messageId = ((jlong)top << 32) + bot;
        jint n = 0;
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
            jvm::Ref<JagString> message = QuickChatPhraseTypeList::get(quickchatId)->decodeMessage(Protocol::inboundBuffer);
            if ((rights == 2) || (rights == 3)) {
                [&]() { jvm::Ref<JagString> seq3 = Base37::decode37(clan37)->toTitleCase(); Chat::add(quickchatId, 20, message, seq3, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG1, Base37::decode37(name37)->toTitleCase()})); }();
            } else if (rights == 1) {
                [&]() { jvm::Ref<JagString> seq4 = Base37::decode37(clan37)->toTitleCase(); Chat::add(quickchatId, 20, message, seq4, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG0, Base37::decode37(name37)->toTitleCase()})); }();
            } else {
                [&]() { jvm::Ref<JagString> seq5 = Base37::decode37(clan37)->toTitleCase(); Chat::add(quickchatId, 20, message, seq5, Base37::decode37(name37)->toTitleCase()); }();
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::JOIN_CLAN_CHAT) {
        ClanChat::transmitAt = InterfaceList::transmitTimer;
        jlong owner37 = Protocol::inboundBuffer->g8();
        if (owner37 == INT64_C(0)) {
            ClanChat::owner = nullptr;
            Protocol::opcode = -1;
            ClanChat::name = nullptr;
            ClanChat::members = nullptr;
            ClanChat::size = 0;
            return true;
        }
        jlong name37 = Protocol::inboundBuffer->g8();
        ClanChat::name = Base37::decode37(name37);
        ClanChat::owner = Base37::decode37(owner37);
        ClanChat::minKick = Protocol::inboundBuffer->g1b();
        jint clanSize = Protocol::inboundBuffer->g1();
        if (clanSize == 255) {
            Protocol::opcode = -1;
            return true;
        }
        ClanChat::size = clanSize;
        jvm::JArray<jvm::Ref<ClanMember> > members = jvm::JArray<jvm::Ref<ClanMember> >(100);
        for (jint i = 0; i < ClanChat::size; i++) {
            members[i] = jvm::jnew<ClanMember>();
            members[i]->key = Protocol::inboundBuffer->g8();
            members[i]->username = Base37::decode37(members[i]->key);
            members[i]->world = Protocol::inboundBuffer->g2();
            members[i]->rank = Protocol::inboundBuffer->g1b();
            members[i]->worldName = Protocol::inboundBuffer->gjstr();
            if (members[i]->key == Player::name37) {
                ClanChat::rank = members[i]->rank;
            }
        }
        jint count = ClanChat::size;
        while (count > 0) {
            jboolean sorted = true;
            count--;
            for (jint i = 0; i < count; i++) {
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::LAST_LOGIN_INFO) {
        jint ip32 = Protocol::inboundBuffer->img4();
        Player::lastLogAddress = GameShell::signLink->getReverseDns(ip32);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::PLAYER_INFO) {
        Protocol::readPlayerInfoPacket();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETTEXT2) {
        jint tracknum = Protocol::inboundBuffer->g2();
        jvm::Ref<JagString> text = Protocol::inboundBuffer->gjstr();
        jint id = Protocol::inboundBuffer->ig2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setVarcStrServer(text, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CHAT_FILTER_SETTINGS) {
        Chat::publicFilter = Protocol::inboundBuffer->g1();
        Chat::privateFilter = Protocol::inboundBuffer->g1();
        Chat::tradeFilter = Protocol::inboundBuffer->g1();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SET_INTERACTION) {
        jint cursor = Protocol::inboundBuffer->ig2add();
        if (cursor == 65535) {
            cursor = -1;
        }
        jint top = Protocol::inboundBuffer->g1();
        jint optId = Protocol::inboundBuffer->g1();
        jvm::Ref<JagString> option = Protocol::inboundBuffer->gjstr();
        if (optId >= 1 && optId <= 8) {
            if (option->equalsIgnoreCase(MiniMenu::NULL_)) {
                option = nullptr;
            }
            Player::options[optId - 1] = option;
            Player::cursors[optId - 1] = cursor;
            Player::secondaryOptions[optId - 1] = top == 0;
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::VARP_LARGE) {
        jint value = Protocol::inboundBuffer->g4();
        jint id = Protocol::inboundBuffer->g2add();
        VarpDomain::set(value, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETHIDE) {
        jint parent = Protocol::inboundBuffer->g1neg();
        jint tracknum = Protocol::inboundBuffer->g2();
        jint reset = Protocol::inboundBuffer->ig4();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setComponentHiddenServer(reset, parent);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_OPENSUB) {
        jint parent = Protocol::inboundBuffer->ig2add();
        jint reset = Protocol::inboundBuffer->g1add();
        jint tracknum = Protocol::inboundBuffer->ig2add();
        Protocol::setVerifyId(tracknum);
        if (reset == 2) {
            WorldMap::reset();
        }
        InterfaceList::topLevelInterface = parent;
        InterfaceList::resetAnimations(parent);
        InterfaceList::layoutTopLevel(false);
        InterfaceList::runOnLoadScripts(InterfaceList::topLevelInterface);
        for (jint i = 0; i < 100; i++) {
            InterfaceList::rectangleDirty[i] = true;
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CLIENT_SETVARC_LARGE) {
        jint tracknum = Protocol::inboundBuffer->ig2add();
        jint value = Protocol::inboundBuffer->g4();
        jint id = Protocol::inboundBuffer->g2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::updateVarC(id, value);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MESSAGE_QUICKCHAT_PRIVATE_ECHO) {
        jlong name37 = Protocol::inboundBuffer->g8();
        jint chatId = Protocol::inboundBuffer->g2();
        jvm::Ref<JagString> message = QuickChatPhraseTypeList::get(chatId)->decodeMessage(Protocol::inboundBuffer);
        Chat::add(chatId, 19, message, nullptr, Base37::decode37(name37)->toTitleCase());
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_UID192) {
        Protocol::writeRandom(Protocol::inboundBuffer);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::RESET_CLIENT_VARCACHE) {
        VarpDomain::reset();
        InterfaceList::redrawActiveInterfaces();
        VarpDomain::updatedVarpsWriterIndex += 32;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CAM_LOOKAT) {
        jint tracknum = Protocol::inboundBuffer->g2();
        jint tx = Protocol::inboundBuffer->g1();
        jint tz = Protocol::inboundBuffer->g1();
        jint cy = Protocol::inboundBuffer->g2();
        jint step = Protocol::inboundBuffer->g1();
        jint dur = Protocol::inboundBuffer->g1();
        Protocol::setVerifyId(tracknum);
        Camera::setLockedLookAt(cy, tz, step, tx, dur);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETANIM) {
        jint id = Protocol::inboundBuffer->mg4();
        jint value = Protocol::inboundBuffer->ig2b();
        jint tracknum = Protocol::inboundBuffer->g2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setComponentAnimServer(id, value);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::WIDGETSTRUCT_SETTING) {
        jint value = Protocol::inboundBuffer->ig2add();
        jint parent = Protocol::inboundBuffer->ig4();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint end = Protocol::inboundBuffer->ig2();
        if (end == 65535) {
            end = -1;
        }
        jint start = Protocol::inboundBuffer->g2add();
        if (start == 65535) {
            start = -1;
        }
        Protocol::setVerifyId(tracknum);
        jvm::Ref<ServerActiveProperties> properties;
        for (jint slot = start; slot <= end; slot++) {
            jlong ptr = (jlong)slot + ((jlong)parent << 32);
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SPOTANIM_ENTITY) {
        jint delay = Protocol::inboundBuffer->g2();
        jint height = Protocol::inboundBuffer->ig2();
        jint target = Protocol::inboundBuffer->img4();
        jint gfxId = Protocol::inboundBuffer->ig2add();
        if (target >> 30 == 0) {
            jvm::Ref<SeqType> seq;
            if (target >> 29 != 0) {
                jint npcId = target & 0xFFFF;
                jvm::Ref<Npc> npc = NpcList::npcs[npcId];
                if (npc != nullptr) {
                    if (gfxId == 65535) {
                        gfxId = -1;
                    }
                    jboolean animated = (gfxId == -1) || (npc->spotAnimId == -1) || ([&]() -> jboolean { jint seq6 = SeqTypeList::get(SpotAnimTypeList::get(gfxId)->seqId)->priority; return seq6 >= SeqTypeList::get(SpotAnimTypeList::get(npc->spotAnimId)->seqId)->priority; }());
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
                            jint seqId = SpotAnimTypeList::get(npc->spotAnimId)->seqId;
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
                jint playerId = target & 0xFFFF;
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
                    jboolean animated = (gfxId == -1) || (player->spotAnimId == -1) || ([&]() -> jboolean { jint seq7 = SeqTypeList::get(SpotAnimTypeList::get(gfxId)->seqId)->priority; return seq7 >= SeqTypeList::get(SpotAnimTypeList::get(player->spotAnimId)->seqId)->priority; }());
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
                            jint seqId = SpotAnimTypeList::get(player->spotAnimId)->seqId;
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
            jint plane = (target >> 28) & 0x3;
            jint posX = ((target >> 14) & 0x3FFF) - Camera::originX;
            jint posY = (target & 0x3FFF) - Camera::originY;
            if (posX >= 0 && posY >= 0 && posX < 104 && posY < 104) {
                posY = posY * 128 + 64;
                posX = posX * 128 + 64;
                jvm::Ref<SpotAnim> spotAnim = jvm::jnew<SpotAnim>(gfxId, plane, posX, posY, SceneGraph::getTileHeight(plane, posX, posY) - height, delay, client::loop);
                SceneGraph::spotanims->addTail(jvm::jnew<SpotAnimNode>(spotAnim));
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::INTERFACE_ANIMATE_ROTATE) {
        jint ptr = Protocol::inboundBuffer->mg4();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint pitchStep = Protocol::inboundBuffer->g2();
        jint yawStep = Protocol::inboundBuffer->g2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setComponentModelRotationSpeedServer(yawStep + (pitchStep << 16), ptr);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_STAT) {
        InterfaceList::redrawActiveInterfaces();
        jint level = Protocol::inboundBuffer->g1add();
        jint xp = Protocol::inboundBuffer->img4();
        jint skill = Protocol::inboundBuffer->g1();
        PlayerSkillXpTable::experience[skill] = xp;
        PlayerSkillXpTable::boostedLevels[skill] = level;
        PlayerSkillXpTable::baseLevels[skill] = 1;
        for (jint i = 0; i < 98; i++) {
            if (PlayerSkillXpTable::xpLevelLookup[i] <= xp) {
                PlayerSkillXpTable::baseLevels[skill] = i + 2;
            }
        }
        (void)0;
        PlayerSkillXpTable::updatedStats[PlayerSkillXpTable::updatedStatsWriterIndex++ & 0x1F] = skill;
        Protocol::opcode = -1;
        return true;
    } else if ((Protocol::opcode == ServerProt::MAP_PROJANIM) || (Protocol::opcode == ServerProt::MAP_PROJANIM_3) || (Protocol::opcode == ServerProt::SOUND_AREA) || (Protocol::opcode == ServerProt::OBJ_COUNT) || (Protocol::opcode == ServerProt::LOC_ADD_CHANGE) || (Protocol::opcode == ServerProt::OBJ_ADD) || (Protocol::opcode == ServerProt::SPOTANIM_SPECIFIC) || (Protocol::opcode == ServerProt::MAP_PROJANIM_2) || (Protocol::opcode == ServerProt::OBJ_DEL) || (Protocol::opcode == ServerProt::OBJ_REVEAL) || (Protocol::opcode == ServerProt::LOC_ANIM) || (Protocol::opcode == ServerProt::LOC_DEL) || (Protocol::opcode == ServerProt::LOC_ADD)) {
        Protocol::readZonePacket();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_CLOSESUB) {
        jint tracknum = Protocol::inboundBuffer->g2();
        jint id = Protocol::inboundBuffer->g4();
        Protocol::setVerifyId(tracknum);
        jvm::Ref<ComponentPointer> pointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)id));
        if (pointer != nullptr) {
            InterfaceList::closeInterface(true, pointer);
        }
        if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
            InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
            Cs1ScriptRunner::pleaseWaitComponent = nullptr;
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CAM_FORCEANGLE) {
        jint yaw = Protocol::inboundBuffer->ig2();
        jint tracknum = Protocol::inboundBuffer->g2();
        jint pitch = Protocol::inboundBuffer->g2();
        Protocol::setVerifyId(tracknum);
        Camera::yawTarget = (jdouble)yaw;
        Camera::pitchTarget = (jdouble)pitch;
        if (Camera::cameraType == 2) {
            Camera::cameraPitch = jvm::d2i(Camera::pitchTarget);
            Camera::cameraYaw = jvm::d2i(Camera::yawTarget);
        }
        Camera::clampCameraAngle();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETANGLE) {
        jint pitch = Protocol::inboundBuffer->g2();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint scale = Protocol::inboundBuffer->ig2add();
        jint yaw = Protocol::inboundBuffer->ig2add();
        jint ptr = Protocol::inboundBuffer->g4();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::updateView(scale, ptr, yaw, pitch);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_ZONE_FULL_FOLLOWS) {
        SceneGraph::currentChunkX = Protocol::inboundBuffer->g1();
        SceneGraph::currentChunkY = Protocol::inboundBuffer->g1neg();
        for (jint x = SceneGraph::currentChunkX; x < SceneGraph::currentChunkX + 8; x++) {
            for (jint y = SceneGraph::currentChunkY; y < SceneGraph::currentChunkY + 8; y++) {
                if (SceneGraph::objStacks[Player::plane][x][y] != nullptr) {
                    SceneGraph::objStacks[Player::plane][x][y] = nullptr;
                    Protocol::spawnGroundObject(y, x);
                }
            }
        }
        for (jvm::Ref<ChangeLocRequest> loc = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->head()); loc != nullptr; loc = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->next())) {
            if (loc->x >= SceneGraph::currentChunkX && SceneGraph::currentChunkX + 8 > loc->x && loc->y >= SceneGraph::currentChunkY && loc->y < SceneGraph::currentChunkY + 8 && loc->level == Player::plane) {
                loc->resetLoops = 0;
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_INV_CLEAR) {
        jint id = Protocol::inboundBuffer->mg4();
        jvm::Ref<Component> component = InterfaceList::getComponent(id);
        for (jint i = 0; i < component->objTypes.length(); i++) {
            component->objTypes[i] = -1;
            component->objTypes[i] = 0;
        }
        InterfaceList::redraw(component);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETMODEL) {
        jint id = Protocol::inboundBuffer->ig4();
        jint tracknum = Protocol::inboundBuffer->ig2add();
        jint modelId = Protocol::inboundBuffer->g2add();
        if (modelId == 65535) {
            modelId = -1;
        }
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::updateComponentModel(-1, 1, id, modelId);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SET_MINIMAP_STATE) {
        MiniMap::state = Protocol::inboundBuffer->g1();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::TELEPORT_LOCAL_PLAYER) {
        jint pos1 = Protocol::inboundBuffer->g1sub();
        jint flags = Protocol::inboundBuffer->g1add();
        jint pos2 = Protocol::inboundBuffer->g1();
        Player::plane = flags >> 1;
        PlayerList::self->teleport(pos1, (flags & 0x1) == 1, pos2);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_FRIENDLIST) {
        jlong name37 = Protocol::inboundBuffer->g8();
        jint worldId = Protocol::inboundBuffer->g2();
        jint x = Protocol::inboundBuffer->g1();
        jboolean ignored = true;
        if (name37 < INT64_C(0)) {
            name37 &= INT64_C(9223372036854775807);
            ignored = false;
        }
        jvm::Ref<JagString> worldName = JagString::EMPTY;
        if (worldId > 0) {
            worldName = Protocol::inboundBuffer->gjstr();
        }
        jvm::Ref<JagString> name = Base37::decode37(name37)->toTitleCase();
        for (jint i = 0; i < FriendsList::size; i++) {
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
        jint friendCount = FriendsList::size;
        while (friendCount > 0) {
            friendCount--;
            jboolean sorting = true;
            for (jint i = 0; i < friendCount; i++) {
                if ((FriendsList::worlds[i] != Player::worldId && Player::worldId == FriendsList::worlds[i + 1]) || (FriendsList::worlds[i] == 0 && FriendsList::worlds[i + 1] != 0)) {
                    sorting = false;
                    jint tmpWorld = FriendsList::worlds[i];
                    FriendsList::worlds[i] = FriendsList::worlds[i + 1];
                    FriendsList::worlds[i + 1] = tmpWorld;
                    jvm::Ref<JagString> tmpWorldName = FriendsList::worldNames[i];
                    FriendsList::worldNames[i] = FriendsList::worldNames[i + 1];
                    FriendsList::worldNames[i + 1] = tmpWorldName;
                    jvm::Ref<JagString> tmpUsername = FriendsList::usernames[i];
                    FriendsList::usernames[i] = FriendsList::usernames[i + 1];
                    FriendsList::usernames[i + 1] = tmpUsername;
                    jlong tmpEncoded = FriendsList::encodedUsernames[i];
                    FriendsList::encodedUsernames[i] = FriendsList::encodedUsernames[i + 1];
                    FriendsList::encodedUsernames[i + 1] = tmpEncoded;
                    jint tmpRank = FriendsList::ranks[i];
                    FriendsList::ranks[i] = FriendsList::ranks[i + 1];
                    FriendsList::ranks[i + 1] = tmpRank;
                    jboolean tmpSameGame = FriendsList::sameGame[i];
                    FriendsList::sameGame[i] = FriendsList::sameGame[i + 1];
                    FriendsList::sameGame[i + 1] = tmpSameGame;
                }
            }
            if (sorting) {
                break;
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SET_WALK_TEXT) {
        if (Protocol::length == 0) {
            MiniMenu::walkText = LocalizedText::WALKHERE;
        } else {
            MiniMenu::walkText = Protocol::inboundBuffer->gjstr();
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::FORCE_VARP_REFRESH) {
        for (jint i = 0; i < VarpDomain::activeVarps.length(); i++) {
            if (VarpDomain::varp[i] != VarpDomain::activeVarps[i]) {
                VarpDomain::activeVarps[i] = VarpDomain::varp[i];
                VarpDomain::refreshMagicVarp(i);
                VarpDomain::updatedVarps[VarpDomain::updatedVarpsWriterIndex++ & 0x1F] = i;
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CAMERA_DETACH) {
        jint tracknum = Protocol::inboundBuffer->g2();
        jint type = Protocol::inboundBuffer->g1();
        jint modelId = Protocol::inboundBuffer->g1();
        jint counter = Protocol::inboundBuffer->g2();
        jint speed = Protocol::inboundBuffer->g1();
        jint accel = Protocol::inboundBuffer->g1();
        Protocol::setVerifyId(tracknum);
        Camera::setLockedPosition(true, speed, counter, accel, modelId, type);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MESSAGE_QUICKCHAT_PRIVATE) {
        jlong name = Protocol::inboundBuffer->g8();
        jint top = Protocol::inboundBuffer->g2();
        jint bot = Protocol::inboundBuffer->g3();
        jint rights = Protocol::inboundBuffer->g1();
        jint chatId = Protocol::inboundBuffer->g2();
        jboolean ignore = false;
        jlong messageId = ((jlong)top << 32) + bot;
        jint ix = 0;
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
            jvm::Ref<JagString> message = QuickChatPhraseTypeList::get(chatId)->decodeMessage(Protocol::inboundBuffer);
            if (rights == 2) {
                Chat::add(chatId, 18, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG1, Base37::decode37(name)->toTitleCase()}));
            } else if (rights == 1) {
                Chat::add(chatId, 18, message, nullptr, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG0, Base37::decode37(name)->toTitleCase()}));
            } else {
                Chat::add(chatId, 18, message, nullptr, Base37::decode37(name)->toTitleCase());
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SWITCH_WIDGET) {
        jint source = Protocol::inboundBuffer->img4();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint target = Protocol::inboundBuffer->img4();
        Protocol::setVerifyId(tracknum);
        jvm::Ref<ComponentPointer> src = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)source));
        jvm::Ref<ComponentPointer> tgt = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)target));
        if (tgt != nullptr) {
            InterfaceList::closeInterface((src == nullptr) || (tgt->interfaceId != src->interfaceId), tgt);
        }
        if (src != nullptr) {
            src->unlink();
            InterfaceList::openInterfaces->put(src, (jlong)target);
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CAM_SHAKE) {
        jint tracknum = Protocol::inboundBuffer->g2();
        jint cameraId = Protocol::inboundBuffer->g1();
        jint jitter = Protocol::inboundBuffer->g1();
        jint amplitude = Protocol::inboundBuffer->g1();
        jint frequency = Protocol::inboundBuffer->g1();
        jint shake4 = Protocol::inboundBuffer->g2();
        Protocol::setVerifyId(tracknum);
        Camera::customCameraActive[cameraId] = true;
        Camera::cameraJitter[cameraId] = jitter;
        Camera::cameraAmplitude[cameraId] = amplitude;
        Camera::cameraFrequency[cameraId] = frequency;
        Protocol::cameraShakePhase[cameraId] = shake4;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETCOLOUR) {
        jint id = Protocol::inboundBuffer->img4();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint color = Protocol::inboundBuffer->ig2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setColor(color, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_REBOOT_TIMER) {
        Player::rebootTimer = Protocol::inboundBuffer->g2() * 30;
        Protocol::opcode = -1;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (Protocol::opcode == ServerProt::REFLECTION_CHEAT_CHECK) {
        ReflectionCheck::push(GameShell::signLink, Protocol::inboundBuffer, Protocol::length);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CLIENT_SETVARC_SMALL) {
        jint tracknum = Protocol::inboundBuffer->ig2();
        jint value = Protocol::inboundBuffer->g1neg();
        jint id = Protocol::inboundBuffer->ig2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::updateVarC(id, value);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_RUNENERGY) {
        InterfaceList::redrawActiveInterfaces();
        Player::runEnergy = Protocol::inboundBuffer->g1();
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::GAME_FRAME_UNK) {
        if (InterfaceList::topLevelInterface != -1) {
            InterfaceList::runScripts(0, InterfaceList::topLevelInterface);
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::DELETE_INVENTORY) {
        jint id = Protocol::inboundBuffer->ig2();
        Inv::delete_(id);
        Inv::updatedInventories[Inv::updatedInventoriesWriterIndex++ & 0x1F] = id & 0x7FFF;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::NPC_ANIM_SPECIFIC) {
        jint npcId = Protocol::inboundBuffer->ig2();
        jint value = Protocol::inboundBuffer->g1sub();
        jint seqId = Protocol::inboundBuffer->g2();
        jvm::Ref<Npc> npc = NpcList::npcs[npcId];
        if (npc != nullptr) {
            Protocol::animateNpc(value, seqId, npc);
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_RUNWEIGHT) {
        InterfaceList::redrawActiveInterfaces();
        Player::weight = Protocol::inboundBuffer->g2b();
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MESSAGE_PRIVATE_ECHO) {
        jlong name37 = Protocol::inboundBuffer->g8();
        jvm::Ref<JagString> message = Font::escape(Protocol::formatChatMessage(Protocol::inboundBuffer)->encodeMessage());
        Chat::add(Base37::decode37(name37)->toTitleCase(), 6, message);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::URL_OPEN) {
        if (GameShell::fullScreenFrame != nullptr) {
            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
        }
        jvm::JArray<jbyte> data = jvm::JArray<jbyte>(Protocol::length);
        Protocol::inboundBuffer->gBytesIsaac(data, Protocol::length);
        jvm::Ref<JagString> url = JagString::decodeString(data, Protocol::length, 0);
        if (GameShell::frame == nullptr && ((SignLink::clientMode == 3) || !jvm::startsWith(SignLink::osName, jvm::String("win")) || client::haveIe6)) {
            ScriptRunner::openUrl(url, true);
        } else {
            ScriptRunner::url = url;
            Protocol::newTab = true;
            Protocol::openUrlRequest = GameShell::signLink->openUrl(jvm::newStringLatin1(url->toByteArray()));
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::GENERATE_CHAT_HEAD_FROM_BODY) {
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint id = Protocol::inboundBuffer->mg4();
        jint value1 = Protocol::inboundBuffer->ig2add();
        jint value2 = Protocol::inboundBuffer->ig2();
        jint value3 = Protocol::inboundBuffer->ig2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::updateComponentModel(value1, 7, id, (value2 << 16) | value3);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::VARBIT_SMALL) {
        jint value = Protocol::inboundBuffer->g1add();
        jint id = Protocol::inboundBuffer->ig2();
        VarpDomain::setVarbit(value, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_OPENTOP) {
        jint type = Protocol::inboundBuffer->g1();
        jint pointer = Protocol::inboundBuffer->mg4();
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint component = Protocol::inboundBuffer->g2();
        Protocol::setVerifyId(tracknum);
        jvm::Ref<ComponentPointer> ptr = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)pointer));
        if (ptr != nullptr) {
            InterfaceList::closeInterface(ptr->interfaceId != component, ptr);
        }
        Protocol::openTopLevelInterface(component, pointer, type);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::RESET_ANIMS) {
        for (jint i = 0; i < PlayerList::players.length(); i++) {
            if (PlayerList::players[i] != nullptr) {
                PlayerList::players[i]->seqId = -1;
            }
        }
        for (jint i = 0; i < NpcList::npcs.length(); i++) {
            if (NpcList::npcs[i] != nullptr) {
                NpcList::npcs[i]->seqId = -1;
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::HINT_ARROW) {
        jint flags = Protocol::inboundBuffer->g1();
        jvm::Ref<MapMarker> mapMarker = jvm::jnew<MapMarker>();
        jint slot = flags >> 6;
        mapMarker->type = flags & 0x3F;
        mapMarker->arrowSpriteId = Protocol::inboundBuffer->g1();
        if (mapMarker->arrowSpriteId >= 0 && mapMarker->arrowSpriteId < Sprites::headhints.length()) {
            if ((mapMarker->type == 1) || (mapMarker->type == 10)) {
                mapMarker->actorTargetId = Protocol::inboundBuffer->g2();
                Protocol::inboundBuffer->offset += 3;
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
                mapMarker->targetX = Protocol::inboundBuffer->g2();
                mapMarker->targetY = Protocol::inboundBuffer->g2();
                mapMarker->targetHeight = Protocol::inboundBuffer->g1();
            }
            mapMarker->playerModelId = Protocol::inboundBuffer->g2();
            if (mapMarker->playerModelId == 65535) {
                mapMarker->playerModelId = -1;
            }
            MiniMap::hintMapMarkers[slot] = mapMarker;
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_IGNORELIST) {
        IgnoreList::size = Protocol::length / 8;
        for (jint i = 0; i < IgnoreList::size; i++) {
            IgnoreList::encodedUsernames[i] = Protocol::inboundBuffer->g8();
            IgnoreList::usernames[i] = Base37::decode37(IgnoreList::encodedUsernames[i]);
        }
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::NPC_INFO) {
        Protocol::readNpcPacket();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETPOSITION) {
        jint tracknum = Protocol::inboundBuffer->g2add();
        jint ptr = Protocol::inboundBuffer->ig4();
        jint x = Protocol::inboundBuffer->g2b();
        jint y = Protocol::inboundBuffer->g2badd();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setComponentPositionServer(x, ptr, y);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::LOC_ANIM_SPECIFIC) {
        jint slot = Protocol::inboundBuffer->g1sub();
        jint type = slot >> 2;
        jint rotation = slot & 0x3;
        jint type2 = Loc::LAYERS[type];
        jint seqId = Protocol::inboundBuffer->g2();
        jint pos = Protocol::inboundBuffer->g4();
        if (seqId == 65535) {
            seqId = -1;
        }
        jint y = pos & 0x3FFF;
        jint x = (pos >> 14) & 0x3FFF;
        x -= Camera::originX;
        y -= Camera::originY;
        jint plane = (pos >> 28) & 0x3;
        SceneGraph::addLoc(plane, rotation, type, y, type2, x, seqId);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MESSAGE_PRIVATE) {
        jlong name37 = Protocol::inboundBuffer->g8();
        jint top = Protocol::inboundBuffer->g2();
        jint bot = Protocol::inboundBuffer->g3();
        jint rights = Protocol::inboundBuffer->g1();
        jboolean ignored = false;
        jlong messageId = bot + ((jlong)top << 32);
        jint ix = 0;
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
            jvm::Ref<JagString> message = Font::escape(Protocol::formatChatMessage(Protocol::inboundBuffer)->encodeMessage());
            if ((rights == 2) || (rights == 3)) {
                Chat::add(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG1, Base37::decode37(name37)->toTitleCase()}), 7, message);
            } else if (rights == 1) {
                Chat::add(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG0, Base37::decode37(name37)->toTitleCase()}), 7, message);
            } else {
                Chat::add(Base37::decode37(name37)->toTitleCase(), 3, message);
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MESSAGE_CLANCHANNEL) {
        jlong name37 = Protocol::inboundBuffer->g8();
        Protocol::inboundBuffer->g1b();
        jlong chat37 = Protocol::inboundBuffer->g8();
        jint top = Protocol::inboundBuffer->g2();
        jint bot = Protocol::inboundBuffer->g3();
        jlong messageId = ((jlong)top << 32) + bot;
        jint rights = Protocol::inboundBuffer->g1();
        jboolean ignored = false;
        jint ix = 0;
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
            jvm::Ref<JagString> message = Font::escape(Protocol::formatChatMessage(Protocol::inboundBuffer)->encodeMessage());
            if ((rights == 2) || (rights == 3)) {
                [&]() { jvm::Ref<JagString> seq8 = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG1, Base37::decode37(name37)->toTitleCase()}); Chat::addClanChannelMessage(message, seq8, Base37::decode37(chat37)->toTitleCase()); }();
            } else if (rights == 1) {
                [&]() { jvm::Ref<JagString> seq9 = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::IMG0, Base37::decode37(name37)->toTitleCase()}); Chat::addClanChannelMessage(message, seq9, Base37::decode37(chat37)->toTitleCase()); }();
            } else {
                [&]() { jvm::Ref<JagString> seq10 = Base37::decode37(name37)->toTitleCase(); Chat::addClanChannelMessage(message, seq10, Base37::decode37(chat37)->toTitleCase()); }();
            }
        }
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::REBUILD_REGION) {
        Protocol::readRebuildPacket(true);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SYNTH_SOUND) {
        jint trackId = Protocol::inboundBuffer->g2();
        jint volume = Protocol::inboundBuffer->g1();
        if (trackId == 65535) {
            trackId = -1;
        }
        jint delay = Protocol::inboundBuffer->g2();
        SoundPlayer::play(volume, trackId, delay);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETPLAYERHEAD) {
        jint tracknum = Protocol::inboundBuffer->ig2add();
        jint id = Protocol::inboundBuffer->img4();
        Protocol::setVerifyId(tracknum);
        jint set = 0;
        if (PlayerList::self->appearance != nullptr) {
            set = PlayerList::self->appearance->getAppearanceHash();
        }
        DelayedStateChange::updateComponentModel(-1, 3, id, set);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETTEXT1) {
        jint id = Protocol::inboundBuffer->mg4();
        jvm::Ref<JagString> text = Protocol::inboundBuffer->gjstr();
        jint tracknum = Protocol::inboundBuffer->g2add();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::setComponentTextServer(text, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::VARBIT_LARGE) {
        jint value = Protocol::inboundBuffer->ig4();
        jint id = Protocol::inboundBuffer->ig2add();
        VarpDomain::setVarbit(value, id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_INV_PARTIAL) {
        jint componentHash = Protocol::inboundBuffer->g4();
        jint containerId = Protocol::inboundBuffer->g2();
        if (componentHash < -70000) {
            containerId += 32768;
        }
        jvm::Ref<Component> component;
        if (componentHash < 0) {
            component = nullptr;
        } else {
            component = InterfaceList::getComponent(componentHash);
        }
        while (Protocol::inboundBuffer->offset < Protocol::length) {
            jint slot = Protocol::inboundBuffer->gsmarts();
            jint amount = Protocol::inboundBuffer->g2();
            jint id = 0;
            if (amount != 0) {
                id = Protocol::inboundBuffer->g1();
                if (id == 255) {
                    id = Protocol::inboundBuffer->g4();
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::CAM_RESET) {
        jint tracknum = Protocol::inboundBuffer->g2();
        Protocol::setVerifyId(tracknum);
        Camera::resetCameraEffects();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::LOGOUT) {
        LoginManager::processLogout();
        Protocol::opcode = -1;
        return false;
    } else if (Protocol::opcode == ServerProt::GRAND_EXCHANGE_OFFERS) {
        jint offer = Protocol::inboundBuffer->g1();
        if (Protocol::inboundBuffer->g1() == 0) {
            StockMarketManager::offers[offer] = jvm::jnew<StockMarketOffer>();
        } else {
            Protocol::inboundBuffer->offset--;
            StockMarketManager::offers[offer] = jvm::jnew<StockMarketOffer>(jvm::Ref<Buffer>(Protocol::inboundBuffer));
        }
        Protocol::opcode = -1;
        StockMarketManager::transmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETNPCHEAD) {
        jint npcId = Protocol::inboundBuffer->g2add();
        jint id = Protocol::inboundBuffer->ig4();
        if (npcId == 65535) {
            npcId = -1;
        }
        jint tracknum = Protocol::inboundBuffer->ig2();
        Protocol::setVerifyId(tracknum);
        DelayedStateChange::updateComponentModel(-1, 2, id, npcId);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::REBUILD_NORMAL) {
        Protocol::readRebuildPacket(false);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SET_INTERFACE_SETTINGS) {
        jint tracknum = Protocol::inboundBuffer->ig2();
        jint end = Protocol::inboundBuffer->ig2();
        if (end == 65535) {
            end = -1;
        }
        jint pointer = Protocol::inboundBuffer->g4();
        jint start = Protocol::inboundBuffer->g2add();
        jint accessMask = Protocol::inboundBuffer->img4();
        if (start == 65535) {
            start = -1;
        }
        Protocol::setVerifyId(tracknum);
        for (jint slot = start; slot <= end; slot++) {
            jlong key = ((jlong)pointer << 32) + ((jlong)slot);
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::FRIENDLIST_LOADED) {
        FriendsList::state = Protocol::inboundBuffer->g1();
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_CLAN) {
        jlong name37 = Protocol::inboundBuffer->g8();
        jint worldId = Protocol::inboundBuffer->g2();
        jbyte rights = Protocol::inboundBuffer->g1b();
        jboolean ignored = (JLONG_MIN & name37) != INT64_C(0);
        if (ignored) {
            if (ClanChat::size == 0) {
                Protocol::opcode = -1;
                return true;
            }
            name37 &= INT64_C(9223372036854775807);
            jint i = 0;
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
            jvm::Ref<JagString> worldName = Protocol::inboundBuffer->gjstr();
            jvm::Ref<ClanMember> member = jvm::jnew<ClanMember>();
            member->key = name37;
            member->username = Base37::decode37(member->key);
            member->rank = rights;
            member->worldName = worldName;
            member->world = worldId;
            jint n = 0;
            for (n = ClanChat::size - 1; n >= 0; n--) {
                jint m = ClanChat::members[n]->username->compareTo(member->username);
                if (m == 0) {
                    ClanChat::members[n]->world = worldId;
                    ClanChat::members[n]->rank = rights;
                    ClanChat::members[n]->worldName = worldName;
                    if (name37 == Player::name37) {
                        ClanChat::rank = rights;
                    }
                    ClanChat::transmitAt = InterfaceList::transmitTimer;
                    Protocol::opcode = -1;
                    return true;
                }
                if (m < 0) {
                    break;
                }
            }
            if (ClanChat::members.length() <= ClanChat::size) {
                Protocol::opcode = -1;
                return true;
            }
            for (jint i = ClanChat::size - 1; i > n; i--) {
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
        Protocol::opcode = -1;
        ClanChat::transmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (Protocol::opcode == ServerProt::IF_SETOBJECT) {
        jint slot = Protocol::inboundBuffer->g4();
        jint id = Protocol::inboundBuffer->mg4();
        jint itemId = Protocol::inboundBuffer->ig2add();
        if (itemId == 65535) {
            itemId = -1;
        }
        jint tracknum = Protocol::inboundBuffer->ig2();
        Protocol::setVerifyId(tracknum);
        jvm::Ref<Component> component = InterfaceList::getComponent(id);
        jvm::Ref<ObjType> objType;
        if (component->if3) {
            DelayedStateChange::setComponentObjServer(id, slot, itemId);
            objType = ObjTypeList::get(itemId);
            DelayedStateChange::updateView(objType->zoom2d, id, objType->yAngle2D, objType->xAngle2D);
            DelayedStateChange::setComponentModelOffsetServer(id, objType->zAngle2D, objType->yOffset2D, objType->xOffset2D);
        } else if (itemId == -1) {
            component->modelType = 0;
            Protocol::opcode = -1;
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_INV_FULL) {
        jint componentHash = Protocol::inboundBuffer->g4();
        jint containerId = Protocol::inboundBuffer->g2();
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
            for (jint i = 0; i < component->objTypes.length(); i++) {
                component->objTypes[i] = 0;
                component->objCounts[i] = 0;
            }
        }
        Inv::clearContainer(containerId);
        jint total = Protocol::inboundBuffer->g2();
        for (jint slot = 0; slot < total; slot++) {
            jint amount = Protocol::inboundBuffer->g1sub();
            if (amount == 255) {
                amount = Protocol::inboundBuffer->g4();
            }
            jint itemId = Protocol::inboundBuffer->g2();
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
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::SET_SETTINGS_STRING) {
        Protocol::saveSettingsCookie(Protocol::inboundBuffer->gjstr());
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::UPDATE_ZONE_PARTIAL_FOLLOWS) {
        SceneGraph::currentChunkX = Protocol::inboundBuffer->g1neg();
        SceneGraph::currentChunkY = Protocol::inboundBuffer->g1();
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MIDI_SONG) {
        jint id = Protocol::inboundBuffer->ig2add();
        if (id == 65535) {
            id = -1;
        }
        MusicPlayer::playSong(id);
        Protocol::opcode = -1;
        return true;
    } else if (Protocol::opcode == ServerProt::MIDI_JINGLE) {
        jint volume = Protocol::inboundBuffer->ig3();
        jint id = Protocol::inboundBuffer->ig2();
        if (id == 65535) {
            id = -1;
        }
        MusicPlayer::playJingle(volume, id);
        Protocol::opcode = -1;
        return true;
    } else {
        TracingException::report(jvm::String("T1 - ") + jvm::str(Protocol::opcode) + jvm::String(",") + jvm::str(Protocol::opcode3) + jvm::String(",") + jvm::str(Protocol::opcode4) + jvm::String(" - ") + jvm::str(Protocol::length), nullptr);
        LoginManager::processLogout();
        return true;
    }
}

// client!an.h (I)Z
jboolean Protocol::readPacket() {
    try {
        return Protocol::readPacketInternal();
    } catch (const jvm::IOException& ex) {
        jvm::printStackTrace(ex);
        Protocol::handleConnectionLost();
        return true;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        jvm::String errorMsg = jvm::String("T2 - ") + jvm::str(Protocol::opcode) + jvm::String(",") + jvm::str(Protocol::opcode3) + jvm::String(",") + jvm::str(Protocol::opcode4) + jvm::String(" - ") + jvm::str(Protocol::length) + jvm::String(",") + jvm::str((Camera::originX + PlayerList::self->movementQueueX[0])) + jvm::String(",") + jvm::str((PlayerList::self->movementQueueY[0] + Camera::originY)) + jvm::String(" - ");
        for (jint i = 0; i < Protocol::length && i < 50; i++) {
            errorMsg = errorMsg + jvm::str(Protocol::inboundBuffer->data[i]) + jvm::String(",");
        }
        TracingException::report(errorMsg, ex);
        LoginManager::processLogout();
        return true;
    }
}

// client!gg.a (Z)V
void Protocol::loop() {
    if (Protocol::logoutOnDisconnectTimer > 0) {
        Protocol::logoutOnDisconnectTimer--;
    }
    if (Player::rebootTimer > 1) {
        Player::rebootTimer--;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
    }
    if (LoginManager::pingFailed) {
        LoginManager::pingFailed = false;
        Protocol::handleConnectionLost();
        return;
    }
    for (jint i = 0; i < 100 && Protocol::readPacket(); i++) {
    }
    if (client::gameState != 30) {
        return;
    }
    ReflectionCheck::loop(Protocol::outboundBuffer);
    jvm::Ref<jvm::JObject> mouseRecorder = MouseRecorder::instance->lock;
    jint offset = 0;
    jint type = 0;
    jint i = 0;
    jint y = 0;
    jint x = 0;
    jint dx = 0;
    jint dy = 0;
    {
        JSYNCHRONIZED(jvm::monitorOf(mouseRecorder));
        if (!MouseRecorder::enabled) {
            MouseRecorder::instance->samples = 0;
        } else if ((Mouse::clickButton != 0) || (MouseRecorder::instance->samples >= 40)) {
            Protocol::outboundBuffer->p1isaac(ClientProt::EVENT_MOUSE_MOVE);
            type = 0;
            Protocol::outboundBuffer->p1(0);
            offset = Protocol::outboundBuffer->offset;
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
                jboolean outsideWindow = false;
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
                    if (Protocol::mouseIdleSamples < 8 && dx >= -32 && dx <= 31 && dy >= -32 && dy <= 31) {
                        dy += 32;
                        dx += 32;
                        Protocol::outboundBuffer->p2(dy + (Protocol::mouseIdleSamples << 12) + (dx << 6));
                        Protocol::mouseIdleSamples = 0;
                    } else if (Protocol::mouseIdleSamples < 32 && dx >= -128 && dx <= 127 && dy >= -128 && dy <= 127) {
                        Protocol::outboundBuffer->p1(Protocol::mouseIdleSamples + 128);
                        dy += 128;
                        dx += 128;
                        Protocol::outboundBuffer->p2((dx << 8) + dy);
                        Protocol::mouseIdleSamples = 0;
                    } else if (Protocol::mouseIdleSamples < 32) {
                        Protocol::outboundBuffer->p1(Protocol::mouseIdleSamples + 192);
                        if (outsideWindow) {
                            Protocol::outboundBuffer->p4(JINT_MIN);
                        } else {
                            Protocol::outboundBuffer->p4(x | (y << 16));
                        }
                        Protocol::mouseIdleSamples = 0;
                    } else {
                        Protocol::outboundBuffer->p2(Protocol::mouseIdleSamples + 57344);
                        if (outsideWindow) {
                            Protocol::outboundBuffer->p4(JINT_MIN);
                        } else {
                            Protocol::outboundBuffer->p4(x | (y << 16));
                        }
                        Protocol::mouseIdleSamples = 0;
                    }
                } else if (Protocol::mouseIdleSamples < 2047) {
                    Protocol::mouseIdleSamples++;
                }
            }
            Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - offset);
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
        jlong loops = (Mouse::clickTime - Mouse::prevClickTime) / INT64_C(50);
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
        jbyte button = (jbyte)0;
        if (i < 0) {
            i = 0;
        } else if (i > 65535) {
            i = 65535;
        }
        x = (jint)loops;
        if (Mouse::clickButton == 2) {
            button = (jbyte)1;
        }
        Protocol::outboundBuffer->p1isaac(ClientProt::EVENT_MOUSE_CLICK);
        Protocol::outboundBuffer->ip2add((button << 15) | x);
        Protocol::outboundBuffer->mp4(i | (type << 16));
    }
    if (Protocol::cameraSendCooldown > 0) {
        Protocol::cameraSendCooldown--;
    }
    if (Preferences::keyboardCameraEnabled) {
        for (i = 0; i < InterfaceList::keyQueueSize; i++) {
            offset = InterfaceList::keyCodes[i];
            if ((offset == 98) || (offset == 99) || (offset == 96) || (offset == 97)) {
                Protocol::cameraPositionChanged = true;
                break;
            }
        }
    } else if (Keyboard::pressedKeys[Keyboard::KEY_LEFT] || Keyboard::pressedKeys[Keyboard::KEY_RIGHT] || Keyboard::pressedKeys[Keyboard::KEY_UP] || Keyboard::pressedKeys[Keyboard::KEY_DOWN]) {
        Protocol::cameraPositionChanged = true;
    }
    if (Protocol::cameraPositionChanged && Protocol::cameraSendCooldown <= 0) {
        Protocol::cameraSendCooldown = 20;
        Protocol::cameraPositionChanged = false;
        Protocol::outboundBuffer->p1isaac(ClientProt::EVENT_CAMERA_POSITION);
        Protocol::outboundBuffer->p2add(jvm::d2i(Camera::pitchTarget));
        Protocol::outboundBuffer->ip2(jvm::d2i(Camera::yawTarget));
    }
    if (GameShell::focus && !Protocol::prevFocus) {
        Protocol::prevFocus = true;
        Protocol::outboundBuffer->p1isaac(ClientProt::EVENT_APPLET_FOCUS);
        Protocol::outboundBuffer->p1(1);
    }
    if (!GameShell::focus && Protocol::prevFocus) {
        Protocol::prevFocus = false;
        Protocol::outboundBuffer->p1isaac(ClientProt::EVENT_APPLET_FOCUS);
        Protocol::outboundBuffer->p1(0);
    }
    if (!Preferences::sentToServer) {
        Protocol::outboundBuffer->p1isaac(98);
        Protocol::outboundBuffer->p4(Preferences::toInt());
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
        Protocol::handleConnectionLost();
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
    jint modelId = 0;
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
                jboolean hidden = change->intArg1 == 1;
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
                component->yMode = (jbyte)0;
                component->xMode = (jbyte)0;
                component->y = component->baseY = change->intArg3;
                InterfaceList::redraw(component);
            } else if (type == 12) {
                component = InterfaceList::getComponent(i);
                jint scrollY = change->intArg1;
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
    Protocol::sceneDelta++;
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
                    jbyte inserting = (jbyte)0;
                    if (VarpDomain::inserting == 1 && component->clientCode == 206) {
                        inserting = (jbyte)1;
                    }
                    if (component->objTypes[MiniMenu::clickedInventoryIndex] <= 0) {
                        inserting = (jbyte)0;
                    }
                    if (InterfaceList::getServerActiveProperties(component)->isObjReplaceEnabled()) {
                        jint newIndex = InterfaceList::mouseOverInventoryObjectIndex;
                        jint currentIndex = MiniMenu::clickedInventoryIndex;
                        component->objTypes[currentIndex] = component->objTypes[newIndex];
                        component->objCounts[currentIndex] = component->objCounts[newIndex];
                        component->objTypes[newIndex] = -1;
                        component->objCounts[newIndex] = 0;
                    } else if (inserting == 1) {
                        jint currentIndex = MiniMenu::clickedInventoryIndex;
                        jint newIndex = InterfaceList::mouseOverInventoryObjectIndex;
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
                    Protocol::outboundBuffer->p1isaac(231);
                    Protocol::outboundBuffer->p2(InterfaceList::mouseOverInventoryObjectIndex);
                    Protocol::outboundBuffer->ip4(InterfaceList::clickedInventoryComponent->id);
                    Protocol::outboundBuffer->p2add(MiniMenu::clickedInventoryIndex);
                    Protocol::outboundBuffer->p1sub((jint)inserting);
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
    jvm::Ref<Component> prevTooltip = Protocol::tooltipComponent;
    Protocol::tooltipComponent = nullptr;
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
                                            Protocol::viewportWalkState = 0;
                                            MiniMenu::minimapWalkState = 0;
                                        } else if (MiniMenu::minimapWalkState == 2) {
                                            if (MiniMenu::clickTileX != -1) {
                                                Protocol::outboundBuffer->p1isaac(131);
                                                Protocol::outboundBuffer->mp4(MiniMenu::targetInterfaceId);
                                                Protocol::outboundBuffer->p2add(Camera::originX + MiniMenu::clickTileX);
                                                Protocol::outboundBuffer->ip2add(MiniMenu::targetChildId);
                                                Protocol::outboundBuffer->p2add(MiniMenu::clickTileY + Camera::originY);
                                                Cross::type = 1;
                                                Cross::milliseconds = 0;
                                                Cross::y = Mouse::clickY;
                                                Cross::x = Mouse::clickX;
                                            }
                                            MiniMenu::minimapWalkState = 0;
                                        } else if (Protocol::viewportWalkState == 2) {
                                            if (MiniMenu::clickTileX != -1) {
                                                Protocol::outboundBuffer->p1isaac(179);
                                                Protocol::outboundBuffer->p2(Camera::originY + MiniMenu::clickTileY);
                                                Protocol::outboundBuffer->p2(MiniMenu::clickTileX + Camera::originX);
                                                Cross::milliseconds = 0;
                                                Cross::type = 1;
                                                Cross::x = Mouse::clickX;
                                                Cross::y = Mouse::clickY;
                                            }
                                            Protocol::viewportWalkState = 0;
                                        } else if (MiniMenu::clickTileX != -1 && MiniMenu::minimapWalkState == 0 && Protocol::viewportWalkState == 0) {
                                            jboolean pathFound = PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, true, 0, MiniMenu::clickTileX, 0, 0, 0, MiniMenu::clickTileY, PlayerList::self->movementQueueX[0]);
                                            if (pathFound) {
                                                Cross::y = Mouse::clickY;
                                                Cross::milliseconds = 0;
                                                Cross::x = Mouse::clickX;
                                                Cross::type = 1;
                                            }
                                        }
                                        MiniMenu::clickTileX = -1;
                                        Protocol::processDefaultAction();
                                        if (InterfaceList::hoveredComponent != component) {
                                            if (component != nullptr) {
                                                InterfaceList::redraw(component);
                                            }
                                            if (InterfaceList::hoveredComponent != nullptr) {
                                                InterfaceList::redraw(InterfaceList::hoveredComponent);
                                            }
                                        }
                                        if (prevTooltip != Protocol::tooltipComponent && Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY == Protocol::tooltipTimer) {
                                            if (prevTooltip != nullptr) {
                                                InterfaceList::redraw(prevTooltip);
                                            }
                                            if (Protocol::tooltipComponent != nullptr) {
                                                InterfaceList::redraw(Protocol::tooltipComponent);
                                            }
                                        }
                                        if (Protocol::tooltipComponent == nullptr) {
                                            if (Protocol::tooltipTimer > 0) {
                                                Protocol::tooltipTimer--;
                                            }
                                        } else if (Protocol::tooltipTimer < Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY) {
                                            Protocol::tooltipTimer++;
                                            if (Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY == Protocol::tooltipTimer) {
                                                InterfaceList::redraw(Protocol::tooltipComponent);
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
                                            jint phase = Protocol::cameraShakePhase[y]++;
                                        }
                                        y = Mouse::getIdleLoops();
                                        x = Keyboard::getIdleLoops();
                                        if (y > 15000 && x > 15000) {
                                            Protocol::logoutOnDisconnectTimer = 250;
                                            Mouse::setIdleLoops(14500);
                                            Protocol::outboundBuffer->p1isaac(245);
                                        }
                                        if (Protocol::openUrlRequest != nullptr && Protocol::openUrlRequest->status == 1) {
                                            if (Protocol::openUrlRequest->result != nullptr) {
                                                ScriptRunner::openUrl(ScriptRunner::url, Protocol::newTab);
                                            }
                                            ScriptRunner::url = nullptr;
                                            Protocol::openUrlRequest = nullptr;
                                            Protocol::newTab = false;
                                        }
                                        Protocol::ticksSinceWrite++;
                                        MiniMap::jitterTimer++;
                                        Protocol::cameraJitterTimer++;
                                        if (Protocol::cameraJitterTimer > 500) {
                                            Protocol::cameraJitterTimer = 0;
                                            modelId = jvm::d2i((jvm::mathRandom() * 8.0));
                                            if ((modelId & 0x4) == 4) {
                                                Camera::yawDrift += Protocol::yawDriftDelta;
                                            }
                                            if ((modelId & 0x2) == 2) {
                                                Camera::cameraOffsetY += Protocol::cameraYOffsetDelta;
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
                                            Protocol::cameraYOffsetDelta = 2;
                                        }
                                        if (Camera::cameraOffsetY > 55) {
                                            Protocol::cameraYOffsetDelta = -2;
                                        }
                                        if (Camera::yawDrift < -40) {
                                            Protocol::yawDriftDelta = 1;
                                        }
                                        if (Camera::cameraOffsetX > 50) {
                                            Camera::offsetXDelta = -2;
                                        }
                                        if (Camera::yawDrift > 40) {
                                            Protocol::yawDriftDelta = -1;
                                        }
                                        if (MiniMap::zoomOffset > 10) {
                                            MiniMap::zoomJitterStep = -1;
                                        }
                                        if (MiniMap::compassAngleOffset > 60) {
                                            MiniMap::angleJitterStep = -2;
                                        }
                                        if (Protocol::ticksSinceWrite > 50) {
                                            Protocol::outboundBuffer->p1isaac(93);
                                        }
                                        if (Protocol::verifyIdChanged) {
                                            Protocol::transmitVerifyId();
                                            Protocol::verifyIdChanged = false;
                                        }
                                        try {
                                            if (Protocol::socket != nullptr && Protocol::outboundBuffer->offset > 0) {
                                                Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
                                                Protocol::ticksSinceWrite = 0;
                                                Protocol::outboundBuffer->offset = 0;
                                            }
                                        } catch (const jvm::IOException&) {
                                            Protocol::handleConnectionLost();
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

// client!ta.a (I)V
void Protocol::npcCombat() {
    for (jint i = 0; i < Protocol::extendedCount; i++) {
        jint extendedId = Protocol::extendedIds[i];
        jvm::Ref<Npc> npc = NpcList::npcs[extendedId];
        jint flags = Protocol::inboundBuffer->g1();
        jint val1 = 0;
        jint val2 = 0;
        if ((flags & 0x8) != 0) {
            flags += Protocol::inboundBuffer->g1() << 8;
        }
        jboolean hasHitsplat = (flags & 0x40) != 0;
        if (hasHitsplat) {
            val1 = Protocol::inboundBuffer->g1();
            val2 = Protocol::inboundBuffer->g1neg();
            npc->addHit(val2, client::loop, val1);
            npc->hitpointsBarVisibleUntil = client::loop + 300;
            npc->hitpointsBar = Protocol::inboundBuffer->g1sub();
        }
        jboolean hasSecondaryHitsplat = (flags & 0x2) != 0;
        if (hasSecondaryHitsplat) {
            val1 = Protocol::inboundBuffer->g1neg();
            val2 = Protocol::inboundBuffer->g1sub();
            npc->addHit(val2, client::loop, val1);
        }
        jboolean hasAnimation = (flags & 0x10) != 0;
        if (hasAnimation) {
            val1 = Protocol::inboundBuffer->g2();
            val2 = Protocol::inboundBuffer->g1();
            if (val1 == 65535) {
                val1 = -1;
            }
            Protocol::animateNpc(val2, val1, npc);
        }
        jboolean hasFaceEntity = (flags & 0x4) != 0;
        if (hasFaceEntity) {
            npc->faceEntity = Protocol::inboundBuffer->g2add();
            if (npc->faceEntity == 65535) {
                npc->faceEntity = -1;
            }
        }
        jboolean isKillingBlow = (flags & 0x80) != 0;
        if (isKillingBlow) {
            (void)0;
            val1 = Protocol::inboundBuffer->g2add();
            if (val1 == 65535) {
                val1 = -1;
            }
            val2 = Protocol::inboundBuffer->ig4();
            jboolean shouldApply = (val1 == -1) || (npc->spotAnimId == -1) || ([&]() -> jboolean { jint seq1 = SeqTypeList::get(SpotAnimTypeList::get(val1)->seqId)->priority; return seq1 >= SeqTypeList::get(SpotAnimTypeList::get(npc->spotAnimId)->seqId)->priority; }());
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
                    jint seqId = SpotAnimTypeList::get(npc->spotAnimId)->seqId;
                    if (seqId != -1) {
                        jvm::Ref<SeqType> seqType = SeqTypeList::get(seqId);
                        if (seqType->frames != nullptr) {
                            SoundPlayer::playSeqSound(npc->yFine, seqType, npc->xFine, false, 0);
                        }
                    }
                }
            }
        }
        jboolean hasSound = (flags & 0x1) != 0;
        if (hasSound) {
            if (npc->type->hasAreaSound()) {
                AreaSoundManager::remove(npc);
            }
            npc->setNpcType(NpcTypeList::get(Protocol::inboundBuffer->ig2()));
            npc->setSize(npc->type->size);
            npc->basTypeId = npc->type->bastypeid;
            if (npc->type->hasAreaSound()) {
                AreaSoundManager::add(npc->movementQueueY[0], nullptr, 0, npc, npc->movementQueueX[0], Player::plane, nullptr);
            }
        }
        jboolean hasChatMessage = (flags & 0x20) != 0;
        if (hasChatMessage) {
            npc->chatMessage = Protocol::inboundBuffer->gjstr();
            npc->chatLoops = 100;
        }
        if ((flags & 0x100) != 0) {
            val1 = Protocol::inboundBuffer->g1neg();
            jvm::JArray<jint> seqIds = jvm::JArray<jint>(val1);
            jvm::JArray<jint> delays = jvm::JArray<jint>(val1);
            jvm::JArray<jint> slotMasks = jvm::JArray<jint>(val1);
            for (jint i1 = 0; i1 < val1; i1++) {
                jint seqId = Protocol::inboundBuffer->ig2();
                if (seqId == 65535) {
                    seqId = -1;
                }
                seqIds[i1] = seqId;
                delays[i1] = Protocol::inboundBuffer->g1sub();
                slotMasks[i1] = Protocol::inboundBuffer->g2();
            }
            Protocol::updateNpcSlotAnimations(slotMasks, npc, delays, seqIds);
        }
        jboolean hasFaceLocation = (flags & 0x200) != 0;
        if (hasFaceLocation) {
            npc->faceX = Protocol::inboundBuffer->g2add();
            npc->faceY = Protocol::inboundBuffer->g2();
        }
    }
}

// client!gm.h (I)V
void Protocol::readNpcPacket() {
    Protocol::extendedCount = 0;
    Protocol::removedCount = 0;
    Protocol::clearAreaNPCs();
    Protocol::loadAreaNPCs();
    Protocol::npcCombat();
    jint i = 0;
    for (i = 0; i < Protocol::removedCount; i++) {
        jint removedId = Protocol::removedIds[i];
        if (NpcList::npcs[removedId]->lastSeenLoop != client::loop) {
            if (NpcList::npcs[removedId]->type->hasAreaSound()) {
                AreaSoundManager::remove(NpcList::npcs[removedId]);
            }
            NpcList::npcs[removedId]->setNpcType(nullptr);
            NpcList::npcs[removedId] = nullptr;
        }
    }
    if (Protocol::length != Protocol::inboundBuffer->offset) {
        throw jvm::RuntimeException(jvm::String("gnp1 pos:") + jvm::str(Protocol::inboundBuffer->offset) + jvm::String(" psize:") + jvm::str(Protocol::length));
    }
    for (i = 0; i < NpcList::size; i++) {
        if (NpcList::npcs[NpcList::ids[i]] == nullptr) {
            throw jvm::RuntimeException(jvm::String("gnp2 pos:") + jvm::str(i) + jvm::String(" size:") + jvm::str(NpcList::size));
        }
    }
}

// client!dm.a (B)V
void Protocol::clearAreaNPCs() {
    Protocol::inboundBuffer->accessBits();
    jint npcsInArea = Protocol::inboundBuffer->gBits(8);
    jint i = 0;
    if (NpcList::size > npcsInArea) {
        for (i = npcsInArea; i < NpcList::size; i++) {
            Protocol::removedIds[Protocol::removedCount++] = NpcList::ids[i];
        }
    }
    if (NpcList::size < npcsInArea) {
        throw jvm::RuntimeException(jvm::String("gnpov1"));
    }
    NpcList::size = 0;
    for (i = 0; i < npcsInArea; i++) {
        jint id = NpcList::ids[i];
        jvm::Ref<Npc> npc = NpcList::npcs[id];
        jint updated = Protocol::inboundBuffer->gBits(1);
        if (updated == 0) {
            NpcList::ids[NpcList::size++] = id;
            npc->lastSeenLoop = client::loop;
        } else {
            jint moveType = Protocol::inboundBuffer->gBits(2);
            if (moveType == 0) {
                NpcList::ids[NpcList::size++] = id;
                npc->lastSeenLoop = client::loop;
                Protocol::extendedIds[Protocol::extendedCount++] = id;
            } else {
                jint dir = 0;
                jint hasExtended = 0;
                if (moveType == 1) {
                    NpcList::ids[NpcList::size++] = id;
                    npc->lastSeenLoop = client::loop;
                    dir = Protocol::inboundBuffer->gBits(3);
                    npc->move(1, dir);
                    hasExtended = Protocol::inboundBuffer->gBits(1);
                    if (hasExtended == 1) {
                        Protocol::extendedIds[Protocol::extendedCount++] = id;
                    }
                } else if (moveType == 2) {
                    NpcList::ids[NpcList::size++] = id;
                    npc->lastSeenLoop = client::loop;
                    if (Protocol::inboundBuffer->gBits(1) == 1) {
                        dir = Protocol::inboundBuffer->gBits(3);
                        npc->move(2, dir);
                        hasExtended = Protocol::inboundBuffer->gBits(3);
                        npc->move(2, hasExtended);
                    } else {
                        dir = Protocol::inboundBuffer->gBits(3);
                        npc->move(0, dir);
                    }
                    dir = Protocol::inboundBuffer->gBits(1);
                    if (dir == 1) {
                        Protocol::extendedIds[Protocol::extendedCount++] = id;
                    }
                } else if (moveType == 3) {
                    Protocol::removedIds[Protocol::removedCount++] = id;
                }
            }
        }
    }
}

// client!wj.a (I)V
void Protocol::loadAreaNPCs() {
    while (true) {
        if (Protocol::inboundBuffer->availableBits(Protocol::length) >= 27) {
            jint npcIndex = Protocol::inboundBuffer->gBits(15);
            if (npcIndex != 32767) {
                jboolean isNew = false;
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
                jint discardWalk = Protocol::inboundBuffer->gBits(1);
                jint angle = PathingEntity::ANGLES[Protocol::inboundBuffer->gBits(3)];
                if (isNew) {
                    npc->targetAngle = npc->currentAngle = angle;
                }
                jint hasExtended = Protocol::inboundBuffer->gBits(1);
                if (hasExtended == 1) {
                    Protocol::extendedIds[Protocol::extendedCount++] = npcIndex;
                }
                jint dy = Protocol::inboundBuffer->gBits(5);
                npc->setNpcType(NpcTypeList::get(Protocol::inboundBuffer->gBits(14)));
                if (dy > 15) {
                    dy -= 32;
                }
                jint dx = Protocol::inboundBuffer->gBits(5);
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
        Protocol::inboundBuffer->accessBytes();
        return;
    }
}

// client!uc.a (IB)Z
jboolean Protocol::setVerifyId(jint id) {
    Protocol::verifyId = (id + 1) & 0xFFFF;
    Protocol::verifyIdChanged = true;
    return true;
}

// client!fk.c (I)V
void Protocol::transmitVerifyId() {
    Protocol::outboundBuffer->p1isaac(ClientProt::TRANSMITVAR_VERIFYID);
    Protocol::outboundBuffer->p2(Protocol::verifyId);
}

// client!wc.a (Lclient!wa;I)V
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

// client!nm.a (Z)V
void Protocol::handleConnectionLost() {
    if (Protocol::logoutOnDisconnectTimer > 0) {
        LoginManager::processLogout();
    } else {
        Protocol::previousSocket = Protocol::socket;
        Protocol::socket = nullptr;
        client::setGameState(40);
    }
}

// client!fc.a (Lclient!wa;I)Lclient!na;
jvm::Ref<JagString> Protocol::formatChatMessage(jvm::Ref<Buffer> buffer) {
    return Protocol::decodeHuffmanMessage(buffer);
}

// client!uj.a (Lclient!wa;II)Lclient!na;
jvm::Ref<JagString> Protocol::decodeHuffmanMessage(jvm::Ref<Buffer> buffer) {
    try {
        jint msgLen = buffer->gsmarts();
        if (msgLen > 32767) {
            msgLen = 32767;
        }
        jvm::JArray<jbyte> decoded = jvm::JArray<jbyte>(msgLen);
        buffer->offset += WordPack::codec->decode(0, msgLen, decoded, buffer->data, buffer->offset);
        return JagString::decodeString(decoded, msgLen, 0);
    } catch (const jvm::Exception&) {
        return WordPack::CABBAGE;
    }
}

// client!mi.a ([IBLclient!km;[I[I)V
void Protocol::updateNpcSlotAnimations(jvm::JArray<jint> seqIds, jvm::Ref<Npc> npc, jvm::JArray<jint> delays, jvm::JArray<jint> masks) {
    for (jint i = 0; i < masks.length(); i++) {
        jint seqId = masks[i];
        jint mask = seqIds[i];
        jint delay = delays[i];
        for (jint slot = 0; mask != 0 && npc->slotAnimations.length() > slot; slot++) {
            if ((mask & 0x1) != 0) {
                if (seqId == -1) {
                    npc->slotAnimations[slot] = nullptr;
                } else {
                    jvm::Ref<SeqType> seq = SeqTypeList::get(seqId);
                    jvm::Ref<SlotAnimation> slotAnim = npc->slotAnimations[slot];
                    jint exactMove = seq->exactmove;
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

// client!sc.a (IIILclient!km;)V
void Protocol::animateNpc(jint delay, jint animationId, jvm::Ref<Npc> npc) {
    if (npc->seqId == animationId && animationId != -1) {
        jvm::Ref<SeqType> seqType = SeqTypeList::get(animationId);
        jint exactMove = seqType->exactmove;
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
    } else if ((animationId == -1) || (npc->seqId == -1) || ([&]() -> jboolean { jint seq1 = SeqTypeList::get(animationId)->priority; return seq1 >= SeqTypeList::get(npc->seqId)->priority; }())) {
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

// client!sj.a (ILclient!na;)V
void Protocol::saveSettingsCookie(jvm::Ref<JagString> value) {
    client::settings = value;
    if (GameShell::signLink->applet == nullptr) {
        return;
    }
    try {
        jvm::Ref<JagString> prefix = Protocol::COOKIE_PREFIX_KEY->fromParameters(GameShell::signLink->applet);
        jvm::Ref<JagString> host = Protocol::COOKIE_HOST_KEY->fromParameters(GameShell::signLink->applet);
        jvm::Ref<JagString> cookie = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{prefix, Protocol::COOKIE_SETTINGS_PREFIX, value, Protocol::COOKIE_PATH_DOMAIN, host});
        if (value->length() == 0) {
            cookie = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{cookie, Protocol::COOKIE_EXPIRE_IMMEDIATELY});
        } else {
            cookie = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{cookie, Protocol::COOKIE_EXPIRES_PREFIX, DateUtil::getDateString(MonotonicClock::currentTimeMillis() + INT64_C(94608000000)), Protocol::COOKIE_MAX_AGE_PREFIX, JagString::parseLong(INT64_C(94608000))});
        }
        JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Protocol::COOKIE_SET_JS, cookie, Protocol::COOKIE_SUFFIX})->evalInBrowser(GameShell::signLink->applet);
    } catch (const jvm::Throwable&) {
    }
}

// client!rm.a (IBI)V
void Protocol::spawnGroundObject(jint tileX, jint tileY) {
    jvm::Ref<LinkedList> stack = SceneGraph::objStacks[Player::plane][tileY][tileX];
    if (stack == nullptr) {
        SceneGraph::removeObjStack(Player::plane, tileY, tileX);
        return;
    }
    jint bestValue = -99999999;
    jvm::Ref<ObjStackNode> bestNode = nullptr;
    jvm::Ref<ObjStackNode> node;
    for (node = jvm::jcast<ObjStackNode>(stack->head()); node != nullptr; node = jvm::jcast<ObjStackNode>(stack->next())) {
        jvm::Ref<ObjType> objType = ObjTypeList::get(node->value->type);
        jint value = objType->cost;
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
    jlong key = (jlong)((tileX << 7) + tileY + 1610612736);
    SceneGraph::setObjStack(Player::plane, tileY, tileX, SceneGraph::getTileHeight(Player::plane, tileY * 128 + 64, tileX * 128 + 64), bestNode->value, key, secondObj, thirdObj);
}

// client!dh.a (IIII)Lclient!wk;
jvm::Ref<ComponentPointer> Protocol::openTopLevelInterface(jint interfaceId, jint parentComponentId, jint type) {
    jvm::Ref<ComponentPointer> ptr = jvm::jnew<ComponentPointer>();
    ptr->type = type;
    ptr->interfaceId = interfaceId;
    InterfaceList::openInterfaces->put(ptr, (jlong)parentComponentId);
    InterfaceList::resetAnimations(interfaceId);
    jvm::Ref<Component> parent = InterfaceList::getComponent(parentComponentId);
    if (parent != nullptr) {
        InterfaceList::redraw(parent);
    }
    if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
        InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
        Cs1ScriptRunner::pleaseWaitComponent = nullptr;
    }
    jint menuSize = MiniMenu::size;
    jint maxWidth = 0;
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
        for (jint j = 0; j < MiniMenu::size; j++) {
            jint opWidth = Fonts::b12Full->getStringWidth(MiniMenu::getOp(j));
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

// client!ah.b (I)V
void Protocol::processDefaultAction() {
    if ((InterfaceList::clickedInventoryComponent != nullptr) || (Cs1ScriptRunner::draggedComponent != nullptr)) {
        return;
    }
    jint button = Mouse::clickButton;
    jint mouseY = 0;
    jint menuW = 0;
    if (!Cs1ScriptRunner::isMenuOpen) {
        if (button == 1 && MiniMenu::size > 0) {
            jshort action = MiniMenu::actions[MiniMenu::size - 1];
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
    jint menuX = 0;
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
    jint clickX = Mouse::clickX;
    jint clickY = Mouse::clickY;
    jint selectedIdx = -1;
    for (jint idx = 0; idx < MiniMenu::size; idx++) {
        jint entryY = 0;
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
    chatBuffer = jvm::jnew<Buffer>(jvm::JArray<jbyte>(5000));
    outboundBuffer = jvm::jnew<Packet>(5000);
    removedIds = jvm::JArray<jint>(1000);
    extendedIds = jvm::JArray<jint>(2048);
    PACKET_LENGTHS = jvm::JArray<jint>{-1, 0, 8, 0, 2, 0, 0, 0, 0, 12, 0, 1, 0, 3, 7, 0, 15, 6, 0, 0, 4, 7, -2, -1, 2, 0, 2, 8, 0, 0, 0, 0,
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
    buildAreaChunks = jvm::newArray3D<jint>(4, 13, 13);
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
    cameraShakePhase = jvm::JArray<jint>(5);
    ASSISTREQ = JagString::parse(jvm::String(":assistreq:"));
    CLAN_REQUEST_SUFFIX = JagString::parse(jvm::String(":clanreq:"));
    ALLY_REQUEST_SUFFIX = JagString::parse(jvm::String(":allyreq:"));
    IMG1 = JagString::parse(jvm::String("<img=1>"));
}


} // namespace rt4
