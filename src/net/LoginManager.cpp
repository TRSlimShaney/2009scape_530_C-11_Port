#include "net/LoginManager.h"

#include <cstdlib>

#include "client/GameLoop.h"
#include "audio/AreaSoundManager.h"
#include "audio/MidiPlayer.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "cache/Js5.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/GlobalConfig.h"
#include "config/GlobalJsonConfig.h"
#include "config/Inv.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/MapElementList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "config/VarpDomain.h"
#include "core/Buffer.h"
#include "core/LinkedList.h"
#include "core/LocalizedText.h"
#include "core/Node.h"
#include "core/Packet.h"
#include "core/Text.h"
#include "gamepad/PadFocus.h"
#include "graphics/Atmosphere.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/Sprite.h"
#include "net/BufferedSocket.h"
#include "net/ClientProt.h"
#include "net/PrivilegedRequest.h"
#include "net/SignLink.h"
#include "ui/MapMarker.h"
#include "net/Protocol.h"
#include "net/ServerPackets.h"
#include "net/WorldList.h"
#include "script/Cs1ScriptRunner.h"
#include "script/ScriptRunner.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/Map.h"
#include "ui/MapList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/Effects.h"
#include "world/GroundItems.h"
#include "world/Lights.h"
#include "world/LocChanges.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/Terrain.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<Packet> LoginManager::buffer;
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
int LoginManager::ticksSinceLastPacket = 0;
int LoginManager::loginScreenId;
Ref<Sprite> LoginManager::menuSideFillSprite;
Ref<Sprite> LoginManager::menuHeaderFillSprite;
Ref<Sprite> LoginManager::menuHeaderEdgeSprite;
Ref<Sprite> LoginManager::menuBottomEdgeSprite;
Ref<Sprite> LoginManager::menuBottomFillSprite;
Ref<Component> LoginManager::tooltipComponent;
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
            Protocol::socket = makeRef<BufferedSocket>(castRef<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::socketRequest = nullptr;
            Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            client::ignoreAudioGap();
            response = Protocol::socket->read();
            client::ignoreAudioGap();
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
            response = Protocol::socket->read() << 8;
            response |= Protocol::socket->read();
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
            Protocol::socket = makeRef<BufferedSocket>(castRef<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::socketRequest = nullptr;
            int64_t encodedName = Player::name37 = Player::usernameInput.toBase37();
            Protocol::outboundBuffer->offset = 0;
            Protocol::outboundBuffer->p1(14);
            int nameHash = (int)((encodedName >> 16) & INT64_C(31));
            Protocol::outboundBuffer->p1(nameHash);
            Protocol::socket->write(Protocol::outboundBuffer->data, 2);
            client::ignoreAudioGap();
            int response = Protocol::socket->read();
            client::ignoreAudioGap();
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
            Array<int> key = Array<int>(4);
            Protocol::outboundBuffer->offset = 0;
            key[2] = (int)(serverKey >> 32);
            key[3] = (int)serverKey;
            key[1] = truncToInt(randomDouble() * 9.9999999E7);
            key[0] = truncToInt(randomDouble() * 9.9999999E7);
            Protocol::outboundBuffer->p1(10);
            Protocol::outboundBuffer->p4(key[0]);
            Protocol::outboundBuffer->p4(key[1]);
            Protocol::outboundBuffer->p4(key[2]);
            Protocol::outboundBuffer->p4(key[3]);
            Protocol::outboundBuffer->p8(Player::usernameInput.toBase37());
            Protocol::outboundBuffer->pjstr(Player::password);
            if (GlobalConfig::LOGIN_EXTRA_INFO) {
                Protocol::outboundBuffer->pjstr("");
                Protocol::outboundBuffer->pjstr("");
                Protocol::outboundBuffer->pjstr("");
            }
            Protocol::outboundBuffer->rsaenc(GlobalConfig::rsaKey());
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
            MouseRecorder::isWanted = Protocol::inboundBuffer->g1() == 1;
            PlayerList::selfId = Protocol::inboundBuffer->g2();
            playerMember = Protocol::inboundBuffer->g1() == 1;
            mapMembers = Protocol::inboundBuffer->g1() == 1;
            LocTypeList::setAllowMembers(mapMembers);
            ObjTypeList::setAllowMembers(mapMembers);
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
            MapPackets::readMap(*Protocol::inboundBuffer, Protocol::length);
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

void LoginManager::startLogin(Text username, Text password, int authType) {
    Player::password = password;
    loginType = authType;
    Player::usernameInput = username;
    if (Player::usernameInput == "" || Player::password == "") {
        reply = 3;
    } else if (Player::worldId == -1) {
        hopLoops = 0;
        hopErrors = 0;
        reply = -3;
        hopStep = 1;
        Ref<Buffer> hopBuffer = makeRef<Buffer>(128);
        hopBuffer->p1(10);
        hopBuffer->p2(truncToInt(randomDouble() * 99999.0));
        hopBuffer->p2(530);
        hopBuffer->p8(Player::usernameInput.toBase37());
        hopBuffer->p4(truncToInt(randomDouble() * 9.9999999E7));
        hopBuffer->pjstr(Player::password);
        hopBuffer->p4(truncToInt(randomDouble() * 9.9999999E7));
        hopBuffer->rsaenc(GlobalConfig::rsaKey());
        Protocol::outboundBuffer->offset = 0;
        Protocol::outboundBuffer->p1(210);
        Protocol::outboundBuffer->p1(hopBuffer->offset);
        Protocol::outboundBuffer->pdata(hopBuffer->data, hopBuffer->offset);
    } else {
        clear();
    }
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
    MidiPlayer::fadeOut();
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
    GroundItems::clear();
    Camera::release();
    Protocol::verifyId = 0;
    VarpDomain::reset();
    InterfaceList::resetToLoginScreen(true);
}

void LoginManager::reconnect() {
    Protocol::outboundBuffer->offset = 0;
    Protocol::opcode3 = -1;
    Cs1ScriptRunner::isMenuOpen = false;
    Protocol::length = 0;
    MiniMap::flagX = 0;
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
    Camera::mode = Camera::FOLLOW;
    client::setGameState(30);
    for (i = 0; i < 100; i++) {
        InterfaceList::rectangleDirty[i] = true;
    }
    ClientProt::sendWindowDetails();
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
        MiniMenu::opBases[0] = "";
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
    Raster::resetClip();
    if (!Cs1ScriptRunner::isMenuOpen) {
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
    if (MiniMenu::tileTargetState == 1) {
        MiniMenu::tileTargetState = 2;
    }
    if (MiniMenu::tileChoiceState == 1) {
        MiniMenu::tileChoiceState = 2;
    }
    if (Cheat::rectDebug == 3) {
        for (int j = 0; j < InterfaceList::rectangles; j++) {
            if (InterfaceList::rectangleDirtySnapshot[j]) {
                Raster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711935, 128);
            } else if (InterfaceList::rectangleRedraw[j]) {
                Raster::fillRectAlpha(InterfaceList::rectangleX[j], InterfaceList::rectangleY[j], InterfaceList::rectangleWidth[j], InterfaceList::rectangleHeight[j], 16711680, 128);
            }
        }
    }
    AreaSoundManager::update(GameLoop::undrawnCycles, PlayerList::self->xFine, PlayerList::self->yFine, Player::plane);
    GameLoop::undrawnCycles = 0;
}

int LoginManager::getActiveCursorId() {
    return Cheat::shiftClick && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MiniMenu::size > 2 ? MiniMenu::cursors[MiniMenu::size - 2] : MiniMenu::cursors[MiniMenu::size - 1];
}

void LoginManager::clearLoginScreenSprites() {
    menuBottomFillSprite = nullptr;
    menuHeaderFillSprite = nullptr;
    menuSideFillSprite = nullptr;
    menuHeaderEdgeSprite = nullptr;
    menuBottomEdgeSprite = nullptr;
}

void LoginManager::clinit() {
    buffer = makeRef<Packet>(5000);
}

} // namespace rt4
