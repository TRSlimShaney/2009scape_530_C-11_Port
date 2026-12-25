// rt4/LoginManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LoginManager.h"

#include "rt4/AreaSoundManager.h"
#include "rt4/AudioChannel.h"
#include "rt4/Buffer.h"
#include "rt4/BufferedSocket.h"
#include "rt4/Camera.h"
#include "rt4/ChangeLocRequest.h"
#include "rt4/Cheat.h"
#include "rt4/ClientProt.h"
#include "rt4/CollisionMap.h"
#include "rt4/Component.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/DisplayMode.h"
#include "rt4/FogManager.h"
#include "rt4/Fonts.h"
#include "rt4/GameShell.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/GlobalJsonConfig.h"
#include "rt4/InterfaceList.h"
#include "rt4/Inv.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Keyboard.h"
#include "rt4/LightingManager.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/Map.h"
#include "rt4/MapElementList.h"
#include "rt4/MapList.h"
#include "rt4/MapMarker.h"
#include "rt4/MidiPlayer.h"
#include "rt4/MiniMap.h"
#include "rt4/MiniMenu.h"
#include "rt4/Mouse.h"
#include "rt4/MouseRecorder.h"
#include "rt4/MusicPlayer.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjTypeList.h"
#include "rt4/PadFocus.h"
#include "rt4/Packet.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/Shadow.h"
#include "rt4/ShadowManager.h"
#include "rt4/SignLink.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoundPlayer.h"
#include "rt4/Sprite.h"
#include "rt4/VarpDomain.h"
#include "rt4/WorldList.h"
#include "rt4/WorldMap.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LoginManager ----------------------------------------------------------

jvm::Ref<Packet> LoginManager::buffer;
jvm::Ref<JagString> LoginManager::ZAP;
jvm::Ref<JagString> LoginManager::UNZAP;
jvm::Ref<JagString> LoginManager::UNDERWATER_LOC_PREFIX;
jvm::Ref<JagString> LoginManager::MAP_PREFIX;
jvm::Ref<JagString> LoginManager::LOC_PREFIX;
jvm::Ref<JagString> LoginManager::NPC_PREFIX;
jvm::Ref<JagString> LoginManager::UNDERWATER_MAP_PREFIX;
jvm::Ref<JagString> LoginManager::UNDERSCORE;
jvm::JArray<jint> LoginManager::WALL_ROTATION_FLAGS;
jvm::JArray<jint> LoginManager::decodedNpcRegions;
jvm::Ref<JagString> LoginManager::LABELS_SUFFIX;
jvm::Ref<JagString> LoginManager::COMPLETE_PERCENT;
jint LoginManager::hopStep = 0;
jboolean LoginManager::pingFailed = false;
jint LoginManager::hopTime = 0;
jint LoginManager::reply = -2;
jint LoginManager::loops = 0;
jint LoginManager::step = 0;
jint LoginManager::disallowResult = -1;
jint LoginManager::errors = 0;
jint LoginManager::hopLoops = 0;
jint LoginManager::hopErrors = 0;
jlong LoginManager::serverKey = INT64_C(0);
jint LoginManager::loginType = -1;
jint LoginManager::staffModLevel = 0;
jint LoginManager::blackmarks = 0;
jboolean LoginManager::playerUnderage = false;
jboolean LoginManager::parentalChatConsent = false;
jboolean LoginManager::playerMember = false;
jboolean LoginManager::mapMembers = false;
jboolean LoginManager::mapQuickChat = false;
jboolean LoginManager::parentalAdvertConsent = false;
jvm::JArray<jvm::JArray<jbyte> > LoginManager::mapFilesBuffer;
jvm::JArray<jvm::JArray<jbyte> > LoginManager::locationMapFilesBuffer;
jvm::JArray<jint> LoginManager::underWaterLocationsMapFileIds;
jvm::JArray<jvm::JArray<jbyte> > LoginManager::npcSpawnsFilesBuffer;
jvm::JArray<jint> LoginManager::mapFileIds;
jvm::JArray<jvm::JArray<jbyte> > LoginManager::underWaterMapFilesBuffer;
jvm::JArray<jvm::JArray<jint> > LoginManager::regionsXteaKeys;
jvm::JArray<jint> LoginManager::regionBitPacked;
jvm::JArray<jint> LoginManager::npcSpawnsFileIds;
jvm::JArray<jint> LoginManager::underWaterMapFileIds;
jvm::JArray<jint> LoginManager::locationsMapFileIds;
jvm::JArray<jvm::JArray<jbyte> > LoginManager::underWaterLocationsMapFilesBuffer;
jvm::Ref<Map> LoginManager::map;
jvm::Ref<MapElementList> LoginManager::mapElementList;
jint LoginManager::mapFlagX = 0;
jint LoginManager::mapFlagY = 0;
jint LoginManager::ticksSinceLastPacket = 0;
jint LoginManager::mapFilesMissingCount = 0;
jint LoginManager::loadingScreenState = 0;
jboolean LoginManager::glModelsInvalidated = false;
jint LoginManager::decodedNpcRegionCount = 0;
jint LoginManager::loginScreenId;
jvm::Ref<Sprite> LoginManager::menuSideFillSprite;
jvm::Ref<Sprite> LoginManager::menuHeaderFillSprite;
jvm::Ref<Sprite> LoginManager::menuHeaderEdgeSprite;
jvm::Ref<Sprite> LoginManager::menuBottomEdgeSprite;
jvm::Ref<Sprite> LoginManager::menuBottomFillSprite;
jvm::Ref<Component> LoginManager::tooltipComponent;
jint LoginManager::menuHighlightTextColor;
jint LoginManager::menuTextColor;
jint LoginManager::menuFillColor;
jint LoginManager::menuFillTransparency;
jint LoginManager::menuHighlightColor;
jint LoginManager::menuHighlightTransparency;
jint LoginManager::menuHeaderFillSpriteId;
jint LoginManager::menuBottomFillSpriteId;
jint LoginManager::menuHeaderEdgeSpriteId;
jint LoginManager::menuSideFillSpriteId;
jint LoginManager::menuBottomEdgeSpriteId;
jint LoginManager::missingLocModelCount = 0;

LoginManager::LoginManager() {
}

LoginManager::~LoginManager() {
}

// client!dm.d (I)V
void LoginManager::clear() {
    LoginManager::pingFailed = false;
    LoginManager::hopTime = 0;
    LoginManager::reply = -3;
    LoginManager::loops = 0;
    LoginManager::step = 1;
    LoginManager::errors = 0;
    LoginManager::disallowResult = -1;
}

// client!ch.b (B)V
void LoginManager::loopAuto() {
    if (LoginManager::hopStep == 0) {
        return;
    }
    try {
        if (++LoginManager::hopLoops > 1500) {
            if (Protocol::socket != nullptr) {
                Protocol::socket->close();
                Protocol::socket = nullptr;
            }
            if (LoginManager::hopErrors >= 1) {
                LoginManager::reply = -5;
                LoginManager::hopStep = 0;
                return;
            }
            LoginManager::hopLoops = 0;
            LoginManager::hopErrors++;
            LoginManager::hopStep = 1;
            if (client::worldListPort == client::worldListDefaultPort) {
                client::worldListPort = client::worldListAlternatePort;
            } else {
                client::worldListPort = client::worldListDefaultPort;
            }
        }
        if (LoginManager::hopStep == 1) {
            Protocol::socketRequest = GameShell::signLink->openSocket(client::worldListHostname, client::worldListPort);
            LoginManager::hopStep = 2;
        }
        jint response = 0;
        if (LoginManager::hopStep == 2) {
            if (Protocol::socketRequest->status == 2) {
                throw jvm::IOException();
            }
            if (Protocol::socketRequest->status != 1) {
                return;
            }
            Protocol::socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::socketRequest = nullptr;
            Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            response = Protocol::socket->read();
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            if (response != 101) {
                LoginManager::reply = response;
                LoginManager::hopStep = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            LoginManager::hopStep = 3;
        }
        if (LoginManager::hopStep == 3) {
            if (Protocol::socket->available() < 2) {
                return;
            }
            response = [&]() -> jint { jint seq1 = Protocol::socket->read() << 8; return (seq1) | Protocol::socket->read(); }();
            WorldList::hopWorld(response);
            if (Player::worldId == -1) {
                LoginManager::hopStep = 0;
                LoginManager::reply = 6;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            LoginManager::hopStep = 0;
            Protocol::socket->close();
            Protocol::socket = nullptr;
            LoginManager::clear();
        }
    } catch (const jvm::IOException&) {
        if (Protocol::socket != nullptr) {
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
        if (LoginManager::hopErrors < 1) {
            if (client::worldListPort == client::worldListDefaultPort) {
                client::worldListPort = client::worldListAlternatePort;
            } else {
                client::worldListPort = client::worldListDefaultPort;
            }
            LoginManager::hopStep = 1;
            LoginManager::hopLoops = 0;
            LoginManager::hopErrors++;
        } else {
            LoginManager::reply = -4;
            LoginManager::hopStep = 0;
        }
    }
}

// client!ri.a (B)V
void LoginManager::loop() {
    if ((LoginManager::step == 0) || (LoginManager::step == 5)) {
        return;
    }
    try {
        if (++LoginManager::loops > 2000) {
            if (Protocol::socket != nullptr) {
                Protocol::socket->close();
                Protocol::socket = nullptr;
            }
            if (LoginManager::errors >= 1) {
                LoginManager::reply = -5;
                LoginManager::step = 0;
                return;
            }
            LoginManager::loops = 0;
            if (client::port == client::defaultPort) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
            LoginManager::step = 1;
            LoginManager::errors++;
        }
        if (LoginManager::step == 1) {
            if (GlobalJsonConfig::instance != nullptr) {
                client::hostname = GlobalJsonConfig::instance->ip_management;
                client::port = GlobalJsonConfig::instance->server_port + client::worldListId;
            }
            Protocol::socketRequest = GameShell::signLink->openSocket(client::hostname, client::port);
            LoginManager::step = 2;
        }
        if (LoginManager::step == 2) {
            if (Protocol::socketRequest->status == 2) {
                throw jvm::IOException();
            }
            if (Protocol::socketRequest->status != 1) {
                return;
            }
            Protocol::socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::socketRequest = nullptr;
            jlong encodedName = Player::name37 = Player::usernameInput->encode37();
            Protocol::outboundBuffer->offset = 0;
            Protocol::outboundBuffer->p1(14);
            jint nameHash = (jint)((encodedName >> 16) & INT64_C(31));
            Protocol::outboundBuffer->p1(nameHash);
            Protocol::socket->write(Protocol::outboundBuffer->data, 2);
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            jint response = Protocol::socket->read();
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            if (response != 0) {
                LoginManager::reply = response;
                LoginManager::step = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            LoginManager::step = 3;
        }
        if (LoginManager::step == 3) {
            if (Protocol::socket->available() < 8) {
                return;
            }
            Protocol::socket->read(0, 8, Protocol::inboundBuffer->data);
            Protocol::inboundBuffer->offset = 0;
            LoginManager::serverKey = Protocol::inboundBuffer->g8();
            jvm::JArray<jint> key = jvm::JArray<jint>(4);
            Protocol::outboundBuffer->offset = 0;
            key[2] = (jint)(LoginManager::serverKey >> 32);
            key[3] = (jint)LoginManager::serverKey;
            key[1] = jvm::d2i((jvm::mathRandom() * 9.9999999E7));
            key[0] = jvm::d2i((jvm::mathRandom() * 9.9999999E7));
            Protocol::outboundBuffer->p1(10);
            Protocol::outboundBuffer->p4(key[0]);
            Protocol::outboundBuffer->p4(key[1]);
            Protocol::outboundBuffer->p4(key[2]);
            Protocol::outboundBuffer->p4(key[3]);
            Protocol::outboundBuffer->p8(Player::usernameInput->encode37());
            Protocol::outboundBuffer->pjstr(Player::password);
            if (GlobalConfig::LOGIN_EXTRA_INFO) {
                Protocol::outboundBuffer->pjstr(JagString::parse(jvm::String("")));
                Protocol::outboundBuffer->pjstr(JagString::parse(jvm::String("")));
                Protocol::outboundBuffer->pjstr(JagString::parse(jvm::String("")));
            }
            Protocol::outboundBuffer->rsaenc(GlobalConfig::RSA_EXPONENT, GlobalConfig::RSA_MODULUS);
            LoginManager::buffer->offset = 0;
            if (client::gameState == 40) {
                LoginManager::buffer->p1(18);
            } else {
                LoginManager::buffer->p1(16);
            }
            jint offset = 0;
            if (GlobalConfig::LOGIN_FAKE_IDX28) {
                offset = 4;
            }
            LoginManager::buffer->p2(Protocol::outboundBuffer->offset + Buffer::gjstrlen(client::settings) + (159 + offset));
            LoginManager::buffer->p4(530);
            LoginManager::buffer->p1(LoginManager::loginType);
            LoginManager::buffer->p1(client::advertSuppressed ? 1 : 0);
            LoginManager::buffer->p1(1);
            LoginManager::buffer->p1(DisplayMode::getWindowMode());
            LoginManager::buffer->p2(GameShell::canvasWidth);
            LoginManager::buffer->p2(GameShell::canvasHeight);
            LoginManager::buffer->p1(Preferences::antiAliasingMode);
            client::writeUid(LoginManager::buffer);
            LoginManager::buffer->pjstr(client::settings);
            LoginManager::buffer->p4(client::affiliate);
            LoginManager::buffer->p4(Preferences::toInt());
            Preferences::sentToServer = true;
            LoginManager::buffer->p2(Protocol::verifyId);
            LoginManager::buffer->p4(client::js5Archive0->getChecksum());
            LoginManager::buffer->p4(client::js5Archive1->getChecksum());
            LoginManager::buffer->p4(client::js5Archive2->getChecksum());
            LoginManager::buffer->p4(client::js5Archive3->getChecksum());
            LoginManager::buffer->p4(client::js5Archive4->getChecksum());
            LoginManager::buffer->p4(client::js5Archive5->getChecksum());
            LoginManager::buffer->p4(client::js5Archive6->getChecksum());
            LoginManager::buffer->p4(client::js5Archive7->getChecksum());
            LoginManager::buffer->p4(client::js5Archive8->getChecksum());
            LoginManager::buffer->p4(client::js5Archive9->getChecksum());
            LoginManager::buffer->p4(client::js5Archive10->getChecksum());
            LoginManager::buffer->p4(client::js5Archive11->getChecksum());
            LoginManager::buffer->p4(client::js5Archive12->getChecksum());
            LoginManager::buffer->p4(client::js5Archive13->getChecksum());
            LoginManager::buffer->p4(client::js5Archive14->getChecksum());
            LoginManager::buffer->p4(client::js5Archive15->getChecksum());
            LoginManager::buffer->p4(client::js5Archive16->getChecksum());
            LoginManager::buffer->p4(client::js5Archive17->getChecksum());
            LoginManager::buffer->p4(client::js5Archive18->getChecksum());
            LoginManager::buffer->p4(client::js5Archive19->getChecksum());
            LoginManager::buffer->p4(client::js5Archive20->getChecksum());
            LoginManager::buffer->p4(client::js5Archive21->getChecksum());
            LoginManager::buffer->p4(client::js5Archive22->getChecksum());
            LoginManager::buffer->p4(client::js5Archive23->getChecksum());
            LoginManager::buffer->p4(client::js5Archive24->getChecksum());
            LoginManager::buffer->p4(client::js5Archive25->getChecksum());
            LoginManager::buffer->p4(client::js5Archive26->getChecksum());
            LoginManager::buffer->p4(client::js5Archive27->getChecksum());
            if (GlobalConfig::LOGIN_FAKE_IDX28) {
                LoginManager::buffer->p4(0);
            }
            LoginManager::buffer->pdata(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            Protocol::socket->write(LoginManager::buffer->data, LoginManager::buffer->offset);
            Protocol::outboundBuffer->setKey(key);
            for (jint i = 0; i < 4; i++) {
                key[i] += 50;
            }
            Protocol::inboundBuffer->setKey(key);
            LoginManager::step = 4;
        }
        if (LoginManager::step == 4) {
            if (Protocol::socket->available() < 1) {
                return;
            }
            jint reply = Protocol::socket->read();
            if (reply == 21) {
                LoginManager::step = 7;
            } else if (reply == 29) {
                LoginManager::step = 10;
            } else if (reply == 1) {
                LoginManager::step = 5;
                LoginManager::reply = reply;
                return;
            } else if (reply == 2) {
                LoginManager::step = 8;
            } else if (reply == 15) {
                LoginManager::step = 0;
                LoginManager::reply = reply;
                return;
            } else if (reply == 23 && LoginManager::errors < 1) {
                LoginManager::step = 1;
                LoginManager::errors++;
                LoginManager::loops = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            } else {
                LoginManager::reply = reply;
                LoginManager::step = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
        }
        if (LoginManager::step == 6) {
            Protocol::outboundBuffer->offset = 0;
            Protocol::outboundBuffer->p1isaac(17);
            Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            LoginManager::step = 4;
            return;
        }
        if (LoginManager::step == 7) {
            if (Protocol::socket->available() >= 1) {
                LoginManager::hopTime = (Protocol::socket->read() + 3) * 60;
                LoginManager::step = 0;
                LoginManager::reply = 21;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            return;
        }
        if (LoginManager::step == 10) {
            if (Protocol::socket->available() >= 1) {
                LoginManager::disallowResult = Protocol::socket->read();
                LoginManager::step = 0;
                LoginManager::reply = 29;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            return;
        }
        if (LoginManager::step == 8) {
            if (Protocol::socket->available() < 14) {
                return;
            }
            Protocol::socket->read(0, 14, Protocol::inboundBuffer->data);
            Protocol::inboundBuffer->offset = 0;
            LoginManager::staffModLevel = Protocol::inboundBuffer->g1();
            LoginManager::blackmarks = Protocol::inboundBuffer->g1();
            LoginManager::playerUnderage = Protocol::inboundBuffer->g1() == 1;
            LoginManager::parentalChatConsent = Protocol::inboundBuffer->g1() == 1;
            LoginManager::parentalAdvertConsent = Protocol::inboundBuffer->g1() == 1;
            LoginManager::mapQuickChat = Protocol::inboundBuffer->g1() == 1;
            MouseRecorder::enabled = Protocol::inboundBuffer->g1() == 1;
            PlayerList::selfId = Protocol::inboundBuffer->g2();
            LoginManager::playerMember = Protocol::inboundBuffer->g1() == 1;
            LoginManager::mapMembers = Protocol::inboundBuffer->g1() == 1;
            LocTypeList::setAllowMembers(LoginManager::mapMembers);
            ObjTypeList::setAllowMembers(LoginManager::mapMembers);
            if (!client::advertSuppressed) {
                if ((LoginManager::playerUnderage && !LoginManager::parentalAdvertConsent) || LoginManager::playerMember) {
                    try {
                        LoginManager::ZAP->browserControlCall(GameShell::signLink->applet);
                    } catch (const jvm::Throwable&) {
                    }
                } else {
                    try {
                        LoginManager::UNZAP->browserControlCall(GameShell::signLink->applet);
                    } catch (const jvm::Throwable&) {
                    }
                }
            }
            Protocol::opcode = Protocol::inboundBuffer->g1isaac();
            Protocol::length = Protocol::inboundBuffer->g2();
            LoginManager::step = 9;
        }
        if (LoginManager::step == 9) {
            if (Protocol::socket->available() < Protocol::length) {
                return;
            }
            Protocol::inboundBuffer->offset = 0;
            Protocol::socket->read(0, Protocol::length, Protocol::inboundBuffer->data);
            LoginManager::reply = 2;
            LoginManager::step = 0;
            client::resetGameSessionState();
            SceneGraph::centralZoneX = -1;
            Protocol::readRebuildPacket(false);
            Protocol::opcode = -1;
        }
    } catch (const jvm::IOException&) {
        if (Protocol::socket != nullptr) {
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
        if (LoginManager::errors >= 1) {
            LoginManager::step = 0;
            LoginManager::reply = -4;
        } else {
            LoginManager::step = 1;
            LoginManager::loops = 0;
            LoginManager::errors++;
            if (client::defaultPort == client::port) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
        }
    }
}

// client!p.a (I)V
void LoginManager::continueDelayedLogin() {
    if (LoginManager::step == 5) {
        LoginManager::step = 6;
    }
}

// client!se.a (Lclient!na;Lclient!na;IB)V
void LoginManager::startLogin(jvm::Ref<JagString> username, jvm::Ref<JagString> password, jint authType) {
    Player::password = password;
    LoginManager::loginType = authType;
    Player::usernameInput = username;
    if (Player::usernameInput->strEquals(JagString::EMPTY) || Player::password->strEquals(JagString::EMPTY)) {
        LoginManager::reply = 3;
    } else if (Player::worldId == -1) {
        LoginManager::hopLoops = 0;
        LoginManager::hopErrors = 0;
        LoginManager::reply = -3;
        LoginManager::hopStep = 1;
        jvm::Ref<Buffer> hopBuffer = jvm::jnew<Buffer>(128);
        hopBuffer->p1(10);
        hopBuffer->p2(jvm::d2i((jvm::mathRandom() * 99999.0)));
        hopBuffer->p2(530);
        hopBuffer->p8(Player::usernameInput->encode37());
        hopBuffer->p4(jvm::d2i((jvm::mathRandom() * 9.9999999E7)));
        hopBuffer->pjstr(Player::password);
        hopBuffer->p4(jvm::d2i((jvm::mathRandom() * 9.9999999E7)));
        hopBuffer->rsaenc(GlobalConfig::RSA_EXPONENT, GlobalConfig::RSA_MODULUS);
        Protocol::outboundBuffer->offset = 0;
        Protocol::outboundBuffer->p1(210);
        Protocol::outboundBuffer->p1(hopBuffer->offset);
        Protocol::outboundBuffer->pdata(hopBuffer->data, hopBuffer->offset);
    } else {
        LoginManager::clear();
    }
}

// client!ca.h (I)V
void LoginManager::setupLoadingScreenRegion() {
    jint zoneX = (Camera::renderX >> 10) + (Camera::originX >> 3);
    jint zoneY = (Camera::renderY >> 10) + (Camera::originY >> 3);
    LoginManager::locationMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(18);
    LoginManager::underWaterLocationsMapFileIds = jvm::JArray<jint>(18);
    LoginManager::npcSpawnsFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(18);
    LoginManager::mapFileIds = jvm::JArray<jint>(18);
    LoginManager::regionsXteaKeys = jvm::newArray2D<jint>(18, 4);
    LoginManager::underWaterMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(18);
    LoginManager::regionBitPacked = jvm::JArray<jint>(18);
    LoginManager::mapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(18);
    LoginManager::npcSpawnsFileIds = jvm::JArray<jint>(18);
    LoginManager::underWaterMapFileIds = jvm::JArray<jint>(18);
    LoginManager::locationsMapFileIds = jvm::JArray<jint>(18);
    LoginManager::underWaterLocationsMapFilesBuffer = jvm::JArray<jvm::JArray<jbyte> >(18);
    jint regionIndex = 0;
    jint regionX = 0;
    for (regionX = (zoneX - 6) / 8; regionX <= (zoneX + 6) / 8; regionX++) {
        for (jint regionY = (zoneY - 6) / 8; regionY <= (zoneY + 6) / 8; regionY++) {
            jint packedRegion = (regionX << 8) + regionY;
            LoginManager::regionBitPacked[regionIndex] = packedRegion;
            LoginManager::mapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::MAP_PREFIX, JagString::parseInt(regionX), LoginManager::UNDERSCORE, JagString::parseInt(regionY)}));
            LoginManager::locationsMapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::LOC_PREFIX, JagString::parseInt(regionX), LoginManager::UNDERSCORE, JagString::parseInt(regionY)}));
            LoginManager::npcSpawnsFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::NPC_PREFIX, JagString::parseInt(regionX), LoginManager::UNDERSCORE, JagString::parseInt(regionY)}));
            LoginManager::underWaterMapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::UNDERWATER_MAP_PREFIX, JagString::parseInt(regionX), LoginManager::UNDERSCORE, JagString::parseInt(regionY)}));
            LoginManager::underWaterLocationsMapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::UNDERWATER_LOC_PREFIX, JagString::parseInt(regionX), LoginManager::UNDERSCORE, JagString::parseInt(regionY)}));
            if (LoginManager::npcSpawnsFileIds[regionIndex] == -1) {
                LoginManager::mapFileIds[regionIndex] = -1;
                LoginManager::locationsMapFileIds[regionIndex] = -1;
                LoginManager::underWaterMapFileIds[regionIndex] = -1;
                LoginManager::underWaterLocationsMapFileIds[regionIndex] = -1;
            }
            regionIndex++;
        }
    }
    for (regionX = regionIndex; regionX < LoginManager::npcSpawnsFileIds.length(); regionX++) {
        LoginManager::npcSpawnsFileIds[regionX] = -1;
        LoginManager::mapFileIds[regionX] = -1;
        LoginManager::locationsMapFileIds[regionX] = -1;
        LoginManager::underWaterMapFileIds[regionX] = -1;
        LoginManager::underWaterLocationsMapFileIds[regionX] = -1;
    }
    LoginManager::loadRegion(0, zoneY, zoneX, 8, true, 8);
}

// client!wj.b (B)V
void LoginManager::processLogout() {
    if (Protocol::socket != nullptr) {
        Protocol::socket->close();
        Protocol::socket = nullptr;
    }
    client::unload();
    SceneGraph::clear();
    jint i = 0;
    for (i = 0; i < 4; i++) {
        PathFinder::collisionMaps[i]->clear();
    }
    WorldMap::clear(false);
    (void)0;
    MidiPlayer::playFadeOut();
    MidiPlayer::jingle = false;
    MusicPlayer::groupId = -1;
    AreaSoundManager::clear(true);
    SceneGraph::dynamicMapRegion = false;
    Camera::originY = 0;
    SceneGraph::centralZoneX = 0;
    SceneGraph::centralZoneY = 0;
    Camera::originX = 0;
    for (i = 0; i < MiniMap::hintMapMarkers.length(); i++) {
        MiniMap::hintMapMarkers[i] = nullptr;
    }
    PlayerList::size = 0;
    NpcList::size = 0;
    for (i = 0; i < 2048; i++) {
        PlayerList::players[i] = nullptr;
        PlayerList::appearanceCache[i] = nullptr;
    }
    for (i = 0; i < 32768; i++) {
        NpcList::npcs[i] = nullptr;
    }
    for (jint level = 0; level < 4; level++) {
        for (jint x = 0; x < 104; x++) {
            for (jint y = 0; y < 104; y++) {
                SceneGraph::objStacks[level][x][y] = nullptr;
            }
        }
    }
    Camera::resetCameraEffects();
    Protocol::verifyId = 0;
    VarpDomain::reset();
    InterfaceList::resetToLoginScreen(true);
    (void)0;
}

// client!k.a (IIIIZIZ)V
void LoginManager::loadRegion(jint plane, jint zoneY, jint zoneX, jint localTileY, jboolean fromLogin, jint localTileX) {
    if (SceneGraph::centralZoneX == zoneX && zoneY == SceneGraph::centralZoneY && ((SceneGraph::centralPlane == plane) || SceneGraph::allLevelsAreVisible())) {
        return;
    }
    SceneGraph::centralZoneX = zoneX;
    SceneGraph::centralZoneY = zoneY;
    SceneGraph::centralPlane = plane;
    if (SceneGraph::allLevelsAreVisible()) {
        SceneGraph::centralPlane = 0;
    }
    if (fromLogin) {
        client::setGameState(28);
    } else {
        client::setGameState(25);
    }
    Fonts::drawTextOnScreen(true, LocalizedText::LOADING);
    jint prevOriginY = Camera::originY;
    jint prevOriginX = Camera::originX;
    Camera::originY = zoneY * 8 - 48;
    Camera::originX = (zoneX - 6) * 8;
    LoginManager::map = MapList::getContainingSource(SceneGraph::centralZoneX * 8, SceneGraph::centralZoneY * 8);
    jint deltaY = Camera::originY - prevOriginY;
    jint deltaX = Camera::originX - prevOriginX;
    LoginManager::mapElementList = nullptr;
    jint i = 0;
    jvm::Ref<Npc> npc;
    jint j = 0;
    if (fromLogin) {
        NpcList::size = 0;
        for (i = 0; i < 32768; i++) {
            npc = NpcList::npcs[i];
            if (npc != nullptr) {
                npc->xFine -= deltaX * 128;
                npc->yFine -= deltaY * 128;
                if (npc->xFine >= 0 && npc->xFine <= 13184 && npc->yFine >= 0 && npc->yFine <= 13184) {
                    for (j = 0; j < 10; j++) {
                        npc->movementQueueX[j] -= deltaX;
                        npc->movementQueueY[j] -= deltaY;
                    }
                    NpcList::ids[NpcList::size++] = i;
                } else {
                    NpcList::npcs[i]->setNpcType(nullptr);
                    NpcList::npcs[i] = nullptr;
                }
            }
        }
    } else {
        for (i = 0; i < 32768; i++) {
            npc = NpcList::npcs[i];
            if (npc != nullptr) {
                for (j = 0; j < 10; j++) {
                    npc->movementQueueX[j] -= deltaX;
                    npc->movementQueueY[j] -= deltaY;
                }
                npc->xFine -= deltaX * 128;
                npc->yFine -= deltaY * 128;
            }
        }
    }
    for (i = 0; i < 2048; i++) {
        jvm::Ref<Player> player = PlayerList::players[i];
        if (player != nullptr) {
            for (j = 0; j < 10; j++) {
                player->movementQueueX[j] -= deltaX;
                player->movementQueueY[j] -= deltaY;
            }
            player->xFine -= deltaX * 128;
            player->yFine -= deltaY * 128;
        }
    }
    Player::plane = plane;
    PlayerList::self->teleport(localTileX, false, localTileY);
    jbyte xEnd = (jbyte)104;
    jbyte xStart = (jbyte)0;
    jbyte yStart = (jbyte)0;
    jbyte yStep = (jbyte)1;
    jbyte yEnd = (jbyte)104;
    jbyte xStep = (jbyte)1;
    if (deltaY < 0) {
        yStep = (jbyte)-1;
        yEnd = (jbyte)-1;
        yStart = (jbyte)103;
    }
    if (deltaX < 0) {
        xStep = (jbyte)-1;
        xStart = (jbyte)103;
        xEnd = (jbyte)-1;
    }
    for (jint x = (jint)xStart; x != xEnd; x += xStep) {
        for (jint y = (jint)yStart; y != yEnd; y += yStep) {
            jint srcX = deltaX + x;
            jint srcY = y + deltaY;
            for (jint level = 0; level < 4; level++) {
                if (srcX >= 0 && srcY >= 0 && srcX < 104 && srcY < 104) {
                    SceneGraph::objStacks[level][x][y] = SceneGraph::objStacks[level][srcX][srcY];
                } else {
                    SceneGraph::objStacks[level][x][y] = nullptr;
                }
            }
        }
    }
    for (jvm::Ref<ChangeLocRequest> locRequest = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->head()); locRequest != nullptr; locRequest = jvm::jcast<ChangeLocRequest>(ChangeLocRequest::queue->next())) {
        locRequest->y -= deltaY;
        locRequest->x -= deltaX;
        if ((locRequest->x < 0) || (locRequest->y < 0) || (locRequest->x >= 104) || (locRequest->y >= 104)) {
            locRequest->unlink();
        }
    }
    if (fromLogin) {
        Camera::renderX -= deltaX * 128;
        Camera::renderY -= deltaY * 128;
        Camera::lockedTargetY -= deltaY;
        Camera::lockedLookAtX -= deltaX;
        Camera::lockedLookAtY -= deltaY;
        Camera::lockedTargetX -= deltaX;
    } else {
        Camera::cameraType = 1;
    }
    SoundPlayer::size = 0;
    if (LoginManager::mapFlagX != 0) {
        LoginManager::mapFlagY -= deltaY;
        LoginManager::mapFlagX -= deltaX;
    }
    if (GlRenderer::enabled && fromLogin && ((jvm::iabs(deltaX) > 104) || (jvm::iabs(deltaY) > 104))) {
        FogManager::setInstantFade();
    }
    LightingManager::minimapRenderedPlane = -1;
    SceneGraph::spotanims->clear();
    SceneGraph::projectiles->clear();
}

// client!dh.a (Z)V
void LoginManager::reconnect() {
    Protocol::outboundBuffer->offset = 0;
    Protocol::opcode3 = -1;
    Cs1ScriptRunner::isMenuOpen = false;
    Protocol::length = 0;
    LoginManager::mapFlagX = 0;
    MiniMenu::size = 0;
    Protocol::opcode2 = -1;
    MiniMap::state = 0;
    Player::rebootTimer = 0;
    Protocol::opcode4 = -1;
    Protocol::inboundBuffer->offset = 0;
    LoginManager::ticksSinceLastPacket = 0;
    Protocol::opcode = -1;
    jint i = 0;
    for (i = 0; i < PlayerList::players.length(); i++) {
        if (PlayerList::players[i] != nullptr) {
            PlayerList::players[i]->faceEntity = -1;
        }
    }
    for (i = 0; i < NpcList::npcs.length(); i++) {
        if (NpcList::npcs[i] != nullptr) {
            NpcList::npcs[i]->faceEntity = -1;
        }
    }
    Inv::clear();
    Camera::cameraType = 1;
    client::setGameState(30);
    for (i = 0; i < 100; i++) {
        InterfaceList::rectangleDirty[i] = true;
    }
    ClientProt::sendWindowDetails();
}

// client!ca.a (ZI)V
void LoginManager::readStaticLocs(jboolean underwater) {
    jint regionCount = LoginManager::mapFilesBuffer.length();
    jvm::JArray<jvm::JArray<jbyte> > locFiles;
    if (GlRenderer::enabled && underwater) {
        locFiles = LoginManager::underWaterLocationsMapFilesBuffer;
    } else {
        locFiles = LoginManager::locationMapFilesBuffer;
    }
    for (jint i = 0; i < regionCount; i++) {
        jvm::JArray<jbyte> locData = locFiles[i];
        if (locData != nullptr) {
            jint baseX = (LoginManager::regionBitPacked[i] >> 8) * 64 - Camera::originX;
            jint baseY = (LoginManager::regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
            client::audioLoop();
            SceneGraph::readLocs(baseX, underwater, locData, baseY, PathFinder::collisionMaps);
        }
    }
}

// client!gd.c (I)V
void LoginManager::rebuildMap() {
    ClientProt::ping(false);
    LoginManager::mapFilesMissingCount = 0;
    jboolean fileExists = true;
    jint id = 0;
    for (id = 0; id < LoginManager::mapFilesBuffer.length(); id++) {
        if (LoginManager::mapFileIds[id] != -1 && LoginManager::mapFilesBuffer[id] == nullptr) {
            LoginManager::mapFilesBuffer[id] = client::js5Archive5->fetchFile(LoginManager::mapFileIds[id], 0);
            if (LoginManager::mapFilesBuffer[id] == nullptr) {
                LoginManager::mapFilesMissingCount++;
                fileExists = false;
            }
        }
        if (LoginManager::locationsMapFileIds[id] != -1 && LoginManager::locationMapFilesBuffer[id] == nullptr) {
            LoginManager::locationMapFilesBuffer[id] = client::js5Archive5->fetchFile(LoginManager::locationsMapFileIds[id], LoginManager::regionsXteaKeys[id], 0);
            if (LoginManager::locationMapFilesBuffer[id] == nullptr) {
                fileExists = false;
                LoginManager::mapFilesMissingCount++;
            }
        }
        if (GlRenderer::enabled) {
            if (LoginManager::underWaterMapFileIds[id] != -1 && LoginManager::underWaterMapFilesBuffer[id] == nullptr) {
                LoginManager::underWaterMapFilesBuffer[id] = client::js5Archive5->fetchFile(LoginManager::underWaterMapFileIds[id], 0);
                if (LoginManager::underWaterMapFilesBuffer[id] == nullptr) {
                    fileExists = false;
                    LoginManager::mapFilesMissingCount++;
                }
            }
            if (LoginManager::underWaterLocationsMapFileIds[id] != -1 && LoginManager::underWaterLocationsMapFilesBuffer[id] == nullptr) {
                LoginManager::underWaterLocationsMapFilesBuffer[id] = client::js5Archive5->fetchFile(LoginManager::underWaterLocationsMapFileIds[id], 0);
                if (LoginManager::underWaterLocationsMapFilesBuffer[id] == nullptr) {
                    LoginManager::mapFilesMissingCount++;
                    fileExists = false;
                }
            }
        }
        if (LoginManager::npcSpawnsFileIds != nullptr && LoginManager::npcSpawnsFilesBuffer[id] == nullptr && LoginManager::npcSpawnsFileIds[id] != -1) {
            LoginManager::npcSpawnsFilesBuffer[id] = client::js5Archive5->fetchFile(LoginManager::npcSpawnsFileIds[id], LoginManager::regionsXteaKeys[id], 0);
            if (LoginManager::npcSpawnsFilesBuffer[id] == nullptr) {
                LoginManager::mapFilesMissingCount++;
                fileExists = false;
            }
        }
    }
    if (LoginManager::mapElementList == nullptr) {
        if ((LoginManager::map == nullptr) || !client::js5Archive23->isGroupNameValid(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::map->group, LoginManager::LABELS_SUFFIX}))) {
            LoginManager::mapElementList = jvm::jnew<MapElementList>(0);
        } else if (client::js5Archive23->isGroupReady(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::map->group, LoginManager::LABELS_SUFFIX}))) {
            LoginManager::mapElementList = MapElementList::create(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::map->group, LoginManager::LABELS_SUFFIX}), client::js5Archive23);
        } else {
            fileExists = false;
            LoginManager::mapFilesMissingCount++;
        }
    }
    if (!fileExists) {
        LoginManager::loadingScreenState = 1;
        return;
    }
    LoginManager::missingLocModelCount = 0;
    fileExists = true;
    jint chunkX = 0;
    jint chunkY = 0;
    for (id = 0; id < LoginManager::mapFilesBuffer.length(); id++) {
        jvm::JArray<jbyte> locData = LoginManager::locationMapFilesBuffer[id];
        if (locData != nullptr) {
            chunkY = (LoginManager::regionBitPacked[id] & 0xFF) * 64 - Camera::originY;
            chunkX = (LoginManager::regionBitPacked[id] >> 8) * 64 - Camera::originX;
            if (SceneGraph::dynamicMapRegion) {
                chunkY = 10;
                chunkX = 10;
            }
            fileExists &= LoginManager::areLocModelsReady(chunkX, chunkY, locData);
        }
        if (GlRenderer::enabled) {
            locData = LoginManager::underWaterLocationsMapFilesBuffer[id];
            if (locData != nullptr) {
                chunkX = (LoginManager::regionBitPacked[id] >> 8) * 64 - Camera::originX;
                chunkY = (LoginManager::regionBitPacked[id] & 0xFF) * 64 - Camera::originY;
                if (SceneGraph::dynamicMapRegion) {
                    chunkY = 10;
                    chunkX = 10;
                }
                fileExists &= LoginManager::areLocModelsReady(chunkX, chunkY, locData);
            }
        }
    }
    if (!fileExists) {
        LoginManager::loadingScreenState = 2;
        return;
    }
    if (LoginManager::loadingScreenState != 0) {
        Fonts::drawTextOnScreen(true, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::LOADING, LoginManager::COMPLETE_PERCENT}));
    }
    client::audioLoop();
    client::unload();
    jboolean hasUnderWaterMap = false;
    jint i = 0;
    if (GlRenderer::enabled && Preferences::highWaterDetail) {
        for (i = 0; i < LoginManager::mapFilesBuffer.length(); i++) {
            if ((LoginManager::underWaterLocationsMapFilesBuffer[i] != nullptr) || (LoginManager::underWaterMapFilesBuffer[i] != nullptr)) {
                hasUnderWaterMap = true;
                break;
            }
        }
    }
    SceneGraph::init(GlRenderer::enabled ? GlobalConfig::TILE_DISTANCE : 25, hasUnderWaterMap);
    for (i = 0; i < 4; i++) {
        PathFinder::collisionMaps[i]->clear();
    }
    for (i = 0; i < 4; i++) {
        for (chunkX = 0; chunkX < 104; chunkX++) {
            for (chunkY = 0; chunkY < 104; chunkY++) {
                SceneGraph::renderFlags[i][chunkX][chunkY] = (jbyte)0;
            }
        }
    }
    AreaSoundManager::clear(false);
    if (GlRenderer::enabled) {
        ShadowManager::shadowMapImage->clear();
        for (i = 0; i < 13; i++) {
            for (chunkX = 0; chunkX < 13; chunkX++) {
                ShadowManager::shadows[i][chunkX]->outputToSprite = true;
            }
        }
    }
    if (GlRenderer::enabled) {
        LightingManager::clearLightGrid();
    }
    if (GlRenderer::enabled) {
        FogManager::setDefaultChunksAtmosphere();
    }
    client::audioLoop();
    (void)0;
    ClientProt::ping(true);
    SceneGraph::load(false);
    if (!SceneGraph::dynamicMapRegion) {
        LoginManager::readStaticTerrain(false);
        ClientProt::ping(true);
        if (GlRenderer::enabled) {
            i = PlayerList::self->movementQueueX[0] >> 3;
            chunkX = PlayerList::self->movementQueueY[0] >> 3;
            FogManager::setLightPosition(chunkX, i);
        }
        LoginManager::readStaticLocs(false);
        if (LoginManager::npcSpawnsFilesBuffer != nullptr) {
            LoginManager::decodeNpcFiles();
        }
    }
    if (SceneGraph::dynamicMapRegion) {
        LoginManager::readDynamicTerrain(false);
        ClientProt::ping(true);
        if (GlRenderer::enabled) {
            i = PlayerList::self->movementQueueX[0] >> 3;
            chunkX = PlayerList::self->movementQueueY[0] >> 3;
            FogManager::setLightPosition(chunkX, i);
        }
        LoginManager::readDynamicLocs(false);
    }
    client::unload();
    ClientProt::ping(true);
    SceneGraph::buildScene(PathFinder::collisionMaps, false);
    if (GlRenderer::enabled) {
        LightingManager::buildLightGrid();
    }
    ClientProt::ping(true);
    i = SceneGraph::firstVisibleLevel;
    if (i > Player::plane) {
        i = Player::plane;
    }
    if (i < Player::plane - 1) {
    }
    if (SceneGraph::allLevelsAreVisible()) {
        SceneGraph::setBaseLevel(0);
    } else {
        SceneGraph::setBaseLevel(SceneGraph::firstVisibleLevel);
    }
    SceneGraph::unload();
    if (GlRenderer::enabled && hasUnderWaterMap) {
        SceneGraph::setUnderwater(true);
        SceneGraph::load(true);
        if (!SceneGraph::dynamicMapRegion) {
            LoginManager::readStaticTerrain(true);
            ClientProt::ping(true);
            LoginManager::readStaticLocs(true);
        }
        if (SceneGraph::dynamicMapRegion) {
            LoginManager::readDynamicTerrain(true);
            ClientProt::ping(true);
            LoginManager::readDynamicLocs(true);
        }
        client::unload();
        ClientProt::ping(true);
        SceneGraph::buildScene(PathFinder::collisionMaps, true);
        ClientProt::ping(true);
        SceneGraph::unload();
        SceneGraph::setUnderwater(false);
    }
    if (GlRenderer::enabled) {
        for (chunkX = 0; chunkX < 13; chunkX++) {
            for (chunkY = 0; chunkY < 13; chunkY++) {
                ShadowManager::shadows[chunkX][chunkY]->buildShadowMesh(SceneGraph::tileHeights[0], chunkX * 8, chunkY * 8);
            }
        }
    }
    for (chunkX = 0; chunkX < 104; chunkX++) {
        for (chunkY = 0; chunkY < 104; chunkY++) {
            Protocol::spawnGroundObject(chunkY, chunkX);
        }
    }
    ScriptRunner::updateRoofRemovalMode();
    client::audioLoop();
    ChangeLocRequest::flush();
    client::unload();
    LoginManager::glModelsInvalidated = false;
    if (GameShell::frame != nullptr && Protocol::socket != nullptr && client::gameState == 25) {
        Protocol::outboundBuffer->p1isaac(20);
        Protocol::outboundBuffer->p4(1057001181);
    }
    if (!SceneGraph::dynamicMapRegion) {
        jint maxRegionY = (SceneGraph::centralZoneY + 6) / 8;
        jint minRegionY = (SceneGraph::centralZoneY - 6) / 8;
        chunkX = (SceneGraph::centralZoneX - 6) / 8;
        chunkY = (SceneGraph::centralZoneX + 6) / 8;
        for (jint prefetchX = chunkX - 1; prefetchX <= chunkY + 1; prefetchX++) {
            for (jint prefetchY = minRegionY - 1; prefetchY <= maxRegionY + 1; prefetchY++) {
                if ((prefetchX < chunkX) || (prefetchX > chunkY) || (prefetchY < minRegionY) || (prefetchY > maxRegionY)) {
                    client::js5Archive5->prefetchGroup(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::MAP_PREFIX, JagString::parseInt(prefetchX), LoginManager::UNDERSCORE, JagString::parseInt(prefetchY)}));
                    client::js5Archive5->prefetchGroup(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LoginManager::LOC_PREFIX, JagString::parseInt(prefetchX), LoginManager::UNDERSCORE, JagString::parseInt(prefetchY)}));
                }
            }
        }
    }
    if (client::gameState == 28) {
        client::setGameState(10);
    } else {
        client::setGameState(30);
        if (Protocol::socket != nullptr) {
            Protocol::outboundBuffer->p1isaac(110);
        }
    }
    WorldMap::restorePreviousMap();
    client::audioLoop();
    GameShell::resetTimer();
}

// client!dm.a (BII[B)Z
jboolean LoginManager::areLocModelsReady(jint offsetX, jint offsetY, jvm::JArray<jbyte> data) {
    jboolean allReady = true;
    jint locId = -1;
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(data);
    while (true) {
        {
            jint locIdDelta = buf->gVarSmart();
            if (locIdDelta == 0) {
                return allReady;
            }
            jint packedPos = 0;
            locId += locIdDelta;
            jboolean locFound = false;
            while (true) {
                jint locShape = 0;
                jvm::Ref<LocType> locType;
                do {
                    jint tileX = 0;
                    jint tileY = 0;
                    do {
                        do {
                            do {
                                do {
                                    jint posDelta = 0;
                                    while (locFound) {
                                        posDelta = buf->gsmarts();
                                        if (posDelta == 0) {
                                            goto nextLoc_continue1;
                                        }
                                        buf->g1();
                                    }
                                    posDelta = buf->gsmarts();
                                    if (posDelta == 0) {
                                        goto nextLoc_continue1;
                                    }
                                    packedPos += posDelta - 1;
                                    jint localY = packedPos & 0x3F;
                                    jint localX = (packedPos >> 6) & 0x3F;
                                    tileY = offsetY + localY;
                                    tileX = offsetX + localX;
                                    locShape = buf->g1() >> 2;
                                } while (tileX <= 0);
                            } while (tileY <= 0);
                        } while (tileX >= 103);
                    } while (tileY >= 103);
                    locType = LocTypeList::get(locId);
                } while (locShape == 22 && !Preferences::showGroundDecorations && locType->interactable == 0 && locType->blockwalk != 1 && !locType->forcedecor);
                locFound = true;
                if (!locType->isReady()) {
                    allReady = false;
                    LoginManager::missingLocModelCount++;
                }
            }
        }
        nextLoc_continue1:;
    }
}

// client!t.a (ZB)V
void LoginManager::readDynamicLocs(jboolean underwater) {
    jbyte levelCount = 0;
    jvm::JArray<jvm::JArray<jbyte> > locFiles;
    if (GlRenderer::enabled && underwater) {
        locFiles = LoginManager::underWaterLocationsMapFilesBuffer;
        levelCount = (jbyte)1;
    } else {
        levelCount = (jbyte)4;
        locFiles = LoginManager::locationMapFilesBuffer;
    }
    for (jint level = 0; level < levelCount; level++) {
        client::audioLoop();
        for (jint chunkX = 0; chunkX < 13; chunkX++) {
            for (jint chunkY = 0; chunkY < 13; chunkY++) {
                jint chunkData = Protocol::buildAreaChunks[level][chunkX][chunkY];
                if (chunkData != -1) {
                    jint srcLevel = (chunkData >> 24) & 0x3;
                    if (!underwater || (srcLevel == 0)) {
                        jint rotation = (chunkData >> 1) & 0x3;
                        jint srcChunkX = (chunkData >> 14) & 0x3FF;
                        jint srcChunkY = (chunkData >> 3) & 0x7FF;
                        jint packedRegion = srcChunkY / 8 + ((srcChunkX / 8) << 8);
                        for (jint regionIdx = 0; regionIdx < LoginManager::regionBitPacked.length(); regionIdx++) {
                            if (LoginManager::regionBitPacked[regionIdx] == packedRegion && locFiles[regionIdx] != nullptr) {
                                LoginManager::readDynamicRegionLocs(PathFinder::collisionMaps, level, locFiles[regionIdx], srcLevel, rotation, chunkX * 8, chunkY * 8, underwater, (srcChunkX & 0x7) * 8, (srcChunkY & 0x7) * 8);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

// client!rj.a ([Lclient!mj;I[BIIIIZIIB)V
void LoginManager::readDynamicRegionLocs(jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, jint destLevel, jvm::JArray<jbyte> data, jint srcLevel, jint chunkRotation, jint destBaseX, jint destBaseY, jboolean underwater, jint srcBaseX, jint srcBaseY) {
    jint locId = -1;
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(data);
    while (true) {
        jint locIdDelta = buf->gVarSmart();
        if (locIdDelta == 0) {
            return;
        }
        locId += locIdDelta;
        jint packedPos = 0;
        while (true) {
            jint posDelta = buf->gsmarts();
            if (posDelta == 0) {
                break;
            }
            packedPos += posDelta - 1;
            jint localY = packedPos & 0x3F;
            jint localX = (packedPos >> 6) & 0x3F;
            jint level = packedPos >> 12;
            jint attributes = buf->g1();
            jint locShape = attributes >> 2;
            jint locRotation = attributes & 0x3;
            if (srcLevel == level && localX >= srcBaseX && localX < srcBaseX + 8 && srcBaseY <= localY && srcBaseY + 8 > localY) {
                jvm::Ref<LocType> locType = LocTypeList::get(locId);
                jint destX = LoginManager::rotateLocX(localY & 0x7, chunkRotation, locRotation, locType->length, locType->width, localX & 0x7) + destBaseX;
                jint destY = LoginManager::rotateLocY(locType->width, chunkRotation, locType->length, localX & 0x7, locRotation, localY & 0x7) + destBaseY;
                if (destX > 0 && destY > 0 && destX < 103 && destY < 103) {
                    jvm::Ref<CollisionMap> collisionMap = nullptr;
                    if (!underwater) {
                        jint collisionLevel = destLevel;
                        if ((SceneGraph::renderFlags[1][destX][destY] & 0x2) == 2) {
                            collisionLevel = destLevel - 1;
                        }
                        if (collisionLevel >= 0) {
                            collisionMap = collisionMaps[collisionLevel];
                        }
                    }
                    SceneGraph::addLoc(destLevel, !underwater, destLevel, underwater, collisionMap, locId, locShape, destX, destY, (locRotation + chunkRotation) & 0x3);
                }
            }
        }
    }
}

// client!eb.a (IIIIIII)I
jint LoginManager::rotateLocX(jint srcY, jint chunkRotation, jint locRotation, jint locLength, jint locWidth, jint srcX) {
    if ((locRotation & 0x1) == 1) {
        jint temp = locWidth;
        locWidth = locLength;
        locLength = temp;
    }
    jint rotation = chunkRotation & 0x3;
    if (rotation == 0) {
        return srcX;
    } else if (rotation == 1) {
        return srcY;
    } else if (rotation == 2) {
        return 7 + 1 - srcX - locWidth;
    } else {
        return 7 + 1 - srcY - locLength;
    }
}

// client!th.a (IIBIIII)I
jint LoginManager::rotateLocY(jint locWidth, jint chunkRotation, jint locLength, jint srcX, jint locRotation, jint srcY) {
    if ((locRotation & 0x1) == 1) {
        jint temp = locWidth;
        locWidth = locLength;
        locLength = temp;
    }
    jint rotation = chunkRotation & 0x3;
    if (rotation == 0) {
        return srcY;
    } else if (rotation == 1) {
        return 7 + 1 - srcX - locWidth;
    } else if (rotation == 2) {
        return 1 + 7 - locLength - srcY;
    } else {
        return srcX;
    }
}

// client!mh.h (B)V
void LoginManager::decodeNpcFiles() {
    jint regionCount = LoginManager::npcSpawnsFilesBuffer.length();
    for (jint i = 0; i < regionCount; i++) {
        if (LoginManager::npcSpawnsFilesBuffer[i] != nullptr) {
            jint regionSlot = -1;
            for (jint j = 0; j < LoginManager::decodedNpcRegionCount; j++) {
                if (LoginManager::decodedNpcRegions[j] == LoginManager::regionBitPacked[i]) {
                    regionSlot = j;
                    break;
                }
            }
            if (regionSlot == -1) {
                LoginManager::decodedNpcRegions[LoginManager::decodedNpcRegionCount] = LoginManager::regionBitPacked[i];
                regionSlot = LoginManager::decodedNpcRegionCount++;
            }
            jint npcIndex = 0;
            jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(LoginManager::npcSpawnsFilesBuffer[i]);
            while (buf->offset < LoginManager::npcSpawnsFilesBuffer[i].length() && npcIndex < 511) {
                jint npcSlot = (npcIndex++ << 6) | regionSlot;
                jint packedSpawn = buf->g2();
                jint spawnPlane = packedSpawn >> 14;
                jint localX = (packedSpawn >> 7) & 0x3F;
                jint tileX = localX + (LoginManager::regionBitPacked[i] >> 8) * 64 - Camera::originX;
                jint localY = packedSpawn & 0x3F;
                jint tileY = localY + (LoginManager::regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
                jvm::Ref<NpcType> npcType = NpcTypeList::get(buf->g2());
                if (NpcList::npcs[npcSlot] == nullptr && (npcType->loginscreenproperties & 0x1) > 0 && spawnPlane == SceneGraph::centralPlane && tileX >= 0 && npcType->size + tileX < 104 && tileY >= 0 && tileY + npcType->size < 104) {
                    NpcList::npcs[npcSlot] = jvm::jnew<Npc>();
                    jvm::Ref<Npc> npc = NpcList::npcs[npcSlot];
                    NpcList::ids[NpcList::size++] = npcSlot;
                    npc->lastSeenLoop = client::loop;
                    npc->setNpcType(npcType);
                    npc->setSize(npc->type->size);
                    npc->targetAngle = npc->currentAngle = PathingEntity::ANGLES[npc->type->spawndirection];
                    npc->turnSpeed = npc->type->rotationspeed;
                    if (npc->turnSpeed == 0) {
                        npc->currentAngle = 0;
                    }
                    npc->basTypeId = npc->type->bastypeid;
                    npc->teleport(npc->getSize(), tileX, tileY, true);
                }
            }
        }
    }
}

// client!ha.a (ZB)V
void LoginManager::readDynamicTerrain(jboolean underwater) {
    jbyte levelCount = 0;
    jvm::JArray<jvm::JArray<jbyte> > terrainFiles;
    if (GlRenderer::enabled && underwater) {
        levelCount = (jbyte)1;
        terrainFiles = LoginManager::underWaterMapFilesBuffer;
    } else {
        terrainFiles = LoginManager::mapFilesBuffer;
        levelCount = (jbyte)4;
    }
    for (jint level = 0; level < levelCount; level++) {
        client::audioLoop();
        for (jint chunkX = 0; chunkX < 13; chunkX++) {
            for (jint chunkY = 0; chunkY < 13; chunkY++) {
                jint chunkData = Protocol::buildAreaChunks[level][chunkX][chunkY];
                jboolean found = false;
                if (chunkData != -1) {
                    jint srcLevel = (chunkData >> 24) & 0x3;
                    if (!underwater || (srcLevel == 0)) {
                        jint srcChunkY = (chunkData >> 3) & 0x7FF;
                        jint rotation = (chunkData >> 1) & 0x3;
                        jint srcChunkX = (chunkData >> 14) & 0x3FF;
                        jint packedRegion = ((srcChunkX / 8) << 8) + srcChunkY / 8;
                        for (jint regionIdx = 0; regionIdx < LoginManager::regionBitPacked.length(); regionIdx++) {
                            if (LoginManager::regionBitPacked[regionIdx] == packedRegion && terrainFiles[regionIdx] != nullptr) {
                                SceneGraph::readDynamicTerrain(rotation, chunkX * 8, level, PathFinder::collisionMaps, chunkY * 8, terrainFiles[regionIdx], srcLevel, (srcChunkY & 0x7) * 8, (srcChunkX & 0x7) * 8, underwater);
                                found = true;
                                break;
                            }
                        }
                    }
                }
                if (!found) {
                    SceneGraph::clearTerrainRegion(level, chunkY * 8, chunkX * 8, 8, 8);
                }
            }
        }
    }
}

// client!ha.a (I)V
void LoginManager::processInterface() {
    if (!Cs1ScriptRunner::isMenuOpen) {
        if (MiniMenu::clickProcessingState != 0) {
            ScriptRunner::interfaceMouseX = Mouse::lastHandledClickX;
            ScriptRunner::interfaceMouseY = Mouse::lastHandledClickY;
        } else if (Mouse::clickButton == 0) {
            ScriptRunner::interfaceMouseX = Mouse::lastMouseX;
            ScriptRunner::interfaceMouseY = Mouse::lastMouseY;
        } else {
            ScriptRunner::interfaceMouseX = Mouse::clickX;
            ScriptRunner::interfaceMouseY = Mouse::clickY;
        }
        MiniMenu::size = 1;
        MiniMenu::ops[0] = LocalizedText::CANCEL;
        MiniMenu::opBases[0] = JagString::EMPTY;
        MiniMenu::actions[0] = (jshort)1005;
        MiniMenu::cursors[0] = MiniMenu::defaultCursorId;
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::updateAnimations(InterfaceList::topLevelInterface);
    }
    jint i = 0;
    for (i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) {
            InterfaceList::rectangleRedraw[i] = true;
        }
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    LoginManager::tooltipComponent = nullptr;
    Cs1ScriptRunner::gameSceneTooltipX = -1;
    InterfaceList::viewportX = -1;
    InterfaceList::mouseOverInventoryInterface = nullptr;
    if (GlRenderer::enabled) {
        ScriptRunner::glSceneNeedsRender = true;
    }
    InterfaceList::currentRenderLoop = client::loop;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::rectangles = 0;
        Cs1ScriptRunner::renderTopLevelInterface();
    }
    if (GlRenderer::enabled) {
        GlRaster::resetClipRegion();
    } else {
        SoftwareRaster::resetClip();
    }
    if (!Cs1ScriptRunner::isMenuOpen) {
        (void)0;
    }
    MiniMenu::sort();
    if (Cs1ScriptRunner::isMenuOpen) {
        if (InterfaceList::useStyledMenu) {
            MiniMenu::drawB();
        } else {
            MiniMenu::drawA();
        }
    } else if (LoginManager::tooltipComponent != nullptr) {
        MiniMenu::renderTooltip(LoginManager::tooltipComponent, Cs1ScriptRunner::tooltipRenderY, Cs1ScriptRunner::tooltipRenderX);
    } else if (Cs1ScriptRunner::gameSceneTooltipX != -1) {
        MiniMenu::renderTooltip(nullptr, InterfaceList::viewportX, Cs1ScriptRunner::gameSceneTooltipX);
    }
    PadFocus::draw();  // not in Java
    i = Cs1ScriptRunner::isMenuOpen ? -1 : LoginManager::getActiveCursorId();
    if (i == -1) {
        i = ScriptRunner::scriptCursorId;
    }
    InterfaceList::setCursor(i);
    if (MiniMenu::minimapWalkState == 1) {
        MiniMenu::minimapWalkState = 2;
    }
    if (Protocol::viewportWalkState == 1) {
        Protocol::viewportWalkState = 2;
    }
    if (Cheat::rectDebug == 3) {
        for (jint j = 0; j < InterfaceList::rectangles; j++) {
            if (InterfaceList::rectangleDirtySnapshot[j]) {
                if (GlRenderer::enabled) {
                    GlRaster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711935, 128);
                } else {
                    SoftwareRaster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711935, 128);
                }
            } else if (InterfaceList::rectangleRedraw[j]) {
                if (GlRenderer::enabled) {
                    GlRaster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711680, 128);
                } else {
                    SoftwareRaster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711680, 128);
                }
            }
        }
    }
    AreaSoundManager::redraw(Protocol::sceneDelta, PlayerList::self->xFine, PlayerList::self->yFine, Player::plane);
    Protocol::sceneDelta = 0;
}

// client!tb.h (I)I
jint LoginManager::getActiveCursorId() {
    return Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2 ? MiniMenu::cursors[MiniMenu::size - 2] : MiniMenu::cursors[MiniMenu::size - 1];
}

// client!gn.a (ZI)V
void LoginManager::readStaticTerrain(jboolean underwater) {
    jbyte levelCount = 0;
    jvm::JArray<jvm::JArray<jbyte> > terrainFiles;
    if (GlRenderer::enabled && underwater) {
        levelCount = (jbyte)1;
        terrainFiles = LoginManager::underWaterMapFilesBuffer;
    } else {
        levelCount = (jbyte)4;
        terrainFiles = LoginManager::mapFilesBuffer;
    }
    jint regionCount = terrainFiles.length();
    jint i = 0;
    jint baseX = 0;
    jint baseY = 0;
    jvm::JArray<jbyte> terrainData;
    for (i = 0; i < regionCount; i++) {
        baseX = (LoginManager::regionBitPacked[i] >> 8) * 64 - Camera::originX;
        baseY = (LoginManager::regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
        terrainData = terrainFiles[i];
        if (terrainData != nullptr) {
            client::audioLoop();
            SceneGraph::readTerrain(PathFinder::collisionMaps, underwater, SceneGraph::centralZoneX * 8 - 48, baseY, baseX, (SceneGraph::centralZoneY - 6) * 8, terrainData);
        }
    }
    for (i = 0; i < regionCount; i++) {
        baseX = (LoginManager::regionBitPacked[i] >> 8) * 64 - Camera::originX;
        baseY = (LoginManager::regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
        terrainData = terrainFiles[i];
        if (terrainData == nullptr && SceneGraph::centralZoneY < 800) {
            client::audioLoop();
            for (jint level = 0; level < levelCount; level++) {
                SceneGraph::clearTerrainRegion(level, baseY, baseX, 64, 64);
            }
        }
    }
}

// client!j.g (I)V
void LoginManager::clearLoginScreenSprites() {
    LoginManager::menuBottomFillSprite = nullptr;
    LoginManager::menuHeaderFillSprite = nullptr;
    LoginManager::menuSideFillSprite = nullptr;
    LoginManager::menuHeaderEdgeSprite = nullptr;
    LoginManager::menuBottomEdgeSprite = nullptr;
}

// static initializers, in Java's textual order
void LoginManager::clinit() {
    buffer = jvm::jnew<Packet>(5000);
    ZAP = JagString::parse(jvm::String("zap"));
    UNZAP = JagString::parse(jvm::String("unzap"));
    UNDERWATER_LOC_PREFIX = JagString::parse(jvm::String("ul"));
    MAP_PREFIX = JagString::parse(jvm::String("m"));
    LOC_PREFIX = JagString::parse(jvm::String("l"));
    NPC_PREFIX = JagString::parse(jvm::String("n"));
    UNDERWATER_MAP_PREFIX = JagString::parse(jvm::String("um"));
    UNDERSCORE = JagString::parse(jvm::String("_"));
    WALL_ROTATION_FLAGS = jvm::JArray<jint>{16, 32, 64, 128};
    decodedNpcRegions = jvm::JArray<jint>(64);
    LABELS_SUFFIX = JagString::parse(jvm::String("_labels"));
    COMPLETE_PERCENT = JagString::parse(jvm::String("<br>(X100(U(Y"));
}


} // namespace rt4
