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

jvm::Ref<Packet> LoginManager::buffer;
jvm::Ref<JagString> LoginManager::ZAP;
jvm::Ref<JagString> LoginManager::UNZAP;
jvm::Ref<JagString> LoginManager::UNDERWATER_LOC_PREFIX;
jvm::Ref<JagString> LoginManager::MAP_PREFIX;
jvm::Ref<JagString> LoginManager::LOC_PREFIX;
jvm::Ref<JagString> LoginManager::NPC_PREFIX;
jvm::Ref<JagString> LoginManager::UNDERWATER_MAP_PREFIX;
jvm::Ref<JagString> LoginManager::UNDERSCORE;
jvm::JArray<int> LoginManager::WALL_ROTATION_FLAGS;
jvm::JArray<int> LoginManager::decodedNpcRegions;
jvm::Ref<JagString> LoginManager::LABELS_SUFFIX;
jvm::Ref<JagString> LoginManager::COMPLETE_PERCENT;
int LoginManager::hopStep = 0;
bool LoginManager::pingFailed = false;
int LoginManager::hopTime = 0;
int LoginManager::reply = -2;
int LoginManager::loops = 0;
int LoginManager::step = 0;
int LoginManager::disallowResult = -1;
int LoginManager::errors = 0;
int LoginManager::hopLoops = 0;
int LoginManager::hopErrors = 0;
int64_t LoginManager::serverKey = INT64_C(0);
int LoginManager::loginType = -1;
int LoginManager::staffModLevel = 0;
int LoginManager::blackmarks = 0;
bool LoginManager::playerUnderage = false;
bool LoginManager::parentalChatConsent = false;
bool LoginManager::playerMember = false;
bool LoginManager::mapMembers = false;
bool LoginManager::mapQuickChat = false;
bool LoginManager::parentalAdvertConsent = false;
jvm::JArray<jvm::JArray<int8_t> > LoginManager::mapFilesBuffer;
jvm::JArray<jvm::JArray<int8_t> > LoginManager::locationMapFilesBuffer;
jvm::JArray<int> LoginManager::underWaterLocationsMapFileIds;
jvm::JArray<jvm::JArray<int8_t> > LoginManager::npcSpawnsFilesBuffer;
jvm::JArray<int> LoginManager::mapFileIds;
jvm::JArray<jvm::JArray<int8_t> > LoginManager::underWaterMapFilesBuffer;
jvm::JArray<jvm::JArray<int> > LoginManager::regionsXteaKeys;
jvm::JArray<int> LoginManager::regionBitPacked;
jvm::JArray<int> LoginManager::npcSpawnsFileIds;
jvm::JArray<int> LoginManager::underWaterMapFileIds;
jvm::JArray<int> LoginManager::locationsMapFileIds;
jvm::JArray<jvm::JArray<int8_t> > LoginManager::underWaterLocationsMapFilesBuffer;
jvm::Ref<Map> LoginManager::map;
jvm::Ref<MapElementList> LoginManager::mapElementList;
int LoginManager::mapFlagX = 0;
int LoginManager::mapFlagY = 0;
int LoginManager::ticksSinceLastPacket = 0;
int LoginManager::mapFilesMissingCount = 0;
int LoginManager::loadingScreenState = 0;
bool LoginManager::glModelsInvalidated = false;
int LoginManager::decodedNpcRegionCount = 0;
int LoginManager::loginScreenId;
jvm::Ref<Sprite> LoginManager::menuSideFillSprite;
jvm::Ref<Sprite> LoginManager::menuHeaderFillSprite;
jvm::Ref<Sprite> LoginManager::menuHeaderEdgeSprite;
jvm::Ref<Sprite> LoginManager::menuBottomEdgeSprite;
jvm::Ref<Sprite> LoginManager::menuBottomFillSprite;
jvm::Ref<Component> LoginManager::tooltipComponent;
int LoginManager::menuHighlightTextColor;
int LoginManager::menuTextColor;
int LoginManager::menuFillColor;
int LoginManager::menuFillTransparency;
int LoginManager::menuHighlightColor;
int LoginManager::menuHighlightTransparency;
int LoginManager::menuHeaderFillSpriteId;
int LoginManager::menuBottomFillSpriteId;
int LoginManager::menuHeaderEdgeSpriteId;
int LoginManager::menuSideFillSpriteId;
int LoginManager::menuBottomEdgeSpriteId;
int LoginManager::missingLocModelCount = 0;

LoginManager::LoginManager() {
}

LoginManager::~LoginManager() {
}

void LoginManager::clear() {
    pingFailed = false;
    hopTime = 0;
    reply = -3;
    loops = 0;
    step = 1;
    errors = 0;
    disallowResult = -1;
}

void LoginManager::loopAuto() {
    if (hopStep == 0) {
        return;
    }
    try {
        if (++hopLoops > 1500) {
            if (Protocol::socket != nullptr) {
                Protocol::socket->close();
                Protocol::socket = nullptr;
            }
            if (hopErrors >= 1) {
                reply = -5;
                hopStep = 0;
                return;
            }
            hopLoops = 0;
            hopErrors++;
            hopStep = 1;
            if (client::worldListPort == client::worldListDefaultPort) {
                client::worldListPort = client::worldListAlternatePort;
            } else {
                client::worldListPort = client::worldListDefaultPort;
            }
        }
        if (hopStep == 1) {
            Protocol::socketRequest = GameShell::signLink->openSocket(client::worldListHostname, client::worldListPort);
            hopStep = 2;
        }
        int response = 0;
        if (hopStep == 2) {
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
                reply = response;
                hopStep = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            hopStep = 3;
        }
        if (hopStep == 3) {
            if (Protocol::socket->available() < 2) {
                return;
            }
            response = [&]() -> int { int seq1 = Protocol::socket->read() << 8; return (seq1) | Protocol::socket->read(); }();
            WorldList::hopWorld(response);
            if (Player::worldId == -1) {
                hopStep = 0;
                reply = 6;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            hopStep = 0;
            Protocol::socket->close();
            Protocol::socket = nullptr;
            clear();
        }
    } catch (const jvm::IOException&) {
        if (Protocol::socket != nullptr) {
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
        if (hopErrors < 1) {
            if (client::worldListPort == client::worldListDefaultPort) {
                client::worldListPort = client::worldListAlternatePort;
            } else {
                client::worldListPort = client::worldListDefaultPort;
            }
            hopStep = 1;
            hopLoops = 0;
            hopErrors++;
        } else {
            reply = -4;
            hopStep = 0;
        }
    }
}

void LoginManager::loop() {
    if ((step == 0) || (step == 5)) {
        return;
    }
    try {
        if (++loops > 2000) {
            if (Protocol::socket != nullptr) {
                Protocol::socket->close();
                Protocol::socket = nullptr;
            }
            if (errors >= 1) {
                LoginManager::reply = -5;
                step = 0;
                return;
            }
            loops = 0;
            if (client::port == client::defaultPort) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
            step = 1;
            errors++;
        }
        if (step == 1) {
            if (GlobalJsonConfig::instance != nullptr) {
                client::hostname = GlobalJsonConfig::instance->ip_management;
                client::port = GlobalJsonConfig::instance->server_port + client::worldListId;
            }
            Protocol::socketRequest = GameShell::signLink->openSocket(client::hostname, client::port);
            step = 2;
        }
        if (step == 2) {
            if (Protocol::socketRequest->status == 2) {
                throw jvm::IOException();
            }
            if (Protocol::socketRequest->status != 1) {
                return;
            }
            Protocol::socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::socketRequest = nullptr;
            int64_t encodedName = Player::name37 = Player::usernameInput->encode37();
            Protocol::outboundBuffer->offset = 0;
            Protocol::outboundBuffer->p1(14);
            int nameHash = (int)((encodedName >> 16) & INT64_C(31));
            Protocol::outboundBuffer->p1(nameHash);
            Protocol::socket->write(Protocol::outboundBuffer->data, 2);
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            int response = Protocol::socket->read();
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            if (response != 0) {
                LoginManager::reply = response;
                step = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            step = 3;
        }
        if (step == 3) {
            if (Protocol::socket->available() < 8) {
                return;
            }
            Protocol::socket->read(0, 8, Protocol::inboundBuffer->data);
            Protocol::inboundBuffer->offset = 0;
            serverKey = Protocol::inboundBuffer->g8();
            jvm::JArray<int> key = jvm::JArray<int>(4);
            Protocol::outboundBuffer->offset = 0;
            key[2] = (int)(serverKey >> 32);
            key[3] = (int)serverKey;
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
            buffer->offset = 0;
            if (client::gameState == 40) {
                buffer->p1(18);
            } else {
                buffer->p1(16);
            }
            int offset = 0;
            if (GlobalConfig::LOGIN_FAKE_IDX28) {
                offset = 4;
            }
            buffer->p2(Protocol::outboundBuffer->offset + Buffer::gjstrlen(client::settings) + (159 + offset));
            buffer->p4(530);
            buffer->p1(loginType);
            buffer->p1(client::advertSuppressed ? 1 : 0);
            buffer->p1(1);
            buffer->p1(DisplayMode::getWindowMode());
            buffer->p2(GameShell::canvasWidth);
            buffer->p2(GameShell::canvasHeight);
            buffer->p1(Preferences::antiAliasingMode);
            client::writeUid(buffer);
            buffer->pjstr(client::settings);
            buffer->p4(client::affiliate);
            buffer->p4(Preferences::toInt());
            Preferences::sentToServer = true;
            buffer->p2(Protocol::verifyId);
            buffer->p4(client::js5Archive0->getChecksum());
            buffer->p4(client::js5Archive1->getChecksum());
            buffer->p4(client::js5Archive2->getChecksum());
            buffer->p4(client::js5Archive3->getChecksum());
            buffer->p4(client::js5Archive4->getChecksum());
            buffer->p4(client::js5Archive5->getChecksum());
            buffer->p4(client::js5Archive6->getChecksum());
            buffer->p4(client::js5Archive7->getChecksum());
            buffer->p4(client::js5Archive8->getChecksum());
            buffer->p4(client::js5Archive9->getChecksum());
            buffer->p4(client::js5Archive10->getChecksum());
            buffer->p4(client::js5Archive11->getChecksum());
            buffer->p4(client::js5Archive12->getChecksum());
            buffer->p4(client::js5Archive13->getChecksum());
            buffer->p4(client::js5Archive14->getChecksum());
            buffer->p4(client::js5Archive15->getChecksum());
            buffer->p4(client::js5Archive16->getChecksum());
            buffer->p4(client::js5Archive17->getChecksum());
            buffer->p4(client::js5Archive18->getChecksum());
            buffer->p4(client::js5Archive19->getChecksum());
            buffer->p4(client::js5Archive20->getChecksum());
            buffer->p4(client::js5Archive21->getChecksum());
            buffer->p4(client::js5Archive22->getChecksum());
            buffer->p4(client::js5Archive23->getChecksum());
            buffer->p4(client::js5Archive24->getChecksum());
            buffer->p4(client::js5Archive25->getChecksum());
            buffer->p4(client::js5Archive26->getChecksum());
            buffer->p4(client::js5Archive27->getChecksum());
            if (GlobalConfig::LOGIN_FAKE_IDX28) {
                buffer->p4(0);
            }
            buffer->pdata(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            Protocol::socket->write(buffer->data, buffer->offset);
            Protocol::outboundBuffer->setKey(key);
            for (int i = 0; i < 4; i++) {
                key[i] += 50;
            }
            Protocol::inboundBuffer->setKey(key);
            step = 4;
        }
        if (step == 4) {
            if (Protocol::socket->available() < 1) {
                return;
            }
            int reply = Protocol::socket->read();
            if (reply == 21) {
                step = 7;
            } else if (reply == 29) {
                step = 10;
            } else if (reply == 1) {
                step = 5;
                LoginManager::reply = reply;
                return;
            } else if (reply == 2) {
                step = 8;
            } else if (reply == 15) {
                step = 0;
                LoginManager::reply = reply;
                return;
            } else if (reply == 23 && LoginManager::errors < 1) {
                step = 1;
                errors++;
                loops = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            } else {
                LoginManager::reply = reply;
                step = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
        }
        if (step == 6) {
            Protocol::outboundBuffer->offset = 0;
            Protocol::outboundBuffer->p1isaac(17);
            Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            step = 4;
            return;
        }
        if (step == 7) {
            if (Protocol::socket->available() >= 1) {
                hopTime = (Protocol::socket->read() + 3) * 60;
                step = 0;
                LoginManager::reply = 21;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            return;
        }
        if (step == 10) {
            if (Protocol::socket->available() >= 1) {
                disallowResult = Protocol::socket->read();
                step = 0;
                LoginManager::reply = 29;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            return;
        }
        if (step == 8) {
            if (Protocol::socket->available() < 14) {
                return;
            }
            Protocol::socket->read(0, 14, Protocol::inboundBuffer->data);
            Protocol::inboundBuffer->offset = 0;
            staffModLevel = Protocol::inboundBuffer->g1();
            blackmarks = Protocol::inboundBuffer->g1();
            playerUnderage = Protocol::inboundBuffer->g1() == 1;
            parentalChatConsent = Protocol::inboundBuffer->g1() == 1;
            parentalAdvertConsent = Protocol::inboundBuffer->g1() == 1;
            mapQuickChat = Protocol::inboundBuffer->g1() == 1;
            MouseRecorder::enabled = Protocol::inboundBuffer->g1() == 1;
            PlayerList::selfId = Protocol::inboundBuffer->g2();
            playerMember = Protocol::inboundBuffer->g1() == 1;
            mapMembers = Protocol::inboundBuffer->g1() == 1;
            LocTypeList::setAllowMembers(mapMembers);
            ObjTypeList::setAllowMembers(mapMembers);
            if (!client::advertSuppressed) {
                if ((playerUnderage && !parentalAdvertConsent) || playerMember) {
                    try {
                        ZAP->browserControlCall(GameShell::signLink->applet);
                    } catch (const jvm::Throwable&) {
                    }
                } else {
                    try {
                        UNZAP->browserControlCall(GameShell::signLink->applet);
                    } catch (const jvm::Throwable&) {
                    }
                }
            }
            Protocol::opcode = Protocol::inboundBuffer->g1isaac();
            Protocol::length = Protocol::inboundBuffer->g2();
            step = 9;
        }
        if (step == 9) {
            if (Protocol::socket->available() < Protocol::length) {
                return;
            }
            Protocol::inboundBuffer->offset = 0;
            Protocol::socket->read(0, Protocol::length, Protocol::inboundBuffer->data);
            LoginManager::reply = 2;
            step = 0;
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
        if (errors >= 1) {
            step = 0;
            LoginManager::reply = -4;
        } else {
            step = 1;
            loops = 0;
            errors++;
            if (client::defaultPort == client::port) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
        }
    }
}

void LoginManager::continueDelayedLogin() {
    if (step == 5) {
        step = 6;
    }
}

void LoginManager::startLogin(jvm::Ref<JagString> username, jvm::Ref<JagString> password, int authType) {
    Player::password = password;
    loginType = authType;
    Player::usernameInput = username;
    if (Player::usernameInput->strEquals(JagString::EMPTY) || Player::password->strEquals(JagString::EMPTY)) {
        reply = 3;
    } else if (Player::worldId == -1) {
        hopLoops = 0;
        hopErrors = 0;
        reply = -3;
        hopStep = 1;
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
        clear();
    }
}

void LoginManager::setupLoadingScreenRegion() {
    int zoneX = (Camera::renderX >> 10) + (Camera::originX >> 3);
    int zoneY = (Camera::renderY >> 10) + (Camera::originY >> 3);
    locationMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(18);
    underWaterLocationsMapFileIds = jvm::JArray<int>(18);
    npcSpawnsFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(18);
    mapFileIds = jvm::JArray<int>(18);
    regionsXteaKeys = jvm::newArray2D<int>(18, 4);
    underWaterMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(18);
    regionBitPacked = jvm::JArray<int>(18);
    mapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(18);
    npcSpawnsFileIds = jvm::JArray<int>(18);
    underWaterMapFileIds = jvm::JArray<int>(18);
    locationsMapFileIds = jvm::JArray<int>(18);
    underWaterLocationsMapFilesBuffer = jvm::JArray<jvm::JArray<int8_t> >(18);
    int regionIndex = 0;
    int regionX = 0;
    for (regionX = (zoneX - 6) / 8; regionX <= (zoneX + 6) / 8; regionX++) {
        for (int regionY = (zoneY - 6) / 8; regionY <= (zoneY + 6) / 8; regionY++) {
            int packedRegion = (regionX << 8) + regionY;
            regionBitPacked[regionIndex] = packedRegion;
            mapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MAP_PREFIX, JagString::parseInt(regionX), UNDERSCORE, JagString::parseInt(regionY)}));
            locationsMapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LOC_PREFIX, JagString::parseInt(regionX), UNDERSCORE, JagString::parseInt(regionY)}));
            npcSpawnsFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{NPC_PREFIX, JagString::parseInt(regionX), UNDERSCORE, JagString::parseInt(regionY)}));
            underWaterMapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{UNDERWATER_MAP_PREFIX, JagString::parseInt(regionX), UNDERSCORE, JagString::parseInt(regionY)}));
            underWaterLocationsMapFileIds[regionIndex] = client::js5Archive5->getGroupId(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{UNDERWATER_LOC_PREFIX, JagString::parseInt(regionX), UNDERSCORE, JagString::parseInt(regionY)}));
            if (npcSpawnsFileIds[regionIndex] == -1) {
                mapFileIds[regionIndex] = -1;
                locationsMapFileIds[regionIndex] = -1;
                underWaterMapFileIds[regionIndex] = -1;
                underWaterLocationsMapFileIds[regionIndex] = -1;
            }
            regionIndex++;
        }
    }
    for (regionX = regionIndex; regionX < npcSpawnsFileIds.length(); regionX++) {
        npcSpawnsFileIds[regionX] = -1;
        mapFileIds[regionX] = -1;
        locationsMapFileIds[regionX] = -1;
        underWaterMapFileIds[regionX] = -1;
        underWaterLocationsMapFileIds[regionX] = -1;
    }
    loadRegion(0, zoneY, zoneX, 8, true, 8);
}

void LoginManager::processLogout() {
    if (Protocol::socket != nullptr) {
        Protocol::socket->close();
        Protocol::socket = nullptr;
    }
    client::unload();
    SceneGraph::clear();
    int i = 0;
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
    for (int level = 0; level < 4; level++) {
        for (int x = 0; x < 104; x++) {
            for (int y = 0; y < 104; y++) {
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

void LoginManager::loadRegion(int plane, int zoneY, int zoneX, int localTileY, bool fromLogin, int localTileX) {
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
    int prevOriginY = Camera::originY;
    int prevOriginX = Camera::originX;
    Camera::originY = zoneY * 8 - 48;
    Camera::originX = (zoneX - 6) * 8;
    map = MapList::getContainingSource(SceneGraph::centralZoneX * 8, SceneGraph::centralZoneY * 8);
    int deltaY = Camera::originY - prevOriginY;
    int deltaX = Camera::originX - prevOriginX;
    mapElementList = nullptr;
    int i = 0;
    jvm::Ref<Npc> npc;
    int j = 0;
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
    int8_t xEnd = (int8_t)104;
    int8_t xStart = (int8_t)0;
    int8_t yStart = (int8_t)0;
    int8_t yStep = (int8_t)1;
    int8_t yEnd = (int8_t)104;
    int8_t xStep = (int8_t)1;
    if (deltaY < 0) {
        yStep = (int8_t)-1;
        yEnd = (int8_t)-1;
        yStart = (int8_t)103;
    }
    if (deltaX < 0) {
        xStep = (int8_t)-1;
        xStart = (int8_t)103;
        xEnd = (int8_t)-1;
    }
    for (int x = (int)xStart; x != xEnd; x += xStep) {
        for (int y = (int)yStart; y != yEnd; y += yStep) {
            int srcX = deltaX + x;
            int srcY = y + deltaY;
            for (int level = 0; level < 4; level++) {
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
    if (mapFlagX != 0) {
        mapFlagY -= deltaY;
        mapFlagX -= deltaX;
    }
    if (GlRenderer::enabled && fromLogin && ((jvm::iabs(deltaX) > 104) || (jvm::iabs(deltaY) > 104))) {
        FogManager::setInstantFade();
    }
    LightingManager::minimapRenderedPlane = -1;
    SceneGraph::spotanims->clear();
    SceneGraph::projectiles->clear();
}

void LoginManager::reconnect() {
    Protocol::outboundBuffer->offset = 0;
    Protocol::opcode3 = -1;
    Cs1ScriptRunner::isMenuOpen = false;
    Protocol::length = 0;
    mapFlagX = 0;
    MiniMenu::size = 0;
    Protocol::opcode2 = -1;
    MiniMap::state = 0;
    Player::rebootTimer = 0;
    Protocol::opcode4 = -1;
    Protocol::inboundBuffer->offset = 0;
    ticksSinceLastPacket = 0;
    Protocol::opcode = -1;
    int i = 0;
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

void LoginManager::readStaticLocs(bool underwater) {
    int regionCount = mapFilesBuffer.length();
    jvm::JArray<jvm::JArray<int8_t> > locFiles;
    if (GlRenderer::enabled && underwater) {
        locFiles = underWaterLocationsMapFilesBuffer;
    } else {
        locFiles = locationMapFilesBuffer;
    }
    for (int i = 0; i < regionCount; i++) {
        jvm::JArray<int8_t> locData = locFiles[i];
        if (locData != nullptr) {
            int baseX = (regionBitPacked[i] >> 8) * 64 - Camera::originX;
            int baseY = (regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
            client::audioLoop();
            SceneGraph::readLocs(baseX, underwater, locData, baseY, PathFinder::collisionMaps);
        }
    }
}

void LoginManager::rebuildMap() {
    ClientProt::ping(false);
    mapFilesMissingCount = 0;
    bool fileExists = true;
    int id = 0;
    for (id = 0; id < mapFilesBuffer.length(); id++) {
        if (mapFileIds[id] != -1 && LoginManager::mapFilesBuffer[id] == nullptr) {
            mapFilesBuffer[id] = client::js5Archive5->fetchFile(mapFileIds[id], 0);
            if (mapFilesBuffer[id] == nullptr) {
                mapFilesMissingCount++;
                fileExists = false;
            }
        }
        if (locationsMapFileIds[id] != -1 && LoginManager::locationMapFilesBuffer[id] == nullptr) {
            locationMapFilesBuffer[id] = client::js5Archive5->fetchFile(locationsMapFileIds[id], regionsXteaKeys[id], 0);
            if (locationMapFilesBuffer[id] == nullptr) {
                fileExists = false;
                mapFilesMissingCount++;
            }
        }
        if (GlRenderer::enabled) {
            if (underWaterMapFileIds[id] != -1 && LoginManager::underWaterMapFilesBuffer[id] == nullptr) {
                underWaterMapFilesBuffer[id] = client::js5Archive5->fetchFile(underWaterMapFileIds[id], 0);
                if (underWaterMapFilesBuffer[id] == nullptr) {
                    fileExists = false;
                    mapFilesMissingCount++;
                }
            }
            if (underWaterLocationsMapFileIds[id] != -1 && LoginManager::underWaterLocationsMapFilesBuffer[id] == nullptr) {
                underWaterLocationsMapFilesBuffer[id] = client::js5Archive5->fetchFile(underWaterLocationsMapFileIds[id], 0);
                if (underWaterLocationsMapFilesBuffer[id] == nullptr) {
                    mapFilesMissingCount++;
                    fileExists = false;
                }
            }
        }
        if (npcSpawnsFileIds != nullptr && LoginManager::npcSpawnsFilesBuffer[id] == nullptr && LoginManager::npcSpawnsFileIds[id] != -1) {
            npcSpawnsFilesBuffer[id] = client::js5Archive5->fetchFile(npcSpawnsFileIds[id], regionsXteaKeys[id], 0);
            if (npcSpawnsFilesBuffer[id] == nullptr) {
                mapFilesMissingCount++;
                fileExists = false;
            }
        }
    }
    if (mapElementList == nullptr) {
        if ((map == nullptr) || !client::js5Archive23->isGroupNameValid(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{map->group, LABELS_SUFFIX}))) {
            mapElementList = jvm::jnew<MapElementList>(0);
        } else if (client::js5Archive23->isGroupReady(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{map->group, LABELS_SUFFIX}))) {
            mapElementList = MapElementList::create(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{map->group, LABELS_SUFFIX}), client::js5Archive23);
        } else {
            fileExists = false;
            mapFilesMissingCount++;
        }
    }
    if (!fileExists) {
        loadingScreenState = 1;
        return;
    }
    missingLocModelCount = 0;
    fileExists = true;
    int chunkX = 0;
    int chunkY = 0;
    for (id = 0; id < mapFilesBuffer.length(); id++) {
        jvm::JArray<int8_t> locData = locationMapFilesBuffer[id];
        if (locData != nullptr) {
            chunkY = (regionBitPacked[id] & 0xFF) * 64 - Camera::originY;
            chunkX = (regionBitPacked[id] >> 8) * 64 - Camera::originX;
            if (SceneGraph::dynamicMapRegion) {
                chunkY = 10;
                chunkX = 10;
            }
            fileExists &= areLocModelsReady(chunkX, chunkY, locData);
        }
        if (GlRenderer::enabled) {
            locData = underWaterLocationsMapFilesBuffer[id];
            if (locData != nullptr) {
                chunkX = (regionBitPacked[id] >> 8) * 64 - Camera::originX;
                chunkY = (regionBitPacked[id] & 0xFF) * 64 - Camera::originY;
                if (SceneGraph::dynamicMapRegion) {
                    chunkY = 10;
                    chunkX = 10;
                }
                fileExists &= areLocModelsReady(chunkX, chunkY, locData);
            }
        }
    }
    if (!fileExists) {
        loadingScreenState = 2;
        return;
    }
    if (loadingScreenState != 0) {
        Fonts::drawTextOnScreen(true, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::LOADING, COMPLETE_PERCENT}));
    }
    client::audioLoop();
    client::unload();
    bool hasUnderWaterMap = false;
    int i = 0;
    if (GlRenderer::enabled && Preferences::highWaterDetail) {
        for (i = 0; i < mapFilesBuffer.length(); i++) {
            if ((underWaterLocationsMapFilesBuffer[i] != nullptr) || (underWaterMapFilesBuffer[i] != nullptr)) {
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
                SceneGraph::renderFlags[i][chunkX][chunkY] = (int8_t)0;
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
        readStaticTerrain(false);
        ClientProt::ping(true);
        if (GlRenderer::enabled) {
            i = PlayerList::self->movementQueueX[0] >> 3;
            chunkX = PlayerList::self->movementQueueY[0] >> 3;
            FogManager::setLightPosition(chunkX, i);
        }
        readStaticLocs(false);
        if (npcSpawnsFilesBuffer != nullptr) {
            decodeNpcFiles();
        }
    }
    if (SceneGraph::dynamicMapRegion) {
        readDynamicTerrain(false);
        ClientProt::ping(true);
        if (GlRenderer::enabled) {
            i = PlayerList::self->movementQueueX[0] >> 3;
            chunkX = PlayerList::self->movementQueueY[0] >> 3;
            FogManager::setLightPosition(chunkX, i);
        }
        readDynamicLocs(false);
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
            readStaticTerrain(true);
            ClientProt::ping(true);
            readStaticLocs(true);
        }
        if (SceneGraph::dynamicMapRegion) {
            readDynamicTerrain(true);
            ClientProt::ping(true);
            readDynamicLocs(true);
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
    glModelsInvalidated = false;
    if (GameShell::frame != nullptr && Protocol::socket != nullptr && client::gameState == 25) {
        Protocol::outboundBuffer->p1isaac(20);
        Protocol::outboundBuffer->p4(1057001181);
    }
    if (!SceneGraph::dynamicMapRegion) {
        int maxRegionY = (SceneGraph::centralZoneY + 6) / 8;
        int minRegionY = (SceneGraph::centralZoneY - 6) / 8;
        chunkX = (SceneGraph::centralZoneX - 6) / 8;
        chunkY = (SceneGraph::centralZoneX + 6) / 8;
        for (int prefetchX = chunkX - 1; prefetchX <= chunkY + 1; prefetchX++) {
            for (int prefetchY = minRegionY - 1; prefetchY <= maxRegionY + 1; prefetchY++) {
                if ((prefetchX < chunkX) || (prefetchX > chunkY) || (prefetchY < minRegionY) || (prefetchY > maxRegionY)) {
                    client::js5Archive5->prefetchGroup(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{MAP_PREFIX, JagString::parseInt(prefetchX), UNDERSCORE, JagString::parseInt(prefetchY)}));
                    client::js5Archive5->prefetchGroup(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LOC_PREFIX, JagString::parseInt(prefetchX), UNDERSCORE, JagString::parseInt(prefetchY)}));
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

bool LoginManager::areLocModelsReady(int offsetX, int offsetY, jvm::JArray<int8_t> data) {
    bool allReady = true;
    int locId = -1;
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(data);
    while (true) {
        {
            int locIdDelta = buf->gVarSmart();
            if (locIdDelta == 0) {
                return allReady;
            }
            int packedPos = 0;
            locId += locIdDelta;
            bool locFound = false;
            while (true) {
                int locShape = 0;
                jvm::Ref<LocType> locType;
                do {
                    int tileX = 0;
                    int tileY = 0;
                    do {
                        do {
                            do {
                                do {
                                    int posDelta = 0;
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
                                    int localY = packedPos & 0x3F;
                                    int localX = (packedPos >> 6) & 0x3F;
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
                    missingLocModelCount++;
                }
            }
        }
        nextLoc_continue1:;
    }
}

void LoginManager::readDynamicLocs(bool underwater) {
    int8_t levelCount = 0;
    jvm::JArray<jvm::JArray<int8_t> > locFiles;
    if (GlRenderer::enabled && underwater) {
        locFiles = underWaterLocationsMapFilesBuffer;
        levelCount = (int8_t)1;
    } else {
        levelCount = (int8_t)4;
        locFiles = locationMapFilesBuffer;
    }
    for (int level = 0; level < levelCount; level++) {
        client::audioLoop();
        for (int chunkX = 0; chunkX < 13; chunkX++) {
            for (int chunkY = 0; chunkY < 13; chunkY++) {
                int chunkData = Protocol::buildAreaChunks[level][chunkX][chunkY];
                if (chunkData != -1) {
                    int srcLevel = (chunkData >> 24) & 0x3;
                    if (!underwater || (srcLevel == 0)) {
                        int rotation = (chunkData >> 1) & 0x3;
                        int srcChunkX = (chunkData >> 14) & 0x3FF;
                        int srcChunkY = (chunkData >> 3) & 0x7FF;
                        int packedRegion = srcChunkY / 8 + ((srcChunkX / 8) << 8);
                        for (int regionIdx = 0; regionIdx < regionBitPacked.length(); regionIdx++) {
                            if (regionBitPacked[regionIdx] == packedRegion && locFiles[regionIdx] != nullptr) {
                                readDynamicRegionLocs(PathFinder::collisionMaps, level, locFiles[regionIdx], srcLevel, rotation, chunkX * 8, chunkY * 8, underwater, (srcChunkX & 0x7) * 8, (srcChunkY & 0x7) * 8);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

void LoginManager::readDynamicRegionLocs(jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, int destLevel, jvm::JArray<int8_t> data, int srcLevel, int chunkRotation, int destBaseX, int destBaseY, bool underwater, int srcBaseX, int srcBaseY) {
    int locId = -1;
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(data);
    while (true) {
        int locIdDelta = buf->gVarSmart();
        if (locIdDelta == 0) {
            return;
        }
        locId += locIdDelta;
        int packedPos = 0;
        while (true) {
            int posDelta = buf->gsmarts();
            if (posDelta == 0) {
                break;
            }
            packedPos += posDelta - 1;
            int localY = packedPos & 0x3F;
            int localX = (packedPos >> 6) & 0x3F;
            int level = packedPos >> 12;
            int attributes = buf->g1();
            int locShape = attributes >> 2;
            int locRotation = attributes & 0x3;
            if (srcLevel == level && localX >= srcBaseX && localX < srcBaseX + 8 && srcBaseY <= localY && srcBaseY + 8 > localY) {
                jvm::Ref<LocType> locType = LocTypeList::get(locId);
                int destX = rotateLocX(localY & 0x7, chunkRotation, locRotation, locType->length, locType->width, localX & 0x7) + destBaseX;
                int destY = rotateLocY(locType->width, chunkRotation, locType->length, localX & 0x7, locRotation, localY & 0x7) + destBaseY;
                if (destX > 0 && destY > 0 && destX < 103 && destY < 103) {
                    jvm::Ref<CollisionMap> collisionMap = nullptr;
                    if (!underwater) {
                        int collisionLevel = destLevel;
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

int LoginManager::rotateLocX(int srcY, int chunkRotation, int locRotation, int locLength, int locWidth, int srcX) {
    if ((locRotation & 0x1) == 1) {
        int temp = locWidth;
        locWidth = locLength;
        locLength = temp;
    }
    int rotation = chunkRotation & 0x3;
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

int LoginManager::rotateLocY(int locWidth, int chunkRotation, int locLength, int srcX, int locRotation, int srcY) {
    if ((locRotation & 0x1) == 1) {
        int temp = locWidth;
        locWidth = locLength;
        locLength = temp;
    }
    int rotation = chunkRotation & 0x3;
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

void LoginManager::decodeNpcFiles() {
    int regionCount = npcSpawnsFilesBuffer.length();
    for (int i = 0; i < regionCount; i++) {
        if (npcSpawnsFilesBuffer[i] != nullptr) {
            int regionSlot = -1;
            for (int j = 0; j < decodedNpcRegionCount; j++) {
                if (decodedNpcRegions[j] == regionBitPacked[i]) {
                    regionSlot = j;
                    break;
                }
            }
            if (regionSlot == -1) {
                decodedNpcRegions[decodedNpcRegionCount] = regionBitPacked[i];
                regionSlot = decodedNpcRegionCount++;
            }
            int npcIndex = 0;
            jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(npcSpawnsFilesBuffer[i]);
            while (buf->offset < npcSpawnsFilesBuffer[i].length() && npcIndex < 511) {
                int npcSlot = (npcIndex++ << 6) | regionSlot;
                int packedSpawn = buf->g2();
                int spawnPlane = packedSpawn >> 14;
                int localX = (packedSpawn >> 7) & 0x3F;
                int tileX = localX + (regionBitPacked[i] >> 8) * 64 - Camera::originX;
                int localY = packedSpawn & 0x3F;
                int tileY = localY + (regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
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

void LoginManager::readDynamicTerrain(bool underwater) {
    int8_t levelCount = 0;
    jvm::JArray<jvm::JArray<int8_t> > terrainFiles;
    if (GlRenderer::enabled && underwater) {
        levelCount = (int8_t)1;
        terrainFiles = underWaterMapFilesBuffer;
    } else {
        terrainFiles = mapFilesBuffer;
        levelCount = (int8_t)4;
    }
    for (int level = 0; level < levelCount; level++) {
        client::audioLoop();
        for (int chunkX = 0; chunkX < 13; chunkX++) {
            for (int chunkY = 0; chunkY < 13; chunkY++) {
                int chunkData = Protocol::buildAreaChunks[level][chunkX][chunkY];
                bool found = false;
                if (chunkData != -1) {
                    int srcLevel = (chunkData >> 24) & 0x3;
                    if (!underwater || (srcLevel == 0)) {
                        int srcChunkY = (chunkData >> 3) & 0x7FF;
                        int rotation = (chunkData >> 1) & 0x3;
                        int srcChunkX = (chunkData >> 14) & 0x3FF;
                        int packedRegion = ((srcChunkX / 8) << 8) + srcChunkY / 8;
                        for (int regionIdx = 0; regionIdx < regionBitPacked.length(); regionIdx++) {
                            if (regionBitPacked[regionIdx] == packedRegion && terrainFiles[regionIdx] != nullptr) {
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
        MiniMenu::actions[0] = (int16_t)1005;
        MiniMenu::cursors[0] = MiniMenu::defaultCursorId;
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::updateAnimations(InterfaceList::topLevelInterface);
    }
    int i = 0;
    for (i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) {
            InterfaceList::rectangleRedraw[i] = true;
        }
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    tooltipComponent = nullptr;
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
    } else if (tooltipComponent != nullptr) {
        MiniMenu::renderTooltip(tooltipComponent, Cs1ScriptRunner::tooltipRenderY, Cs1ScriptRunner::tooltipRenderX);
    } else if (Cs1ScriptRunner::gameSceneTooltipX != -1) {
        MiniMenu::renderTooltip(nullptr, InterfaceList::viewportX, Cs1ScriptRunner::gameSceneTooltipX);
    }
    PadFocus::draw();  // not in Java
    i = Cs1ScriptRunner::isMenuOpen ? -1 : getActiveCursorId();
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
        for (int j = 0; j < InterfaceList::rectangles; j++) {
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

int LoginManager::getActiveCursorId() {
    return Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2 ? MiniMenu::cursors[MiniMenu::size - 2] : MiniMenu::cursors[MiniMenu::size - 1];
}

void LoginManager::readStaticTerrain(bool underwater) {
    int8_t levelCount = 0;
    jvm::JArray<jvm::JArray<int8_t> > terrainFiles;
    if (GlRenderer::enabled && underwater) {
        levelCount = (int8_t)1;
        terrainFiles = underWaterMapFilesBuffer;
    } else {
        levelCount = (int8_t)4;
        terrainFiles = mapFilesBuffer;
    }
    int regionCount = terrainFiles.length();
    int i = 0;
    int baseX = 0;
    int baseY = 0;
    jvm::JArray<int8_t> terrainData;
    for (i = 0; i < regionCount; i++) {
        baseX = (regionBitPacked[i] >> 8) * 64 - Camera::originX;
        baseY = (regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
        terrainData = terrainFiles[i];
        if (terrainData != nullptr) {
            client::audioLoop();
            SceneGraph::readTerrain(PathFinder::collisionMaps, underwater, SceneGraph::centralZoneX * 8 - 48, baseY, baseX, (SceneGraph::centralZoneY - 6) * 8, terrainData);
        }
    }
    for (i = 0; i < regionCount; i++) {
        baseX = (regionBitPacked[i] >> 8) * 64 - Camera::originX;
        baseY = (regionBitPacked[i] & 0xFF) * 64 - Camera::originY;
        terrainData = terrainFiles[i];
        if (terrainData == nullptr && SceneGraph::centralZoneY < 800) {
            client::audioLoop();
            for (int level = 0; level < levelCount; level++) {
                SceneGraph::clearTerrainRegion(level, baseY, baseX, 64, 64);
            }
        }
    }
}

void LoginManager::clearLoginScreenSprites() {
    menuBottomFillSprite = nullptr;
    menuHeaderFillSprite = nullptr;
    menuSideFillSprite = nullptr;
    menuHeaderEdgeSprite = nullptr;
    menuBottomEdgeSprite = nullptr;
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
    WALL_ROTATION_FLAGS = jvm::JArray<int>{16, 32, 64, 128};
    decodedNpcRegions = jvm::JArray<int>(64);
    LABELS_SUFFIX = JagString::parse(jvm::String("_labels"));
    COMPLETE_PERCENT = JagString::parse(jvm::String("<br>(X100(U(Y"));
}

} // namespace rt4
