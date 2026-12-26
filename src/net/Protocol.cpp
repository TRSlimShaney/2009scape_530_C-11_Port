#include "net/Protocol.h"

#include "audio/AreaSoundManager.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "audio/SynthSound.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/BasType.h"
#include "ui/DelayedStateChange.h"
#include "config/Inv.h"
#include "config/LocType.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/QuickChatPhrase.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/ServerActiveProperties.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/DateUtil.h"
#include "core/HashTable.h"
#include "core/HuffmanCodec.h"
#include "core/Text.h"
#include "core/LinkedList.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/MonotonicClock.h"
#include "core/Node.h"
#include "core/Packet.h"
#include "core/ErrorLog.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadKeys.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "graphics/Sprite.h"
#include "graphics/Sprites.h"
#include "net/BufferedSocket.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "net/PrivilegedRequest.h"
#include "net/ReflectionCheck.h"
#include "net/ServerPackets.h"
#include "net/SignLink.h"
#include "script/Cs1ScriptRunner.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/Cross.h"
#include "ui/DisplayMode.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MapMarker.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/MouseWheel.h"
#include "ui/OverheadChat.h"
#include "ui/StockMarketManager.h"
#include "ui/StockMarketOffer.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/Effects.h"
#include "world/Entity.h"
#include "world/GroundItems.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"
#include "world/Tile.h"

namespace rt4 {

Ref<Packet> Protocol::inboundBuffer;
Ref<Packet> Protocol::outboundBuffer;
Ref<BufferedSocket> Protocol::socket;
Ref<PrivilegedRequest> Protocol::socketRequest;
int Protocol::verifyId = 0;
int Protocol::opcode = 0;
int Protocol::length = 0;
int Protocol::mouseIdleSamples = 0;
bool Protocol::verifyIdChanged = false;
int Protocol::opcode4 = 0;
int Protocol::opcode3 = 0;
int Protocol::opcode2 = 0;
Ref<Component> Protocol::tooltipComponent;
int Protocol::tooltipTimer = 0;
bool Protocol::cameraPositionChanged = true;
int Protocol::logoutOnDisconnectTimer = 0;
Ref<BufferedSocket> Protocol::previousSocket;
int Protocol::sceneDelta = 0;
int Protocol::cameraSendCooldown = 0;
int Protocol::viewportWalkState = 0;
bool Protocol::prevFocus = true;
Ref<PrivilegedRequest> Protocol::openUrlRequest;
bool Protocol::newTab;
int Protocol::ticksSinceWrite = 0;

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
        const ServerPacket* const packet = ServerPackets::find(opcode);
        length = packet == nullptr ? 0 : packet->length;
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
    const ServerPacket* const packet = ServerPackets::find(opcode);
    if (packet == nullptr) {
        reportError(jvm::String("T1 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length));
        LoginManager::processLogout();
        return true;
    }
    packet->read(*inboundBuffer, length);
    opcode = -1;
    return true;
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
        jvm::String errorMsg = jvm::String("T2 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length) + jvm::String(",") + jvm::str((Camera::originX + PlayerList::self->steps[0].x)) + jvm::String(",") + jvm::str((PlayerList::self->steps[0].y + Camera::originY)) + jvm::String(" - ");
        for (int i = 0; i < length && i < 50; i++) {
            errorMsg = errorMsg + jvm::str(inboundBuffer->data[i]) + jvm::String(",");
        }
        reportError(errorMsg, ex);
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
    Ref<Object> mouseRecorder = MouseRecorder::instance->lock;
    int offset = 0;
    int type = 0;
    int i = 0;
    int y = 0;
    int x = 0;
    int dx = 0;
    int dy = 0;
    {
        JSYNCHRONIZED(mouseRecorder->javaMonitor());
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
        outboundBuffer->p2add(truncToInt(Camera::pitch));
        outboundBuffer->ip2(truncToInt(Camera::yaw));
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
    MapLoader::updateLevel();
    if (client::gameState != 30) {
        return;
    }
    LocChanges::update();
    SoundPlayer::update();
    MusicPlayer::update();
    LoginManager::ticksSinceLastPacket++;
    if (LoginManager::ticksSinceLastPacket > 750) {
        handleConnectionLost();
        return;
    }
    PlayerList::update();
    NpcList::update();
    OverheadChat::loop();
    if (WorldMap::component != nullptr) {
        WorldMap::updateZoomAndScroll();
    }
    VarpDomain::update();
    DelayedStateChange::applyAll();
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
    Ref<Component> component;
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
    Ref<Component> prevTooltip = tooltipComponent;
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
        Ref<Component> priorityComponent;
        Ref<Component> prioritySource;
        Ref<HookRequest> priorityRequest;
        do {
            priorityRequest = InterfaceList::highPriorityRequests->removeHead();
            if (priorityRequest == nullptr) {
                while (true) {
                    do {
                        priorityRequest = InterfaceList::mediumPriorityRequests->removeHead();
                        if (priorityRequest == nullptr) {
                            while (true) {
                                do {
                                    priorityRequest = InterfaceList::lowPriorityRequests->removeHead();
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
                                            Cheat::teleport(PlayerList::self->steps[0].x + Camera::originX, PlayerList::self->steps[0].y + Camera::originY, y);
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
                                            bool pathFound = PathFinder::walkToOrNear(MiniMenu::clickTileX, MiniMenu::clickTileY, PathFinder::CLICK);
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
                                        Camera::update();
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
                                        if (MiniMap::jitterTimer > 500) {
                                            MiniMap::jitterTimer = 0;
                                            const int which = (int)(randomDouble() * 8.0);
                                            if ((which & 0x1) == 1) {
                                                MiniMap::compassAngleOffset += MiniMap::angleJitterStep;
                                            }
                                            if ((which & 0x2) == 2) {
                                                MiniMap::zoomOffset += MiniMap::zoomJitterStep;
                                            }
                                        }
                                        if (MiniMap::compassAngleOffset < -60) {
                                            MiniMap::angleJitterStep = 2;
                                        }
                                        if (MiniMap::zoomOffset < -20) {
                                            MiniMap::zoomJitterStep = 1;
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

void Protocol::setVerifyId(int id) {
    verifyId = (id + 1) & 0xFFFF;
    verifyIdChanged = true;
}

void Protocol::transmitVerifyId() {
    outboundBuffer->p1isaac(ClientProt::TRANSMITVAR_VERIFYID);
    outboundBuffer->p2(verifyId);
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
                Ref<Component> comp = InterfaceList::getComponent(menuW);
                Ref<ServerActiveProperties> props = InterfaceList::getServerActiveProperties(comp);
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

void Protocol::clinit() {
    inboundBuffer = makeRef<Packet>(65536);
    outboundBuffer = makeRef<Packet>(5000);
}

} // namespace rt4
