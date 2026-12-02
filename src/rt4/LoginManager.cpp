// rt4/LoginManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LoginManager.h"

#include "rt4/AreaSoundManager.h"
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
    RT4_NOT_PORTED("LoginManager.loopAuto()");
    /* Java:
    {
        if (hopStep == 0) {
            return;
        }
        try {
            if (++hopLoops > 1500) {
                if (Protocol.socket != null) {
                    Protocol.socket.close();
                    Protocol.socket = null;
                }
                if (hopErrors >= 1) {
                    reply = -5;
                    hopStep = 0;
                    return;
                }
                hopLoops = 0;
                hopErrors++;
                hopStep = 1;
                if (client.worldListPort == client.worldListDefaultPort) {
                    client.worldListPort = client.worldListAlternatePort;
                } else {
                    client.worldListPort = client.worldListDefaultPort;
                }
            }
            if (hopStep == 1) {
                Protocol.socketRequest = GameShell.signLink.openSocket(client.worldListHostname, client.worldListPort);
                hopStep = 2;
            }
            int response;
            if (hopStep == 2) {
                if (Protocol.socketRequest.status == 2) {
                    throw new IOException();
                }
                if (Protocol.socketRequest.status != 1) {
                    return;
                }
                Protocol.socket = new BufferedSocket((Socket) Protocol.socketRequest.result, GameShell.signLink);
                Protocol.socketRequest = null;
                Protocol.socket.write(Protocol.outboundBuffer.data, Protocol.outboundBuffer.offset);
                if (client.musicChannel != null) {
                    client.musicChannel.pauseConsumptionCheck();
                }
                if (client.soundChannel != null) {
                    client.soundChannel.pauseConsumptionCheck();
                }
                response = Protocol.socket.read();
                if (client.musicChannel != null) {
                    client.musicChannel.pauseConsumptionCheck();
                }
                if (client.soundChannel != null) {
                    client.soundChannel.pauseConsumptionCheck();
                }
                if (response != 101) {
                    reply = response;
                    hopStep = 0;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                }
                hopStep = 3;
            }
            if (hopStep == 3) {
                if (Protocol.socket.available() < 2) {
                    return;
                }
                response = Protocol.socket.read() << 8 | Protocol.socket.read();
                WorldList.hopWorld(response);
                if (Player.worldId == -1) {
                    hopStep = 0;
                    reply = 6;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                }
                hopStep = 0;
                Protocol.socket.close();
                Protocol.socket = null;
                clear();
            }
        } catch (IOException ex) {
            if (Protocol.socket != null) {
                Protocol.socket.close();
                Protocol.socket = null;
            }
            if (hopErrors < 1) {
                if (client.worldListPort == client.worldListDefaultPort) {
                    client.worldListPort = client.worldListAlternatePort;
                } else {
                    client.worldListPort = client.worldListDefaultPort;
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
    */
}

// client!ri.a (B)V
void LoginManager::loop() {
    RT4_NOT_PORTED("LoginManager.loop()");
    /* Java:
    {
        if (step == 0 || step == 5) {
            return;
        }
        try {
            if (++loops > 2000) {
                if (Protocol.socket != null) {
                    Protocol.socket.close();
                    Protocol.socket = null;
                }
                if (errors >= 1) {
                    reply = -5;
                    step = 0;
                    return;
                }
                loops = 0;
                if (client.port == client.defaultPort) {
                    client.port = client.alternatePort;
                } else {
                    client.port = client.defaultPort;
                }
                step = 1;
                errors++;
            }
            if (step == 1) {
                if (GlobalJsonConfig.instance != null) {
                    client.hostname = GlobalJsonConfig.instance.ip_management;
                    client.port = GlobalJsonConfig.instance.server_port + client.worldListId;
                }
                Protocol.socketRequest = GameShell.signLink.openSocket(client.hostname, client.port);
                step = 2;
            }
            if (step == 2) {
                if (Protocol.socketRequest.status == 2) {
                    throw new IOException();
                }
                if (Protocol.socketRequest.status != 1) {
                    return;
                }
                Protocol.socket = new BufferedSocket((Socket) Protocol.socketRequest.result, GameShell.signLink);
                Protocol.socketRequest = null;
                long encodedName = Player.name37 = Player.usernameInput.encode37();
                Protocol.outboundBuffer.offset = 0;
                Protocol.outboundBuffer.p1(14);
                int nameHash = (int) (encodedName >> 16 & 0x1FL);
                Protocol.outboundBuffer.p1(nameHash);
                Protocol.socket.write(Protocol.outboundBuffer.data, 2);
                if (client.musicChannel != null) {
                    client.musicChannel.pauseConsumptionCheck();
                }
                if (client.soundChannel != null) {
                    client.soundChannel.pauseConsumptionCheck();
                }
                int response = Protocol.socket.read();
                if (client.musicChannel != null) {
                    client.musicChannel.pauseConsumptionCheck();
                }
                if (client.soundChannel != null) {
                    client.soundChannel.pauseConsumptionCheck();
                }
                if (response != 0) {
                    reply = response;
                    step = 0;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                }
                step = 3;
            }
            if (step == 3) {
                if (Protocol.socket.available() < 8) {
                    return;
                }
                Protocol.socket.read(0, 8, Protocol.inboundBuffer.data);
                Protocol.inboundBuffer.offset = 0;
                serverKey = Protocol.inboundBuffer.g8();
                int[] key = new int[4];
                Protocol.outboundBuffer.offset = 0;
                key[2] = (int) (serverKey >> 32);
                key[3] = (int) serverKey;
                key[1] = (int) (Math.random() * 9.9999999E7D);
                key[0] = (int) (Math.random() * 9.9999999E7D);
                Protocol.outboundBuffer.p1(10);
                Protocol.outboundBuffer.p4(key[0]);
                Protocol.outboundBuffer.p4(key[1]);
                Protocol.outboundBuffer.p4(key[2]);
                Protocol.outboundBuffer.p4(key[3]);
                Protocol.outboundBuffer.p8(Player.usernameInput.encode37());
                Protocol.outboundBuffer.pjstr(Player.password);
                if (GlobalConfig.LOGIN_EXTRA_INFO) {
                    Protocol.outboundBuffer.pjstr(JagString.parse(""));
                    Protocol.outboundBuffer.pjstr(JagString.parse(""));
                    Protocol.outboundBuffer.pjstr(JagString.parse(""));
                }
                Protocol.outboundBuffer.rsaenc(GlobalConfig.RSA_EXPONENT, GlobalConfig.RSA_MODULUS);
                buffer.offset = 0;
                if (client.gameState == 40) {
                    buffer.p1(18);
                } else {
                    buffer.p1(16);
                }
                int offset = 0;
                if (GlobalConfig.LOGIN_FAKE_IDX28) {
                    // pretend that we're loading the archive so we don't throw the packet size off
                    offset = 4;
                }
                buffer.p2(Protocol.outboundBuffer.offset + Buffer.gjstrlen(client.settings) + (159 + offset));
                buffer.p4(530);
                buffer.p1(loginType);
                buffer.p1(client.advertSuppressed ? 1 : 0);
                buffer.p1(1);
                buffer.p1(DisplayMode.getWindowMode());
                buffer.p2(GameShell.canvasWidth);
                buffer.p2(GameShell.canvasHeight);
                buffer.p1(Preferences.antiAliasingMode);
                client.writeUid(buffer);
                buffer.pjstr(client.settings);
                buffer.p4(client.affiliate);
                buffer.p4(Preferences.toInt());
                Preferences.sentToServer = true;
                buffer.p2(Protocol.verifyId);
                buffer.p4(client.js5Archive0.getChecksum());
                buffer.p4(client.js5Archive1.getChecksum());
                buffer.p4(client.js5Archive2.getChecksum());
                buffer.p4(client.js5Archive3.getChecksum());
                buffer.p4(client.js5Archive4.getChecksum());
                buffer.p4(client.js5Archive5.getChecksum());
                buffer.p4(client.js5Archive6.getChecksum());
                buffer.p4(client.js5Archive7.getChecksum());
                buffer.p4(client.js5Archive8.getChecksum());
                buffer.p4(client.js5Archive9.getChecksum());
                buffer.p4(client.js5Archive10.getChecksum());
                buffer.p4(client.js5Archive11.getChecksum());
                buffer.p4(client.js5Archive12.getChecksum());
                buffer.p4(client.js5Archive13.getChecksum());
                buffer.p4(client.js5Archive14.getChecksum());
                buffer.p4(client.js5Archive15.getChecksum());
                buffer.p4(client.js5Archive16.getChecksum());
                buffer.p4(client.js5Archive17.getChecksum());
                buffer.p4(client.js5Archive18.getChecksum());
                buffer.p4(client.js5Archive19.getChecksum());
                buffer.p4(client.js5Archive20.getChecksum());
                buffer.p4(client.js5Archive21.getChecksum());
                buffer.p4(client.js5Archive22.getChecksum());
                buffer.p4(client.js5Archive23.getChecksum());
                buffer.p4(client.js5Archive24.getChecksum());
                buffer.p4(client.js5Archive25.getChecksum());
                buffer.p4(client.js5Archive26.getChecksum());
                buffer.p4(client.js5Archive27.getChecksum());
                if (GlobalConfig.LOGIN_FAKE_IDX28) {
                    buffer.p4(0);
                }
                buffer.pdata(Protocol.outboundBuffer.data, Protocol.outboundBuffer.offset);
                Protocol.socket.write(buffer.data, buffer.offset);
                Protocol.outboundBuffer.setKey(key);
                for (int i = 0; i < 4; i++) {
                    key[i] += 50;
                }
                Protocol.inboundBuffer.setKey(key);
                step = 4;
            }
            if (step == 4) {
                if (Protocol.socket.available() < 1) {
                    return;
                }
                int reply = Protocol.socket.read();
                if (reply == 21) {
                    step = 7;
                } else if (reply == 29) {
                    step = 10;
                } else if (reply == 1) {
                    step = 5;
                    LoginManager.reply = reply;
                    return;
                } else if (reply == 2) {
                    step = 8;
                } else if (reply == 15) {
                    step = 0;
                    LoginManager.reply = reply;
                    return;
                } else if (reply == 23 && errors < 1) {
                    step = 1;
                    errors++;
                    loops = 0;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                } else {
                    LoginManager.reply = reply;
                    step = 0;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                }
            }
            if (step == 6) {
                Protocol.outboundBuffer.offset = 0;
                Protocol.outboundBuffer.p1isaac(17);
                Protocol.socket.write(Protocol.outboundBuffer.data, Protocol.outboundBuffer.offset);
                step = 4;
                return;
            }
            if (step == 7) {
                if (Protocol.socket.available() >= 1) {
                    hopTime = (Protocol.socket.read() + 3) * 60;
                    step = 0;
                    reply = 21;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                }
                return;
            }
            if (step == 10) {
                if (Protocol.socket.available() >= 1) {
                    disallowResult = Protocol.socket.read();
                    step = 0;
                    reply = 29;
                    Protocol.socket.close();
                    Protocol.socket = null;
                    return;
                }
                return;
            }
            if (step == 8) {
                if (Protocol.socket.available() < 14) {
                    return;
                }
                Protocol.socket.read(0, 14, Protocol.inboundBuffer.data);
                Protocol.inboundBuffer.offset = 0;
                staffModLevel = Protocol.inboundBuffer.g1();
                blackmarks = Protocol.inboundBuffer.g1();
                playerUnderage = Protocol.inboundBuffer.g1() == 1;
                parentalChatConsent = Protocol.inboundBuffer.g1() == 1;
                parentalAdvertConsent = Protocol.inboundBuffer.g1() == 1;
                mapQuickChat = Protocol.inboundBuffer.g1() == 1;
                MouseRecorder.enabled = Protocol.inboundBuffer.g1() == 1;
                PlayerList.selfId = Protocol.inboundBuffer.g2();
                playerMember = Protocol.inboundBuffer.g1() == 1;
                mapMembers = Protocol.inboundBuffer.g1() == 1;
                LocTypeList.setAllowMembers(mapMembers);
                ObjTypeList.setAllowMembers(mapMembers);
                if (!client.advertSuppressed) {
                    if (playerUnderage && !parentalAdvertConsent || playerMember) {
                        try {
                            ZAP.browserControlCall(GameShell.signLink.applet);
                        } catch (Throwable ignored) {
                        }
                    } else {
                        try {
                            UNZAP.browserControlCall(GameShell.signLink.applet);
                        } catch (Throwable ignored) {
                        }
                    }
                }
                Protocol.opcode = Protocol.inboundBuffer.g1isaac();
                Protocol.length = Protocol.inboundBuffer.g2();
                step = 9;
            }
            if (step == 9) {
                if (Protocol.socket.available() < Protocol.length) {
                    return;
                }
                Protocol.inboundBuffer.offset = 0;
                Protocol.socket.read(0, Protocol.length, Protocol.inboundBuffer.data);
                reply = 2;
                step = 0;
                client.resetGameSessionState();
                SceneGraph.centralZoneX = -1;
                Protocol.readRebuildPacket(false);
                Protocol.opcode = -1;
            }
        } catch (IOException ex) {
            if (Protocol.socket != null) {
                Protocol.socket.close();
                Protocol.socket = null;
            }
            if (errors >= 1) {
                step = 0;
                reply = -4;
            } else {
                step = 1;
                loops = 0;
                errors++;
                if (client.defaultPort == client.port) {
                    client.port = client.alternatePort;
                } else {
                    client.port = client.defaultPort;
                }
            }
        }
    }
    */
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
    RT4_NOT_PORTED("LoginManager.processLogout()");
    /* Java:
    {
        if (Protocol.socket != null) {
            Protocol.socket.close();
            Protocol.socket = null;
        }
        client.unload();
        SceneGraph.clear();
        int i;
        for (i = 0; i < 4; i++) {
            PathFinder.collisionMaps[i].clear();
        }
        WorldMap.clear(false);
        System.gc();
        MidiPlayer.playFadeOut();
        MidiPlayer.jingle = false;
        MusicPlayer.groupId = -1;
        AreaSoundManager.clear(true);
        SceneGraph.dynamicMapRegion = false;
        Camera.originY = 0;
        SceneGraph.centralZoneX = 0;
        SceneGraph.centralZoneY = 0;
        Camera.originX = 0;
        for (i = 0; i < MiniMap.hintMapMarkers.length; i++) {
            MiniMap.hintMapMarkers[i] = null;
        }
        PlayerList.size = 0;
        NpcList.size = 0;
        for (i = 0; i < 2048; i++) {
            PlayerList.players[i] = null;
            PlayerList.appearanceCache[i] = null;
        }
        for (i = 0; i < 32768; i++) {
            NpcList.npcs[i] = null;
        }
        for (int level = 0; level < 4; level++) {
            for (int x = 0; x < 104; x++) {
                for (int y = 0; y < 104; y++) {
                    SceneGraph.objStacks[level][x][y] = null;
                }
            }
        }
        Camera.resetCameraEffects();
        Protocol.verifyId = 0;
        VarpDomain.reset();
        InterfaceList.resetToLoginScreen(true);
        PluginRepository.OnLogout();
    }
    */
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
    RT4_NOT_PORTED("LoginManager.rebuildMap()");
    /* Java:
    {
        ClientProt.ping(false);
        mapFilesMissingCount = 0;
        boolean fileExists = true;
        int id;
        for (id = 0; id < mapFilesBuffer.length; id++) {
            if (mapFileIds[id] != -1 && mapFilesBuffer[id] == null) {
                mapFilesBuffer[id] = client.js5Archive5.fetchFile(mapFileIds[id], 0);
                if (mapFilesBuffer[id] == null) {
                    mapFilesMissingCount++;
                    fileExists = false;
                }
            }
            if (locationsMapFileIds[id] != -1 && locationMapFilesBuffer[id] == null) {
                locationMapFilesBuffer[id] = client.js5Archive5.fetchFile(locationsMapFileIds[id], regionsXteaKeys[id], 0);
                if (locationMapFilesBuffer[id] == null) {
                    fileExists = false;
                    mapFilesMissingCount++;
                }
            }

            if (GlRenderer.enabled) {
                if (underWaterMapFileIds[id] != -1 && underWaterMapFilesBuffer[id] == null) {
                    underWaterMapFilesBuffer[id] = client.js5Archive5.fetchFile(underWaterMapFileIds[id], 0);
                    if (underWaterMapFilesBuffer[id] == null) {
                        fileExists = false;
                        mapFilesMissingCount++;
                    }
                }
                if (underWaterLocationsMapFileIds[id] != -1 && underWaterLocationsMapFilesBuffer[id] == null) {
                    underWaterLocationsMapFilesBuffer[id] = client.js5Archive5.fetchFile(underWaterLocationsMapFileIds[id], 0);
                    if (underWaterLocationsMapFilesBuffer[id] == null) {
                        mapFilesMissingCount++;
                        fileExists = false;
                    }
                }
            }

            if (npcSpawnsFileIds != null && npcSpawnsFilesBuffer[id] == null && npcSpawnsFileIds[id] != -1) {
                npcSpawnsFilesBuffer[id] = client.js5Archive5.fetchFile(npcSpawnsFileIds[id], regionsXteaKeys[id], 0);
                if (npcSpawnsFilesBuffer[id] == null) {
                    mapFilesMissingCount++;
                    fileExists = false;
                }
            }
        }

        if (mapElementList == null) {
            if (map == null || !client.js5Archive23.isGroupNameValid(JagString.concatenate(new JagString[]{map.group, LABELS_SUFFIX}))) {
                mapElementList = new MapElementList(0);
            } else if (client.js5Archive23.isGroupReady(JagString.concatenate(new JagString[]{map.group, LABELS_SUFFIX}))) {
                mapElementList = MapElementList.create(JagString.concatenate(new JagString[]{map.group, LABELS_SUFFIX}), client.js5Archive23);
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
        int chunkX;
        int chunkY;
        for (id = 0; id < mapFilesBuffer.length; id++) {
            byte[] locData = locationMapFilesBuffer[id];
            if (locData != null) {
                chunkY = (regionBitPacked[id] & 0xFF) * 64 - Camera.originY;
                chunkX = (regionBitPacked[id] >> 8) * 64 - Camera.originX;
                if (SceneGraph.dynamicMapRegion) {
                    chunkY = 10;
                    chunkX = 10;
                }
                fileExists &= areLocModelsReady(chunkX, chunkY, locData);
            }
            if (GlRenderer.enabled) {
                locData = underWaterLocationsMapFilesBuffer[id];
                if (locData != null) {
                    chunkX = (regionBitPacked[id] >> 8) * 64 - Camera.originX;
                    chunkY = (regionBitPacked[id] & 0xFF) * 64 - Camera.originY;
                    if (SceneGraph.dynamicMapRegion) {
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
            Fonts.drawTextOnScreen(true, JagString.concatenate(new JagString[]{LocalizedText.LOADING, COMPLETE_PERCENT}));
        }

        client.audioLoop();
        client.unload();
        boolean hasUnderWaterMap = false;
        int i;
        if (GlRenderer.enabled && Preferences.highWaterDetail) {
            for (i = 0; i < mapFilesBuffer.length; i++) {
                if (underWaterLocationsMapFilesBuffer[i] != null || underWaterMapFilesBuffer[i] != null) {
                    hasUnderWaterMap = true;
                    break;
                }
            }
        }
        SceneGraph.init(GlRenderer.enabled ? GlobalConfig.TILE_DISTANCE : 25, hasUnderWaterMap);
        for (i = 0; i < 4; i++) {
            PathFinder.collisionMaps[i].clear();
        }
        for (i = 0; i < 4; i++) {
            for (chunkX = 0; chunkX < 104; chunkX++) {
                for (chunkY = 0; chunkY < 104; chunkY++) {
                    SceneGraph.renderFlags[i][chunkX][chunkY] = 0;
                }
            }
        }
        AreaSoundManager.clear(false);
        if (GlRenderer.enabled) {
            ShadowManager.shadowMapImage.clear();
            for (i = 0; i < 13; i++) {
                for (chunkX = 0; chunkX < 13; chunkX++) {
                    ShadowManager.shadows[i][chunkX].outputToSprite = true;
                }
            }
        }
        if (GlRenderer.enabled) {
            LightingManager.clearLightGrid();
        }
        if (GlRenderer.enabled) {
            FogManager.setDefaultChunksAtmosphere();
        }
        client.audioLoop();
        System.gc();
        ClientProt.ping(true);
        SceneGraph.load(false);
        if (!SceneGraph.dynamicMapRegion) {
            readStaticTerrain(false);
            ClientProt.ping(true);
            if (GlRenderer.enabled) {
                i = PlayerList.self.movementQueueX[0] >> 3;
                chunkX = PlayerList.self.movementQueueY[0] >> 3;
                FogManager.setLightPosition(chunkX, i);
            }
            readStaticLocs(false);
            if (npcSpawnsFilesBuffer != null) {
                decodeNpcFiles();
            }
        }
        if (SceneGraph.dynamicMapRegion) {
            readDynamicTerrain(false);
            ClientProt.ping(true);
            if (GlRenderer.enabled) {
                i = PlayerList.self.movementQueueX[0] >> 3;
                chunkX = PlayerList.self.movementQueueY[0] >> 3;
                FogManager.setLightPosition(chunkX, i);
            }
            readDynamicLocs(false);
        }
        client.unload();
        ClientProt.ping(true);
        SceneGraph.buildScene(PathFinder.collisionMaps, false);
        if (GlRenderer.enabled) {
            LightingManager.buildLightGrid();
        }
        ClientProt.ping(true);
        i = SceneGraph.firstVisibleLevel;
        if (i > Player.plane) {
            i = Player.plane;
        }
        if (i < Player.plane - 1) {
        }
        if (SceneGraph.allLevelsAreVisible()) {
            SceneGraph.setBaseLevel(0);
        } else {
            SceneGraph.setBaseLevel(SceneGraph.firstVisibleLevel);
        }
        SceneGraph.unload();
        if (GlRenderer.enabled && hasUnderWaterMap) {
            SceneGraph.setUnderwater(true);
            SceneGraph.load(true);
            if (!SceneGraph.dynamicMapRegion) {
                readStaticTerrain(true);
                ClientProt.ping(true);
                readStaticLocs(true);
            }
            if (SceneGraph.dynamicMapRegion) {
                readDynamicTerrain(true);
                ClientProt.ping(true);
                readDynamicLocs(true);
            }
            client.unload();
            ClientProt.ping(true);
            SceneGraph.buildScene(PathFinder.collisionMaps, true);
            ClientProt.ping(true);
            SceneGraph.unload();
            SceneGraph.setUnderwater(false);
        }
        if (GlRenderer.enabled) {
            for (chunkX = 0; chunkX < 13; chunkX++) {
                for (chunkY = 0; chunkY < 13; chunkY++) {
                    ShadowManager.shadows[chunkX][chunkY].buildShadowMesh(SceneGraph.tileHeights[0], chunkX * 8, chunkY * 8);
                }
            }
        }
        for (chunkX = 0; chunkX < 104; chunkX++) {
            for (chunkY = 0; chunkY < 104; chunkY++) {
                Protocol.spawnGroundObject(chunkY, chunkX);
            }
        }
        ScriptRunner.updateRoofRemovalMode();
        client.audioLoop();
        ChangeLocRequest.flush();
        client.unload();
        glModelsInvalidated = false;
        if (GameShell.frame != null && Protocol.socket != null && client.gameState == 25) {
            Protocol.outboundBuffer.p1isaac(20);
            Protocol.outboundBuffer.p4(1057001181);
        }
        if (!SceneGraph.dynamicMapRegion) {
            int maxRegionY = (SceneGraph.centralZoneY + 6) / 8;
            int minRegionY = (SceneGraph.centralZoneY - 6) / 8;
            chunkX = (SceneGraph.centralZoneX - 6) / 8;
            chunkY = (SceneGraph.centralZoneX + 6) / 8;
            for (int prefetchX = chunkX - 1; prefetchX <= chunkY + 1; prefetchX++) {
                for (int prefetchY = minRegionY - 1; prefetchY <= maxRegionY + 1; prefetchY++) {
                    if (prefetchX < chunkX || prefetchX > chunkY || prefetchY < minRegionY || prefetchY > maxRegionY) {
                        client.js5Archive5.prefetchGroup(JagString.concatenate(new JagString[]{MAP_PREFIX, JagString.parseInt(prefetchX), UNDERSCORE, JagString.parseInt(prefetchY)}));
                        client.js5Archive5.prefetchGroup(JagString.concatenate(new JagString[]{LOC_PREFIX, JagString.parseInt(prefetchX), UNDERSCORE, JagString.parseInt(prefetchY)}));
                    }
                }
            }
        }
        if (client.gameState == 28) {
            client.setGameState(10);
        } else {
            client.setGameState(30);
            if (Protocol.socket != null) {
                Protocol.outboundBuffer.p1isaac(110);
            }
        }
        WorldMap.restorePreviousMap();
        client.audioLoop();
        GameShell.resetTimer();
    }
    */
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
    RT4_NOT_PORTED("LoginManager.processInterface()");
    /* Java:
    {
        if (!Cs1ScriptRunner.isMenuOpen) {
            if (MiniMenu.clickProcessingState != 0) {
                ScriptRunner.interfaceMouseX = Mouse.lastHandledClickX;
                ScriptRunner.interfaceMouseY = Mouse.lastHandledClickY;
            } else if (Mouse.clickButton == 0) {
                ScriptRunner.interfaceMouseX = Mouse.lastMouseX;
                ScriptRunner.interfaceMouseY = Mouse.lastMouseY;
            } else {
                ScriptRunner.interfaceMouseX = Mouse.clickX;
                ScriptRunner.interfaceMouseY = Mouse.clickY;
            }
            MiniMenu.size = 1;
            MiniMenu.ops[0] = LocalizedText.CANCEL;
            MiniMenu.opBases[0] = JagString.EMPTY;
            MiniMenu.actions[0] = 1005;
            MiniMenu.cursors[0] = MiniMenu.defaultCursorId;
        }
        if (InterfaceList.topLevelInterface != -1) {
            InterfaceList.updateAnimations(InterfaceList.topLevelInterface);
        }
        int i;
        for (i = 0; i < InterfaceList.rectangles; i++) {
            if (InterfaceList.rectangleDirty[i]) {
                InterfaceList.rectangleRedraw[i] = true;
            }
            InterfaceList.rectangleDirtySnapshot[i] = InterfaceList.rectangleDirty[i];
            InterfaceList.rectangleDirty[i] = false;
        }
        tooltipComponent = null;
        Cs1ScriptRunner.gameSceneTooltipX = -1;
        InterfaceList.viewportX = -1;
        InterfaceList.mouseOverInventoryInterface = null;
        if (GlRenderer.enabled) {
            ScriptRunner.glSceneNeedsRender = true;
        }
        InterfaceList.currentRenderLoop = client.loop;
        if (InterfaceList.topLevelInterface != -1) {
            InterfaceList.rectangles = 0;
            Cs1ScriptRunner.renderTopLevelInterface();
        }
        if (GlRenderer.enabled) {
            GlRaster.resetClipRegion();
        } else {
            SoftwareRaster.resetClip();
        }
        if (!Cs1ScriptRunner.isMenuOpen) {
            PluginRepository.OnMiniMenuCreate();
        }
        MiniMenu.sort();
        if (Cs1ScriptRunner.isMenuOpen) {
            if (InterfaceList.useStyledMenu) {
                MiniMenu.drawB();
            } else {
                MiniMenu.drawA();
            }
        } else if (tooltipComponent != null) {
            MiniMenu.renderTooltip(tooltipComponent, Cs1ScriptRunner.tooltipRenderY, Cs1ScriptRunner.tooltipRenderX);
        } else if (Cs1ScriptRunner.gameSceneTooltipX != -1) {
            MiniMenu.renderTooltip(null, InterfaceList.viewportX, Cs1ScriptRunner.gameSceneTooltipX);
        }
        i = Cs1ScriptRunner.isMenuOpen ? -1 : getActiveCursorId();
        if (i == -1) {
            i = ScriptRunner.scriptCursorId;
        }
        InterfaceList.setCursor(i);
        if (MiniMenu.minimapWalkState == 1) {
            MiniMenu.minimapWalkState = 2;
        }
        if (Protocol.viewportWalkState == 1) {
            Protocol.viewportWalkState = 2;
        }
        if (Cheat.rectDebug == 3) {
            for (int j = 0; j < InterfaceList.rectangles; j++) {
                if (InterfaceList.rectangleDirtySnapshot[j]) {
                    if (GlRenderer.enabled) {
                        GlRaster.fillRectAlpha(InterfaceList.rectangleX[j], InterfaceList.rectangleY[j], InterfaceList.rectangleWidth[j], InterfaceList.rectangleHeight[j], 16711935, 128);
                    } else {
                        SoftwareRaster.fillRectAlpha(InterfaceList.rectangleX[j], InterfaceList.rectangleY[j], InterfaceList.rectangleWidth[j], InterfaceList.rectangleHeight[j], 16711935, 128);
                    }
                } else if (InterfaceList.rectangleRedraw[j]) {
                    if (GlRenderer.enabled) {
                        GlRaster.fillRectAlpha(InterfaceList.rectangleX[j], InterfaceList.rectangleY[j], InterfaceList.rectangleWidth[j], InterfaceList.rectangleHeight[j], 16711680, 128);
                    } else {
                        SoftwareRaster.fillRectAlpha(InterfaceList.rectangleX[j], InterfaceList.rectangleY[j], InterfaceList.rectangleWidth[j], InterfaceList.rectangleHeight[j], 16711680, 128);
                    }
                }
            }
        }
        AreaSoundManager.redraw(Protocol.sceneDelta, PlayerList.self.xFine, PlayerList.self.yFine, Player.plane);
        Protocol.sceneDelta = 0;
    }
    */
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
