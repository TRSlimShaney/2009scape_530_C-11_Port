#include "rt4/ScriptRunner.h"

#include <cmath>

#include "rt4/AbstractWorld.h"
#include "rt4/BasType.h"
#include "rt4/Base37.h"
#include "rt4/BrowserControl.h"
#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/CharUtils.h"
#include "rt4/Chat.h"
#include "rt4/Cheat.h"
#include "rt4/ClanChat.h"
#include "rt4/ClanMember.h"
#include "rt4/ClientProt.h"
#include "rt4/ClientScript.h"
#include "rt4/ClientScriptList.h"
#include "rt4/ColorUtils.h"
#include "rt4/Component.h"
#include "rt4/ComponentPointer.h"
#include "rt4/CreateManager.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/DateUtil.h"
#include "rt4/DelayedStateChange.h"
#include "rt4/DisplayMode.h"
#include "rt4/Entity.h"
#include "rt4/EnumType.h"
#include "rt4/EnumTypeList.h"
#include "rt4/Find.h"
#include "rt4/FogManager.h"
#include "rt4/Font.h"
#include "rt4/FontMetricsList.h"
#include "rt4/Fonts.h"
#include "rt4/FriendsList.h"
#include "rt4/GameShell.h"
#include "rt4/GlModel.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/GoSubFrame.h"
#include "rt4/HashTable.h"
#include "rt4/HitBarList.h"
#include "rt4/HookRequest.h"
#include "rt4/IgnoreList.h"
#include "rt4/IntNode.h"
#include "rt4/InterfaceList.h"
#include "rt4/Inv.h"
#include "rt4/InvType.h"
#include "rt4/InvTypeList.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Js5GlTextureProvider.h"
#include "rt4/Js5NetQueue.h"
#include "rt4/Keyboard.h"
#include "rt4/LightingManager.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/Map.h"
#include "rt4/MapElementList.h"
#include "rt4/MapList.h"
#include "rt4/MapMarker.h"
#include "rt4/MaterialManager.h"
#include "rt4/MathUtils.h"
#include "rt4/MidiPlayer.h"
#include "rt4/MiniMap.h"
#include "rt4/MiniMenu.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Mouse.h"
#include "rt4/MusicPlayer.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/OverheadChat.h"
#include "rt4/Packet.h"
#include "rt4/ParamType.h"
#include "rt4/ParamTypeList.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/PadControls.h"
#include "rt4/PadSky.h"
#include "rt4/PadTargets.h"
#include "rt4/Player.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/PlayerList.h"
#include "rt4/PlayerSkillXpTable.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/ProjAnim.h"
#include "rt4/ProjAnimNode.h"
#include "rt4/Protocol.h"
#include "rt4/QuickChatCatType.h"
#include "rt4/QuickChatCatTypeList.h"
#include "rt4/QuickChatPhrase.h"
#include "rt4/QuickChatPhraseType.h"
#include "rt4/QuickChatPhraseTypeList.h"
#include "rt4/Rasteriser.h"
#include "rt4/RawModel.h"
#include "rt4/SceneGraph.h"
#include "rt4/Scenery.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/SignLink.h"
#include "rt4/SmaaMenu.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareFont.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoundPlayer.h"
#include "rt4/SpotAnim.h"
#include "rt4/SpotAnimNode.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/Sprites.h"
#include "rt4/StockMarketManager.h"
#include "rt4/StockMarketOffer.h"
#include "rt4/StringUtils.h"
#include "rt4/StructType.h"
#include "rt4/StructTypeList.h"
#include "rt4/TextureProvider.h"
#include "rt4/Tile.h"
#include "rt4/TracingException.h"
#include "rt4/VarcDomain.h"
#include "rt4/VarpDomain.h"
#include "rt4/Wall.h"
#include "rt4/WordPack.h"
#include "rt4/World.h"
#include "rt4/WorldInfo.h"
#include "rt4/WorldList.h"
#include "rt4/WorldMap.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::Ref<JagString> > ScriptRunner::stringStack;
jvm::JArray<int> ScriptRunner::intStack;
jvm::Ref<JagString> ScriptRunner::EMPTY_STRING;
jvm::Ref<JagString> ScriptRunner::DOUBLE_COLON;
jvm::Ref<JagString> ScriptRunner::EVENT_OPBASE;
jvm::Ref<JagString> ScriptRunner::ERROR_VIA;
jvm::Ref<JagString> ScriptRunner::IMG0;
jvm::Ref<JagString> ScriptRunner::CLIENTSCRIPT_ERROR;
jvm::Ref<JagString> ScriptRunner::IMG1;
jvm::Ref<jext::java_util_Calendar> ScriptRunner::aCalendar2;
jvm::Ref<JagString> ScriptRunner::CS_ERROR;
jvm::JArray<jvm::Ref<GoSubFrame> > ScriptRunner::callStack;
jvm::JArray<int> ScriptRunner::globalArrayLengths;
jvm::JArray<jvm::JArray<int> > ScriptRunner::globalArrays;
jvm::Ref<JagString> ScriptRunner::ERROR_IN;
jvm::Ref<JagString> ScriptRunner::SPACE;
jvm::Ref<JagString> ScriptRunner::SLASH;
jvm::Ref<JagString> ScriptRunner::WWW;
jvm::Ref<JagString> ScriptRunner::WWW_QA;
jvm::Ref<JagString> ScriptRunner::PARAM_SETTINGS;
jvm::Ref<JagString> ScriptRunner::HTTP_PREFIX;
jvm::Ref<JagString> ScriptRunner::DOMAIN_LANG;
jvm::Ref<JagString> ScriptRunner::PARAM_AFFILIATE;
jvm::JArray<jvm::JArray<int> > ScriptRunner::tileEntityCounts;
jvm::Ref<JagString> ScriptRunner::DASH;
jvm::Ref<JagString> ScriptRunner::SHOWING_VIDEO_AD;
jvm::Ref<JagString> ScriptRunner::ERROR_NONEXISTENT_GOSUB;
jvm::Ref<JagString> ScriptRunner::BR_TAG;
jvm::Ref<QuickChatPhrase> ScriptRunner::activePhrase;
jvm::Ref<Component> ScriptRunner::staticActiveComponent1;
jvm::Ref<Component> ScriptRunner::staticActiveComponent2;
jvm::JArray<jvm::Ref<JagString> > ScriptRunner::stringLocals;
jvm::JArray<int> ScriptRunner::intLocals;
int ScriptRunner::fp = 0;
int16_t ScriptRunner::nearZoom = (int16_t)256;
int16_t ScriptRunner::farZoom = (int16_t)205;
int16_t ScriptRunner::minZoom = (int16_t)1;
int16_t ScriptRunner::maxZoom = (int16_t)32767;
int ScriptRunner::viewportWidth = 0;
int ScriptRunner::viewportHeight = 0;
int ScriptRunner::viewportTop = 0;
int ScriptRunner::viewportLeft = 0;
int ScriptRunner::viewportZoom = 0;
int16_t ScriptRunner::maxFov = (int16_t)32767;
int16_t ScriptRunner::minFov = (int16_t)1;
int ScriptRunner::renderCycle = 0;
bool ScriptRunner::loadingScene = true;
int ScriptRunner::scriptCursorId = -1;
bool ScriptRunner::neverRemoveRoofs = false;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > ScriptRunner::roofVisibility;
int16_t ScriptRunner::minViewDistance = (int16_t)256;
bool ScriptRunner::glSceneNeedsRender = false;
jvm::JArray<int> ScriptRunner::roofGroupMinX;
jvm::JArray<int> ScriptRunner::roofGroupMaxX;
jvm::JArray<int> ScriptRunner::roofGroupMinZ;
jvm::JArray<int> ScriptRunner::roofGroupMaxZ;
jvm::JArray<int> ScriptRunner::roofGroupMaxHeight;
jvm::Ref<JagString> ScriptRunner::url;
int ScriptRunner::screenY = -1;
int16_t ScriptRunner::maxViewDistance = (int16_t)320;
int ScriptRunner::screenX = -1;
int ScriptRunner::interfaceMouseY;
int ScriptRunner::interfaceMouseX;

ScriptRunner::ScriptRunner() {
}

ScriptRunner::~ScriptRunner() {
}

void ScriptRunner::calculateViewportBounds(int width, int top, int height, int left, bool fillBackground) {
    if (width < 1) {
        width = 1;
    }
    if (height < 1) {
        height = 1;
    }
    if (GlRenderer::enabled) {
        int heightDelta = height - 334;
        if (heightDelta < 0) {
            heightDelta = 0;
        } else if (heightDelta > 100) {
            heightDelta = 100;
        }
        int zoom = heightDelta * (farZoom - nearZoom) / 100 + nearZoom;
        if (minZoom > zoom) {
            zoom = (int)minZoom;
        } else if (maxZoom < zoom) {
            zoom = (int)maxZoom;
        }
        int fov = jvm::idiv(zoom * height * 512, (width * 334));
        int adjustedDim = 0;
        int padding = 0;
        int16_t fovLimit = 0;
        if (fov < minFov) {
            fovLimit = minFov;
            zoom = jvm::idiv(width * 334 * fovLimit, (height * 512));
            if (maxZoom < zoom) {
                zoom = (int)maxZoom;
                adjustedDim = jvm::idiv(height * 512 * zoom, (fovLimit * 334));
                padding = (width - adjustedDim) / 2;
                if (fillBackground) {
                    GlRaster::resetClipRegion();
                    GlRaster::fillRect(left, top, padding, height, 0);
                    GlRaster::fillRect(width + left - padding, top, padding, height, 0);
                }
                left += padding;
                width -= padding * 2;
            }
        } else if (maxFov < fov) {
            fovLimit = maxFov;
            zoom = jvm::idiv(fovLimit * width * 334, (height * 512));
            if (minZoom > zoom) {
                zoom = (int)minZoom;
                adjustedDim = jvm::idiv(fovLimit * width * 334, (zoom * 512));
                padding = (height - adjustedDim) / 2;
                if (fillBackground) {
                    GlRaster::resetClipRegion();
                    GlRaster::fillRect(left, top, width, padding, 0);
                    GlRaster::fillRect(left, top + height - padding, width, padding, 0);
                }
                height -= padding * 2;
                top += padding;
            }
        }
        viewportZoom = zoom * height / 334;
    }
    viewportWidth = (int)(int16_t)width;
    viewportHeight = (int)(int16_t)height;
    viewportTop = top;
    viewportLeft = left;
}

void ScriptRunner::renderGameScene(int height, bool minimapOnly, int left, int width, int top) {
    renderCycle++;
    clearTileEntityCounts();
    if (!minimapOnly) {
        addPlayersToScene(true);
        addNpcsToScene(true);
        addPlayersToScene(false);
    }
    addNpcsToScene(false);
    if (!minimapOnly) {
        updateSceneProjectiles();
    }
    updateSceneSpotAnims();
    if (GlRenderer::enabled) {
        calculateViewportBounds(width, top, height, left, true);
        left = viewportLeft;
        top = viewportTop;
        width = viewportWidth;
        height = viewportHeight;
    }
    int savedRenderX = 0;
    int savedRenderZ = 0;
    if (Camera::cameraType == 1) {
        savedRenderZ = (Camera::yawDrift + jvm::d2i(Camera::yawTarget)) & 0x7FF;
        savedRenderX = jvm::d2i(Camera::pitchTarget);
        if (savedRenderX < Camera::maxPitchDistance / 256) {
            savedRenderX = Camera::maxPitchDistance / 256;
        }
        if (Camera::customCameraActive[4] && Camera::cameraAmplitude[4] + 128 > savedRenderX) {
            savedRenderX = Camera::cameraAmplitude[4] + 128;
        }
        Camera::calculateRenderPosition(Camera::cameraX, height, SceneGraph::getTileHeight(Player::plane, PadSky::x(), PadSky::y()) - 50, Camera::ZOOM - -(savedRenderX * 3), savedRenderZ, Camera::cameraY, savedRenderX);
    }
    savedRenderZ = Camera::renderZ;
    savedRenderX = Camera::renderX;
    int savedRenderY = Camera::renderY;
    int savedCameraPitch = Camera::cameraPitch;
    int savedCameraYaw = Camera::cameraYaw;
    int i = 0;
    int shakeOffset = 0;
    for (i = 0; i < 5; i++) {
        if (Camera::customCameraActive[i]) {
            shakeOffset = jvm::d2i(((double)(-Camera::cameraJitter[i]) + (double)(Camera::cameraJitter[i] * 2 + 1) * jvm::mathRandom() + std::sin((double)Protocol::cameraShakePhase[i] * ((double)Camera::cameraFrequency[i] / 100.0)) * (double)Camera::cameraAmplitude[i]));
            if (i == 3) {
                Camera::cameraYaw = (shakeOffset + Camera::cameraYaw) & 0x7FF;
            }
            if (i == 4) {
                Camera::cameraPitch += shakeOffset;
                if (Camera::cameraPitch < 128) {
                    Camera::cameraPitch = 128;
                }
                if (Camera::cameraPitch > 383) {
                    Camera::cameraPitch = 383;
                }
            }
            if (i == 2) {
                Camera::renderY += shakeOffset;
            }
            if (i == 1) {
                Camera::renderZ += shakeOffset;
            }
            if (i == 0) {
                Camera::renderX += shakeOffset;
            }
        }
    }
    updateRoofVisibilityGroups();
    if (GlRenderer::enabled) {
        GlRaster::setClip(left, top, left + width, top - -height);
        float pitchDegrees = (float)Camera::cameraPitch * 0.17578125f;
        float yawDegrees = (float)Camera::cameraYaw * 0.17578125f;
        if (Camera::cameraType == 3) {
            pitchDegrees = Camera::pitchRadians * 360.0f / 6.2831855f;
            yawDegrees = Camera::yawRadians * 360.0f / 6.2831855f;
        }
        GlRenderer::setupPerspectiveView(left, top, width, height, width / 2 + left, top - -(height / 2), pitchDegrees, yawDegrees, viewportZoom, viewportZoom);
    } else {
        SoftwareRaster::setClip(left, top, width + left, height + top);
        Rasteriser::prepare();
    }
    if (Cs1ScriptRunner::isMenuOpen || (interfaceMouseX < left) || (interfaceMouseX >= width + left) || (top > interfaceMouseY) || (height + top <= interfaceMouseY)) {
        RawModel::allowInput = false;
        MiniMenu::pickResultCount = 0;
    } else {
        RawModel::allowInput = true;
        MiniMenu::pickResultCount = 0;
        shakeOffset = Rasteriser::screenUpperX;
        int screenLowerY = Rasteriser::screenLowerY;
        i = Rasteriser::screenLowerX;
        GlModel::pickScreenX = i + jvm::idiv((shakeOffset - i) * (-left + interfaceMouseX), width);
        int screenUpperY = Rasteriser::screenUpperY;
        RawModel::pickScreenY = jvm::idiv((screenUpperY - screenLowerY) * (interfaceMouseY - top), height) + screenLowerY;
    }
    client::audioLoop();
    int8_t roofCycle = getRoofRemovalMode() == 2 ? (int8_t)renderCycle : (int8_t)1;
    if (GlRenderer::enabled) {
        GlRenderer::restoreLighting();
        GlRenderer::setDepthTestEnabled(true);
        GlRenderer::setFogEnabled(true);
        if (client::gameState == 10) {
            shakeOffset = FogManager::updateAtmosphere(Protocol::sceneDelta, Camera::renderY >> 10, Preferences::brightness, Camera::renderX >> 10);
        } else {
            shakeOffset = FogManager::updateAtmosphere(Protocol::sceneDelta, PlayerList::self->movementQueueY[0] >> 3, Preferences::brightness, PlayerList::self->movementQueueX[0] >> 3);
        }
        LightingManager::updateAllLightAnimations(client::loop, !Preferences::flickeringEffectsOn);
        GlRenderer::clearColorAndDepthBuffers(shakeOffset);
        MaterialManager::setCameraTransform(Camera::cameraPitch, Camera::renderY, Camera::renderZ, Camera::renderX, Camera::cameraYaw);
        GlRenderer::animationClock = client::loop;
        SceneGraph::setPlainTile(Camera::renderX, Camera::renderZ, Camera::renderY, Camera::cameraPitch, Camera::cameraYaw, roofVisibility, roofGroupMaxHeight, roofGroupMinX, roofGroupMaxX, roofGroupMaxZ, roofGroupMinZ, Player::plane + 1, roofCycle, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
        glSceneNeedsRender = true;
        LightingManager::resetActiveLights();
        MaterialManager::setCameraTransform(0, 0, 0, 0, 0);
        // This port's own (off by default): the scene is done, what follows is drawn over it.
        GlRenderer::antiAliasViewport();
        client::audioLoop();
        clearSceneScenery();
        drawOverheads(top, width, left, viewportZoom, height, viewportZoom);
        MiniMap::renderHeadHints(width, left, height, viewportZoom, viewportZoom, top);
    } else {
        SoftwareRaster::fillRect(left, top, width, height, 0);
        SceneGraph::setPlainTile(Camera::renderX, Camera::renderZ, Camera::renderY, Camera::cameraPitch, Camera::cameraYaw, roofVisibility, roofGroupMaxHeight, roofGroupMinX, roofGroupMaxX, roofGroupMaxZ, roofGroupMinZ, Player::plane + 1, roofCycle, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
        client::audioLoop();
        clearSceneScenery();
        drawOverheads(top, width, left, 256, height, 256);
        MiniMap::renderHeadHints(width, left, height, 256, 256, top);
    }
    (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->resetAnimatedTextures(Protocol::sceneDelta);
    Player::renderCross(width, top, height, left);
    Camera::cameraPitch = savedCameraPitch;
    Camera::renderY = savedRenderY;
    Camera::renderZ = savedRenderZ;
    Camera::renderX = savedRenderX;
    Camera::cameraYaw = savedCameraYaw;
    if (loadingScene && client::js5NetQueue->getUrgentRequestCount() == 0) {
        loadingScene = false;
    }
    if (loadingScene) {
        if (GlRenderer::enabled) {
            GlRaster::fillRect(left, top, width, height, 0);
        } else {
            SoftwareRaster::fillRect(left, top, width, height, 0);
        }
        Fonts::drawTextOnScreen(false, LocalizedText::LOADING);
    }
    if (!minimapOnly && !loadingScene && PadControls::playing()) {  // not in Java
        PadTargets::scene(left, top, width, height);
    } else if (!minimapOnly && !loadingScene && !Cs1ScriptRunner::isMenuOpen && left <= interfaceMouseX && width + left > interfaceMouseX && top <= interfaceMouseY && height + top > interfaceMouseY) {
        MiniMenu::addEntries(top, width, height, left, interfaceMouseY, interfaceMouseX);
    }
}

void ScriptRunner::drawOverheads(int top, int width, int left, int zoomH, int height, int zoomV) {
    OverheadChat::size = 0;
    int entityIndex = 0;
    int spriteHeight = 0;
    int yOffset = 0;
    int overheadHeight = 0;
    int baseHeight = 0;
    int posY = 0;
    int fillWidth = 0;
    for (entityIndex = -1; entityIndex < PlayerList::size + NpcList::size; entityIndex++) {
        jvm::Ref<PathingEntity> entity;
        if (entityIndex == -1) {
            entity = PlayerList::self;
        } else if (PlayerList::size > entityIndex) {
            entity = PlayerList::players[PlayerList::ids[entityIndex]];
        } else {
            entity = NpcList::npcs[NpcList::ids[entityIndex - PlayerList::size]];
        }
        if (entity != nullptr && entity->isVisible()) {
            setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
            if (entityIndex >= PlayerList::size) {
                (void)0;
            } else {
                (void)0;
            }
            jvm::Ref<NpcType> npcType;
            if (jvm::instanceOf<Npc>(entity)) {
                npcType = (jvm::jcast<Npc>(entity))->type;
                if (npcType->multiNpcs != nullptr) {
                    npcType = npcType->getMultiNpc();
                }
                if (npcType == nullptr) {
                    continue;
                }
            }
            int markerIndex = 0;
            if (entityIndex >= PlayerList::size) {
                npcType = (jvm::jcast<Npc>(entity))->type;
                if (npcType->multiNpcs != nullptr) {
                    npcType = npcType->getMultiNpc();
                }
                if (npcType->headicon >= 0 && Sprites::headiconPrayers.length() > npcType->headicon) {
                    if (npcType->iconHeight == -1) {
                        overheadHeight = entity->getModelHeight() + 15;
                    } else {
                        overheadHeight = npcType->iconHeight + 15;
                    }
                    setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, overheadHeight, width >> 1);
                    if (screenX > -1) {
                        Sprites::headiconPrayers[npcType->headicon]->render(left + screenX - 12, top + -30 - -screenY);
                    }
                }
                jvm::JArray<jvm::Ref<MapMarker> > npcHintMarkers = MiniMap::hintMapMarkers;
                for (baseHeight = 0; baseHeight < npcHintMarkers.length(); baseHeight++) {
                    jvm::Ref<MapMarker> npcMarker = npcHintMarkers[baseHeight];
                    if (npcMarker != nullptr && npcMarker->type == 1 && npcMarker->actorTargetId == NpcList::ids[entityIndex - PlayerList::size] && client::loop % 20 < 10) {
                        if (npcType->iconHeight == -1) {
                            posY = entity->getModelHeight() + 15;
                        } else {
                            posY = npcType->iconHeight + 15;
                        }
                        setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, posY, width >> 1);
                        if (screenX > -1) {
                            Sprites::headhints[npcMarker->arrowSpriteId]->render(left + screenX - 12, screenY + -28 + top);
                        }
                    }
                }
            } else {
                yOffset = 30;
                jvm::Ref<Player> player = jvm::jcast<Player>(entity);
                if ((player->skullHeadIcon != -1) || (player->prayerHeadIcon != -1)) {
                    setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
                    if (screenX > -1) {
                        if (player->skullHeadIcon != -1) {
                            Sprites::headiconPks[player->skullHeadIcon]->render(screenX + left - 12, top + -30 + screenY);
                            yOffset += 25;
                        }
                        if (player->prayerHeadIcon != -1) {
                            Sprites::headiconPrayers[player->prayerHeadIcon]->render(left + screenX - 12, top - (-screenY + yOffset));
                            yOffset += 25;
                        }
                    }
                }
                if (entityIndex >= 0) {
                    jvm::JArray<jvm::Ref<MapMarker> > playerHintMarkers = MiniMap::hintMapMarkers;
                    for (markerIndex = 0; markerIndex < playerHintMarkers.length(); markerIndex++) {
                        jvm::Ref<MapMarker> playerMarker = playerHintMarkers[markerIndex];
                        if (playerMarker != nullptr && playerMarker->type == 10 && PlayerList::ids[entityIndex] == playerMarker->actorTargetId) {
                            setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
                            if (screenX > -1) {
                                Sprites::headhints[playerMarker->arrowSpriteId]->render(left + screenX - 12, top + (screenY - yOffset));
                            }
                        }
                    }
                }
            }
            if (entity->chatMessage != nullptr && ((entityIndex >= PlayerList::size) || (Chat::publicFilter == 0) || (Chat::publicFilter == 3) || (Chat::publicFilter == 1 && FriendsList::contains((jvm::jcast<Player>(entity))->username)))) {
                setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight(), width >> 1);
                if (screenX > -1 && OverheadChat::size < OverheadChat::CAPACITY) {
                    OverheadChat::textHalfWidths[OverheadChat::size] = Fonts::b12Full->getStringWidth(entity->chatMessage) / 2;
                    OverheadChat::textHeights[OverheadChat::size] = Fonts::b12Full->lineHeight;
                    OverheadChat::screenX[OverheadChat::size] = screenX;
                    OverheadChat::screenY[OverheadChat::size] = screenY;
                    OverheadChat::colors[OverheadChat::size] = entity->chatColor;
                    OverheadChat::effects[OverheadChat::size] = entity->chatEffect;
                    OverheadChat::loops[OverheadChat::size] = entity->chatLoops;
                    OverheadChat::messages[OverheadChat::size] = entity->chatMessage;
                    OverheadChat::size++;
                }
            }
            if (entity->hitpointsBarVisibleUntil > client::loop) {
                jvm::Ref<Sprite> emptyBarSprite = Sprites::hitbars[0];
                jvm::Ref<Sprite> filledBarSprite = Sprites::hitbars[1];
                if (jvm::instanceOf<Npc>(entity)) {
                    jvm::Ref<Npc> npc = jvm::jcast<Npc>(entity);
                    jvm::JArray<jvm::Ref<Sprite> > customBarSprites = jvm::JArray<jvm::Ref<Sprite> >::fromObject(HitBarList::hitBars->get((int64_t)npc->type->hitBarId));
                    if (customBarSprites == nullptr) {
                        customBarSprites = SpriteLoader::loadAlphaSprites(npc->type->hitBarId, client::js5Archive8);
                        if (customBarSprites != nullptr) {
                            HitBarList::hitBars->put(customBarSprites.toObject(), (int64_t)npc->type->hitBarId);
                        }
                    }
                    if (customBarSprites != nullptr && customBarSprites.length() == 2) {
                        filledBarSprite = customBarSprites[1];
                        emptyBarSprite = customBarSprites[0];
                    }
                    jvm::Ref<NpcType> hitBarNpcType = npc->type;
                    if (hitBarNpcType->iconHeight == -1) {
                        baseHeight = entity->getModelHeight();
                    } else {
                        baseHeight = hitBarNpcType->iconHeight;
                    }
                } else {
                    baseHeight = entity->getModelHeight();
                }
                setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, emptyBarSprite->height + baseHeight + 10, width >> 1);
                if (screenX > -1) {
                    markerIndex = screenX + left - (emptyBarSprite->width >> 1);
                    posY = screenY + top - 3;
                    emptyBarSprite->render(markerIndex, posY);
                    fillWidth = emptyBarSprite->width * entity->hitpointsBar / 255;
                    spriteHeight = emptyBarSprite->height;
                    if (GlRenderer::enabled) {
                        GlRaster::setClipRegion(markerIndex, posY, markerIndex + fillWidth, posY + spriteHeight);
                    } else {
                        SoftwareRaster::shrinkClip(markerIndex, posY, markerIndex + fillWidth, spriteHeight + posY);
                    }
                    filledBarSprite->render(markerIndex, posY);
                    if (GlRenderer::enabled) {
                        GlRaster::setClip(left, top, width + left, top - -height);
                    } else {
                        SoftwareRaster::setClip(left, top, width + left, height + top);
                    }
                }
            }
            for (yOffset = 0; yOffset < 4; yOffset++) {
                if (entity->hitVisibleUntil[yOffset] > client::loop) {
                    if (jvm::instanceOf<Npc>(entity)) {
                        jvm::Ref<Npc> hitNpc = jvm::jcast<Npc>(entity);
                        jvm::Ref<NpcType> hitNpcType = hitNpc->type;
                        if (hitNpcType->iconHeight == -1) {
                            overheadHeight = entity->getModelHeight() / 2;
                        } else {
                            overheadHeight = hitNpcType->iconHeight / 2;
                        }
                    } else {
                        overheadHeight = entity->getModelHeight() / 2;
                    }
                    setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, overheadHeight, width >> 1);
                    if (screenX > -1) {
                        if (yOffset == 1) {
                            screenY -= 20;
                        }
                        if (yOffset == 2) {
                            screenY -= 10;
                            screenX -= 15;
                        }
                        if (yOffset == 3) {
                            screenY -= 10;
                            screenX += 15;
                        }
                        Sprites::hitmarks[entity->hitTypes[yOffset]]->render(left + screenX - 12, top + screenY - 12);
                        Fonts::p11Full->renderCenter(JagString::parseInt(entity->hitDamages[yOffset]), screenX + left - 1, screenY + 3 + top, 16777215, 0);
                    }
                }
            }
        }
    }
    for (entityIndex = 0; entityIndex < OverheadChat::size; entityIndex++) {
        yOffset = OverheadChat::screenY[entityIndex];
        int chatScreenX = OverheadChat::screenX[entityIndex];
        baseHeight = OverheadChat::textHeights[entityIndex];
        overheadHeight = OverheadChat::textHalfWidths[entityIndex];
        bool hasOverlap = true;
        while (hasOverlap) {
            hasOverlap = false;
            for (posY = 0; posY < entityIndex; posY++) {
                if (OverheadChat::screenY[posY] - OverheadChat::textHeights[posY] < yOffset + 2 && yOffset - baseHeight < OverheadChat::screenY[posY] - -2 && chatScreenX - overheadHeight < OverheadChat::screenX[posY] + OverheadChat::textHalfWidths[posY] && OverheadChat::screenX[posY] - OverheadChat::textHalfWidths[posY] < overheadHeight + chatScreenX && OverheadChat::screenY[posY] - OverheadChat::textHeights[posY] < yOffset) {
                    yOffset = OverheadChat::screenY[posY] - OverheadChat::textHeights[posY];
                    hasOverlap = true;
                }
            }
        }
        screenX = OverheadChat::screenX[entityIndex];
        screenY = OverheadChat::screenY[entityIndex] = yOffset;
        jvm::Ref<JagString> chatMessage = OverheadChat::messages[entityIndex];
        if (VarpDomain::chatEffectsDisabled == 0) {
            fillWidth = 16776960;
            if (OverheadChat::colors[entityIndex] < 6) {
                fillWidth = OverheadChat::COLORS[OverheadChat::colors[entityIndex]];
            }
            if (OverheadChat::colors[entityIndex] == 6) {
                fillWidth = renderCycle % 20 >= 10 ? 16776960 : 16711680;
            }
            if (OverheadChat::colors[entityIndex] == 7) {
                fillWidth = renderCycle % 20 < 10 ? 255 : 65535;
            }
            if (OverheadChat::colors[entityIndex] == 8) {
                fillWidth = renderCycle % 20 >= 10 ? 8454016 : 45056;
            }
            if (OverheadChat::colors[entityIndex] == 9) {
                spriteHeight = 150 - OverheadChat::loops[entityIndex];
                if (spriteHeight < 50) {
                    fillWidth = spriteHeight * 1280 + 16711680;
                } else if (spriteHeight < 100) {
                    fillWidth = 16776960 + 16384000 - spriteHeight * 327680;
                } else if (spriteHeight < 150) {
                    fillWidth = spriteHeight * 5 + 65280 - 500;
                }
            }
            if (OverheadChat::colors[entityIndex] == 10) {
                spriteHeight = 150 - OverheadChat::loops[entityIndex];
                if (spriteHeight < 50) {
                    fillWidth = spriteHeight * 5 + 16711680;
                } else if (spriteHeight < 100) {
                    fillWidth = 16711935 - (spriteHeight - 50) * 327680;
                } else if (spriteHeight < 150) {
                    fillWidth = spriteHeight * 327680 + 255 + 500 - spriteHeight * 5 - 32768000;
                }
            }
            if (OverheadChat::colors[entityIndex] == 11) {
                spriteHeight = 150 - OverheadChat::loops[entityIndex];
                if (spriteHeight < 50) {
                    fillWidth = 16777215 - spriteHeight * 327685;
                } else if (spriteHeight < 100) {
                    fillWidth = spriteHeight * 327685 + 65280 - 16384250;
                } else if (spriteHeight < 150) {
                    fillWidth = 16777215 + 32768000 - spriteHeight * 327680;
                }
            }
            if (OverheadChat::effects[entityIndex] == 0) {
                Fonts::b12Full->renderCenter(chatMessage, screenX + left, top + screenY, fillWidth, 0);
            }
            if (OverheadChat::effects[entityIndex] == 1) {
                Fonts::b12Full->renderWave(chatMessage, left + screenX, screenY + top, fillWidth, renderCycle);
            }
            if (OverheadChat::effects[entityIndex] == 2) {
                Fonts::b12Full->renderWave2(chatMessage, left + screenX, top - -screenY, fillWidth, renderCycle);
            }
            if (OverheadChat::effects[entityIndex] == 3) {
                Fonts::b12Full->renderShake(chatMessage, left + screenX, screenY + top, fillWidth, renderCycle, 150 - OverheadChat::loops[entityIndex]);
            }
            if (OverheadChat::effects[entityIndex] == 4) {
                spriteHeight = (150 - OverheadChat::loops[entityIndex]) * (Fonts::b12Full->getStringWidth(chatMessage) + 100) / 150;
                if (GlRenderer::enabled) {
                    GlRaster::setClipRegion(screenX + left - 50, top, screenX + left + 50, height + top);
                } else {
                    SoftwareRaster::shrinkClip(left + screenX - 50, top, screenX + left + 50, height + top);
                }
                Fonts::b12Full->renderLeft(chatMessage, left + screenX + 50 - spriteHeight, top + screenY, fillWidth, 0);
                if (GlRenderer::enabled) {
                    GlRaster::setClip(left, top, width + left, height + top);
                } else {
                    SoftwareRaster::setClip(left, top, left + width, top + height);
                }
            }
            if (OverheadChat::effects[entityIndex] == 5) {
                int slideOffset = 0;
                spriteHeight = 150 - OverheadChat::loops[entityIndex];
                if (GlRenderer::enabled) {
                    GlRaster::setClipRegion(left, screenY + top - Fonts::b12Full->lineHeight - 1, width + left, top + screenY + 5);
                } else {
                    SoftwareRaster::shrinkClip(left, screenY + top - Fonts::b12Full->lineHeight - 1, left + width, screenY + top + 5);
                }
                if (spriteHeight < 25) {
                    slideOffset = spriteHeight - 25;
                } else if (spriteHeight > 125) {
                    slideOffset = spriteHeight - 125;
                }
                Fonts::b12Full->renderCenter(chatMessage, screenX + left, slideOffset + top + screenY, fillWidth, 0);
                if (GlRenderer::enabled) {
                    GlRaster::setClip(left, top, left + width, top + height);
                } else {
                    SoftwareRaster::setClip(left, top, left + width, top + height);
                }
            }
        } else {
            Fonts::b12Full->renderCenter(chatMessage, left + screenX, top + screenY, 16776960, 0);
        }
    }
}

void ScriptRunner::clearTileEntityCounts() {
    for (int x = 0; x < 104; x++) {
        for (int y = 0; y < 104; y++) {
            tileEntityCounts[x][y] = 0;
        }
    }
}

void ScriptRunner::addPlayersToScene(bool selfOnly) {
    int count = PlayerList::size;
    if (LoginManager::mapFlagX == PlayerList::self->xFine >> 7 && PlayerList::self->yFine >> 7 == LoginManager::mapFlagY) {
        LoginManager::mapFlagX = 0;
    }
    if (selfOnly) {
        count = 1;
    }
    int i = 0;
    jvm::Ref<Player> player;
    int entitySize = 0;
    int maxTileX = 0;
    int maxTileY = 0;
    int endTileX = 0;
    int endTileY = 0;
    int prevCount = 0;
    for (i = 0; i < count; i++) {
        if (selfOnly) {
            player = PlayerList::self;
        } else {
            player = PlayerList::players[PlayerList::ids[i]];
        }
        if (player != nullptr && player->isVisible()) {
            int size = player->getSize();
            int tileX = 0;
            if (size == 1) {
                if ((player->xFine & 0x7F) == 64 && (player->yFine & 0x7F) == 64) {
                    tileX = player->xFine >> 7;
                    entitySize = player->yFine >> 7;
                    if (tileX >= 0 && tileX < 104 && entitySize >= 0 && entitySize < 104) {
                        prevCount = tileEntityCounts[tileX][entitySize]++;
                    }
                }
            } else if ((((size & 0x1) != 0) || ((player->xFine & 0x7F) == 0 && (player->yFine & 0x7F) == 0)) && (((size & 0x1) != 1) || ((player->xFine & 0x7F) == 64 && (player->yFine & 0x7F) == 64))) {
                tileX = (player->xFine - size * 64) >> 7;
                entitySize = (player->yFine - size * 64) >> 7;
                maxTileX = player->getSize() + tileX;
                if (maxTileX > 104) {
                    maxTileX = 104;
                }
                if (tileX < 0) {
                    tileX = 0;
                }
                maxTileY = entitySize + player->getSize();
                if (entitySize < 0) {
                    entitySize = 0;
                }
                if (maxTileY > 104) {
                    maxTileY = 104;
                }
                for (endTileX = tileX; endTileX < maxTileX; endTileX++) {
                    for (endTileY = entitySize; endTileY < maxTileY; endTileY++) {
                        prevCount = tileEntityCounts[endTileX][endTileY]++;
                    }
                }
            }
        }
    }
    for (i = 0; i < count; i++) {
        {
            int64_t sceneKey = 0;
            if (selfOnly) {
                player = PlayerList::self;
                sceneKey = INT64_C(8791798054912);
            } else {
                player = PlayerList::players[PlayerList::ids[i]];
                sceneKey = (int64_t)PlayerList::ids[i] << 32;
            }
            if (player != nullptr && player->isVisible()) {
                player->lowDetail = ((Preferences::manyIdleAnimations && PlayerList::size > 200) || (PlayerList::size > 50)) && !selfOnly && player->movementSeqId == player->getBasType()->idleAnimationId;
                entitySize = player->getSize();
                if (entitySize == 1) {
                    if ((player->xFine & 0x7F) == 64 && (player->yFine & 0x7F) == 64) {
                        maxTileX = player->xFine >> 7;
                        maxTileY = player->yFine >> 7;
                        if ((maxTileX < 0) || (maxTileX >= 104) || (maxTileY < 0) || (maxTileY >= 104)) {
                            continue;
                        }
                        if (tileEntityCounts[maxTileX][maxTileY] > 1) {
                            prevCount = tileEntityCounts[maxTileX][maxTileY]--;
                            continue;
                        }
                    }
                } else if (((entitySize & 0x1) == 0 && (player->xFine & 0x7F) == 0 && (player->yFine & 0x7F) == 0) || ((entitySize & 0x1) == 1 && (player->xFine & 0x7F) == 64 && (player->yFine & 0x7F) == 0)) {
                    maxTileX = (player->xFine - entitySize * 64) >> 7;
                    endTileX = entitySize + maxTileX;
                    maxTileY = (player->yFine - entitySize * 64) >> 7;
                    if (endTileX > 104) {
                        endTileX = 104;
                    }
                    if (maxTileX < 0) {
                        maxTileX = 0;
                    }
                    endTileY = entitySize + maxTileY;
                    if (maxTileY < 0) {
                        maxTileY = 0;
                    }
                    bool allCrowded = true;
                    if (endTileY > 104) {
                        endTileY = 104;
                    }
                    int tx = 0;
                    int ty = 0;
                    for (tx = maxTileX; tx < endTileX; tx++) {
                        for (ty = maxTileY; ty < endTileY; ty++) {
                            if (tileEntityCounts[tx][ty] <= 1) {
                                allCrowded = false;
                                break;
                            }
                        }
                    }
                    if (allCrowded) {
                        tx = maxTileX;
                        while (true) {
                            if (tx >= endTileX) {
                                goto nextPlayer_continue1;
                            }
                            for (ty = maxTileY; ty < endTileY; ty++) {
                                prevCount = tileEntityCounts[tx][ty]--;
                            }
                            tx++;
                        }
                    }
                }
                if ((player->attachment == nullptr) || (client::loop < player->attachmentSetAt) || (player->attachmentResetAt <= client::loop)) {
                    player->tileHeight = SceneGraph::getTileHeight(Player::plane, player->xFine, player->yFine);
                    SceneGraph::add(Player::plane, player->xFine, player->yFine, player->tileHeight, (entitySize - 1) * 64 + 60, player, player->currentAngle, sceneKey, player->seqStretches);
                } else {
                    player->lowDetail = false;
                    player->tileHeight = SceneGraph::getTileHeight(Player::plane, player->xFine, player->yFine);
                    addAttachedEntityToScene(Player::plane, player->xFine, player->yFine, player->tileHeight, player, player->currentAngle, sceneKey, player->atachmentX0, player->attachmentY0, player->attachmentX1, player->attachmentY1);
                }
            }
        }
        nextPlayer_continue1:;
    }
}

void ScriptRunner::addNpcsToScene(bool topRenderPriority) {
    int i = 0;
    jvm::Ref<Npc> npc;
    int entitySize = 0;
    int tileX = 0;
    int tileY = 0;
    int maxTileX = 0;
    int maxTileY = 0;
    int prevCount = 0;
    for (i = 0; i < NpcList::size; i++) {
        npc = NpcList::npcs[NpcList::ids[i]];
        if (npc != nullptr && npc->isVisible() && npc->type->toprenderpriority == topRenderPriority && npc->type->isMultiNpcValid()) {
            int size = npc->getSize();
            int minTileX = 0;
            if (size == 1) {
                if ((npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64) {
                    minTileX = npc->xFine >> 7;
                    entitySize = npc->yFine >> 7;
                    if (minTileX >= 0 && minTileX < 104 && entitySize >= 0 && entitySize < 104) {
                        prevCount = tileEntityCounts[minTileX][entitySize]++;
                    }
                }
            } else if ((((size & 0x1) != 0) || ((npc->xFine & 0x7F) == 0 && (npc->yFine & 0x7F) == 0)) && (((size & 0x1) != 1) || ((npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64))) {
                minTileX = (npc->xFine - size * 64) >> 7;
                entitySize = (npc->yFine - size * 64) >> 7;
                tileX = npc->getSize() + minTileX;
                if (minTileX < 0) {
                    minTileX = 0;
                }
                if (tileX > 104) {
                    tileX = 104;
                }
                tileY = entitySize + npc->getSize();
                if (entitySize < 0) {
                    entitySize = 0;
                }
                if (tileY > 104) {
                    tileY = 104;
                }
                for (maxTileX = minTileX; maxTileX < tileX; maxTileX++) {
                    for (maxTileY = entitySize; maxTileY < tileY; maxTileY++) {
                        prevCount = tileEntityCounts[maxTileX][maxTileY]++;
                    }
                }
            }
        }
    }
    for (i = 0; i < NpcList::size; i++) {
        {
            npc = NpcList::npcs[NpcList::ids[i]];
            int64_t sceneKey = ((int64_t)NpcList::ids[i] << 32) | INT64_C(536870912);
            if (npc != nullptr && npc->isVisible() && npc->type->toprenderpriority == topRenderPriority && npc->type->isMultiNpcValid()) {
                entitySize = npc->getSize();
                if (entitySize == 1) {
                    if ((npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64) {
                        tileX = npc->xFine >> 7;
                        tileY = npc->yFine >> 7;
                        if ((tileX < 0) || (tileX >= 104) || (tileY < 0) || (tileY >= 104)) {
                            continue;
                        }
                        if (tileEntityCounts[tileX][tileY] > 1) {
                            prevCount = tileEntityCounts[tileX][tileY]--;
                            continue;
                        }
                    }
                } else if (((entitySize & 0x1) == 0 && (npc->xFine & 0x7F) == 0 && (npc->yFine & 0x7F) == 0) || ((entitySize & 0x1) == 1 && (npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64)) {
                    tileX = (npc->xFine - entitySize * 64) >> 7;
                    tileY = (npc->yFine - entitySize * 64) >> 7;
                    maxTileY = tileY + entitySize;
                    if (tileY < 0) {
                        tileY = 0;
                    }
                    bool allCrowded = true;
                    maxTileX = tileX + entitySize;
                    if (maxTileY > 104) {
                        maxTileY = 104;
                    }
                    if (tileX < 0) {
                        tileX = 0;
                    }
                    if (maxTileX > 104) {
                        maxTileX = 104;
                    }
                    int tx = 0;
                    int ty = 0;
                    for (tx = tileX; tx < maxTileX; tx++) {
                        for (ty = tileY; ty < maxTileY; ty++) {
                            if (tileEntityCounts[tx][ty] <= 1) {
                                allCrowded = false;
                                break;
                            }
                        }
                    }
                    if (allCrowded) {
                        tx = tileX;
                        while (true) {
                            if (tx >= maxTileX) {
                                goto nextNpc_continue1;
                            }
                            for (ty = tileY; ty < maxTileY; ty++) {
                                prevCount = tileEntityCounts[tx][ty]--;
                            }
                            tx++;
                        }
                    }
                }
                if (!npc->type->interactive) {
                    sceneKey |= INT64_MIN;
                }
                npc->tileHeight = SceneGraph::getTileHeight(Player::plane, npc->xFine, npc->yFine);
                SceneGraph::add(Player::plane, npc->xFine, npc->yFine, npc->tileHeight, entitySize * 64 + 60 - 64, npc, npc->currentAngle, sceneKey, npc->seqStretches);
            }
        }
        nextNpc_continue1:;
    }
}

void ScriptRunner::updateSceneProjectiles() {
    for (jvm::Ref<ProjAnimNode> node = jvm::jcast<ProjAnimNode>(SceneGraph::projectiles->head()); node != nullptr; node = jvm::jcast<ProjAnimNode>(SceneGraph::projectiles->next())) {
        jvm::Ref<ProjAnim> projAnim = node->value;
        if ((Player::plane != projAnim->currentPlane) || (projAnim->lastCycle < client::loop)) {
            node->unlink();
        } else if (client::loop >= projAnim->firstCycle) {
            if (projAnim->targetIndex > 0) {
                jvm::Ref<Npc> targetNpc = NpcList::npcs[projAnim->targetIndex - 1];
                if (targetNpc != nullptr && targetNpc->xFine >= 0 && targetNpc->xFine < 13312 && targetNpc->yFine >= 0 && targetNpc->yFine < 13312) {
                    projAnim->setTarget(targetNpc->yFine, client::loop, SceneGraph::getTileHeight(projAnim->currentPlane, targetNpc->xFine, targetNpc->yFine) - projAnim->baseZ, targetNpc->xFine);
                }
            }
            if (projAnim->targetIndex < 0) {
                int targetIndex = -projAnim->targetIndex - 1;
                jvm::Ref<Player> targetPlayer;
                if (PlayerList::selfId == targetIndex) {
                    targetPlayer = PlayerList::self;
                } else {
                    targetPlayer = PlayerList::players[targetIndex];
                }
                if (targetPlayer != nullptr && targetPlayer->xFine >= 0 && targetPlayer->xFine < 13312 && targetPlayer->yFine >= 0 && targetPlayer->yFine < 13312) {
                    projAnim->setTarget(targetPlayer->yFine, client::loop, SceneGraph::getTileHeight(projAnim->currentPlane, targetPlayer->xFine, targetPlayer->yFine) - projAnim->baseZ, targetPlayer->xFine);
                }
            }
            projAnim->update(Protocol::sceneDelta);
            SceneGraph::add(Player::plane, jvm::d2i(projAnim->x), jvm::d2i(projAnim->y), jvm::d2i(projAnim->z), 60, projAnim, projAnim->yaw, INT64_C(-1), false);
        }
    }
}

void ScriptRunner::updateSceneSpotAnims() {
    for (jvm::Ref<SpotAnimNode> node = jvm::jcast<SpotAnimNode>(SceneGraph::spotanims->head()); node != nullptr; node = jvm::jcast<SpotAnimNode>(SceneGraph::spotanims->next())) {
        jvm::Ref<SpotAnim> spotAnim = node->spotAnim;
        if ((spotAnim->plane != Player::plane) || spotAnim->finished) {
            node->unlink();
        } else if (spotAnim->endLoop <= client::loop) {
            spotAnim->advanceAnimation(Protocol::sceneDelta);
            if (spotAnim->finished) {
                node->unlink();
            } else {
                SceneGraph::add(spotAnim->plane, spotAnim->posX, spotAnim->posY, spotAnim->z, 60, spotAnim, 0, INT64_C(-1), false);
            }
        }
    }
}

void ScriptRunner::updateRoofRemovalMode() {
    int mode = getRoofRemovalMode();
    if (mode == 0) {
        roofVisibility = nullptr;
        allocateRoofVisibilityGroupArrays(0);
    } else if (mode == 1) {
        fillRoofVisibility((int8_t)0);
        allocateRoofVisibilityGroupArrays(512);
        buildAllRoofVisibilityGroups();
    } else {
        fillRoofVisibility((int8_t)((renderCycle - 4) & 0xFF));
        allocateRoofVisibilityGroupArrays(2);
    }
}

int ScriptRunner::getRoofRemovalMode() {
    return getBaseRoofMode();
}

int ScriptRunner::getBaseRoofMode() {
    if (neverRemoveRoofs) {
        return 0;
    } else if (SceneGraph::allLevelsAreVisible()) {
        return Preferences::removeRoofsSelectively ? 2 : 1;
    } else {
        return 1;
    }
}

bool ScriptRunner::canUseSelectiveRoofHiding() {
    return getBaseRoofMode() == 2;
}

jvm::Ref<SecondaryLinkedList> ScriptRunner::findMapsAtCoordinate(int displayX, int displayY) {
    jvm::Ref<SecondaryLinkedList> result = jvm::jnew<SecondaryLinkedList>();
    for (jvm::Ref<Map> map = jvm::jcast<Map>(MapList::maps->head()); map != nullptr; map = jvm::jcast<Map>(MapList::maps->next())) {
        if (map->valid && map->containsDisplayCoordinate(displayY, displayX)) {
            result->addTail(map);
        }
    }
    return result;
}

void ScriptRunner::fillRoofVisibility(int8_t value) {
    if (roofVisibility == nullptr) {
        roofVisibility = jvm::newArray3D<int8_t>(4, 104, 104);
    }
    for (int plane = 0; plane < 4; plane++) {
        for (int x = 0; x < 104; x++) {
            for (int y = 0; y < 104; y++) {
                roofVisibility[plane][x][y] = value;
            }
        }
    }
}

void ScriptRunner::allocateRoofVisibilityGroupArrays(int size) {
    roofGroupMinX = jvm::JArray<int>(size);
    roofGroupMaxX = jvm::JArray<int>(size);
    roofGroupMinZ = jvm::JArray<int>(size);
    roofGroupMaxZ = jvm::JArray<int>(size);
    roofGroupMaxHeight = jvm::JArray<int>(size);
}

void ScriptRunner::buildAllRoofVisibilityGroups() {
    int groupId = 0;
    for (int x = 0; x < 104; x++) {
        for (int y = 0; y < 104; y++) {
            if (floodFillRoofVisibilityGroup(true, x, y, SceneGraph::tiles, groupId)) {
                groupId++;
            }
            if (groupId >= 512) {
                return;
            }
        }
    }
}

bool ScriptRunner::floodFillRoofVisibilityGroup(bool fillAll, int startX, int startY, jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, int groupId) {
    return floodFillRoofVisibilityGroup(fillAll, startX, startY, tiles, groupId, Player::plane);
}

bool ScriptRunner::hideRoofAt(int sceneX, int sceneY, int group, int plane) {
    return floodFillRoofVisibilityGroup(false, sceneX, sceneY, SceneGraph::tiles, group, plane);
}

bool ScriptRunner::floodFillRoofVisibilityGroup(bool fillAll, int startX, int startY, jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, int groupId, int plane) {
    if ((plane < 0) || (plane >= 3)) {
        return false;
    }
    int8_t fillValue = fillAll ? (int8_t)1 : (int8_t)(renderCycle & 0xFF);
    if (fillValue == roofVisibility[plane][startX][startY]) {
        return false;
    } else if ((SceneGraph::renderFlags[plane][startX][startY] & 4) == 0) {
        return false;
    } else {
        (void)0;
        int queueHead = 0;
        int8_t queueStart = (int8_t)0;
        PathFinder::queueX[0] = startX;
        int queueTail = queueStart + 1;
        PathFinder::queueY[0] = startY;
        roofVisibility[plane][startX][startY] = fillValue;
        while (queueHead != queueTail) {
            int wallFlag1 = (PathFinder::queueX[queueHead] >> 16) & 0xFF;
            int wallFlag2 = (PathFinder::queueX[queueHead] >> 24) & 0xFF;
            int tileX = PathFinder::queueX[queueHead] & 0xFFFF;
            int wallFlag3 = (PathFinder::queueY[queueHead] >> 16) & 0xFF;
            int tileY = PathFinder::queueY[queueHead] & 0xFFFF;
            queueHead = (queueHead + 1) & 0xFFF;
            bool isOutdoors = false;
            bool hasRoofAbove = false;
            if ((SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0) {
                isOutdoors = true;
            }
            int upperPlane = 0;
            int sceneryIndex = 0;
            for (upperPlane = plane + 1; upperPlane <= 3; upperPlane++) {
                {
                    if ((SceneGraph::renderFlags[upperPlane][tileX][tileY] & 0x8) == 0) {
                        int collisionMask = 0;
                        int locIdWithRotation = 0;
                        if (isOutdoors && tiles[upperPlane][tileX][tileY] != nullptr) {
                            if (tiles[upperPlane][tileX][tileY]->wall != nullptr) {
                                sceneryIndex = SceneGraph::getLocCollisionMask(wallFlag1);
                                if ((tiles[upperPlane][tileX][tileY]->wall->primaryFlags == sceneryIndex) || (tiles[upperPlane][tileX][tileY]->wall->secondaryFlags == sceneryIndex)) {
                                    continue;
                                }
                                if (wallFlag2 != 0) {
                                    collisionMask = SceneGraph::getLocCollisionMask(wallFlag2);
                                    if ((collisionMask == tiles[upperPlane][tileX][tileY]->wall->primaryFlags) || (tiles[upperPlane][tileX][tileY]->wall->secondaryFlags == collisionMask)) {
                                        continue;
                                    }
                                }
                                if (wallFlag3 != 0) {
                                    collisionMask = SceneGraph::getLocCollisionMask(wallFlag3);
                                    if ((collisionMask == tiles[upperPlane][tileX][tileY]->wall->primaryFlags) || (collisionMask == tiles[upperPlane][tileX][tileY]->wall->secondaryFlags)) {
                                        continue;
                                    }
                                }
                            }
                            if (tiles[upperPlane][tileX][tileY]->scenery != nullptr) {
                                for (sceneryIndex = 0; sceneryIndex < tiles[upperPlane][tileX][tileY]->sceneryLen; sceneryIndex++) {
                                    collisionMask = (int)((tiles[upperPlane][tileX][tileY]->scenery[sceneryIndex]->key >> 14) & INT64_C(63));
                                    if (collisionMask == 21) {
                                        collisionMask = 19;
                                    }
                                    int locRotation = (int)((tiles[upperPlane][tileX][tileY]->scenery[sceneryIndex]->key >> 20) & INT64_C(3));
                                    locIdWithRotation = collisionMask | (locRotation << 6);
                                    if ((locIdWithRotation == wallFlag1) || (wallFlag2 != 0 && locIdWithRotation == wallFlag2) || (wallFlag3 != 0 && wallFlag3 == locIdWithRotation)) {
                                        goto nextPlane_continue1;
                                    }
                                }
                            }
                        }
                        hasRoofAbove = true;
                        jvm::Ref<Tile> upperTile = tiles[upperPlane][tileX][tileY];
                        if (upperTile != nullptr && upperTile->sceneryLen > 0) {
                            for (collisionMask = 0; collisionMask < upperTile->sceneryLen; collisionMask++) {
                                jvm::Ref<Scenery> sceneryObj = upperTile->scenery[collisionMask];
                                if ((sceneryObj->xMax != sceneryObj->xMin) || (sceneryObj->yMax != sceneryObj->yMin)) {
                                    for (locIdWithRotation = sceneryObj->xMin; locIdWithRotation <= sceneryObj->xMax; locIdWithRotation++) {
                                        for (int markY = sceneryObj->yMin; markY <= sceneryObj->yMax; markY++) {
                                            roofVisibility[upperPlane][locIdWithRotation][markY] = fillValue;
                                        }
                                    }
                                }
                            }
                        }
                        roofVisibility[upperPlane][tileX][tileY] = fillValue;
                    }
                }
                nextPlane_continue1:;
            }
            if (hasRoofAbove) {
                if (SceneGraph::tileHeights[plane + 1][tileX][tileY] > roofGroupMaxHeight[groupId]) {
                    roofGroupMaxHeight[groupId] = SceneGraph::tileHeights[plane + 1][tileX][tileY];
                }
                upperPlane = tileX << 7;
                if (upperPlane < roofGroupMinX[groupId]) {
                    roofGroupMinX[groupId] = upperPlane;
                } else if (roofGroupMaxX[groupId] < upperPlane) {
                    roofGroupMaxX[groupId] = upperPlane;
                }
                sceneryIndex = tileY << 7;
                if (roofGroupMinZ[groupId] > sceneryIndex) {
                    roofGroupMinZ[groupId] = sceneryIndex;
                } else if (roofGroupMaxZ[groupId] < sceneryIndex) {
                    roofGroupMaxZ[groupId] = sceneryIndex;
                }
                (void)0;
            }
            if (!isOutdoors) {
                if (tileX >= 1 && ScriptRunner::roofVisibility[plane][tileX - 1][tileY] != fillValue) {
                    PathFinder::queueX[queueTail] = (tileX - 1) | 0x120000 | -754974720;
                    PathFinder::queueY[queueTail] = tileY | 0x130000;
                    queueTail = (queueTail + 1) & 0xFFF;
                    roofVisibility[plane][tileX - 1][tileY] = fillValue;
                }
                tileY++;
                if (tileY < 104) {
                    if (tileX - 1 >= 0 && fillValue != roofVisibility[plane][tileX - 1][tileY] && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX - 1][tileY - 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = 0x52000000 | 0x120000 | (tileX - 1);
                        PathFinder::queueY[queueTail] = tileY | 0x130000;
                        roofVisibility[plane][tileX - 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                    if (fillValue != roofVisibility[plane][tileX][tileY]) {
                        PathFinder::queueX[queueTail] = tileX | 0x13000000 | 0x520000;
                        PathFinder::queueY[queueTail] = tileY | 0x530000;
                        queueTail = (queueTail + 1) & 0xFFF;
                        roofVisibility[plane][tileX][tileY] = fillValue;
                    }
                    if (tileX + 1 < 104 && ScriptRunner::roofVisibility[plane][tileX + 1][tileY] != fillValue && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX + 1][tileY - 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = -1845493760 | 0x520000 | (tileX + 1);
                        PathFinder::queueY[queueTail] = tileY | 0x530000;
                        roofVisibility[plane][tileX + 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                }
                tileY--;
                if (tileX + 1 < 104 && fillValue != roofVisibility[plane][tileX + 1][tileY]) {
                    PathFinder::queueX[queueTail] = (tileX + 1) | 0x920000 | 0x53000000;
                    PathFinder::queueY[queueTail] = tileY | 0x930000;
                    roofVisibility[plane][tileX + 1][tileY] = fillValue;
                    queueTail = (queueTail + 1) & 0xFFF;
                }
                tileY--;
                if (tileY >= 0) {
                    if (tileX - 1 >= 0 && ScriptRunner::roofVisibility[plane][tileX - 1][tileY] != fillValue && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX - 1][tileY + 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = (tileX - 1) | 0xD20000 | 0x12000000;
                        PathFinder::queueY[queueTail] = tileY | 0xD30000;
                        roofVisibility[plane][tileX - 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                    if (fillValue != roofVisibility[plane][tileX][tileY]) {
                        PathFinder::queueX[queueTail] = tileX | 0xD20000 | -1828716544;
                        PathFinder::queueY[queueTail] = tileY | 0xD30000;
                        queueTail = (queueTail + 1) & 0xFFF;
                        roofVisibility[plane][tileX][tileY] = fillValue;
                    }
                    if (tileX + 1 < 104 && ScriptRunner::roofVisibility[plane][tileX + 1][tileY] != fillValue && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX + 1][tileY + 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = (tileX + 1) | -771751936 | 0x920000;
                        PathFinder::queueY[queueTail] = tileY | 0x930000;
                        roofVisibility[plane][tileX + 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                }
            }
        }
        if (roofGroupMaxHeight[groupId] != -1000000) {
            roofGroupMaxHeight[groupId] += 10;
            roofGroupMinX[groupId] -= 50;
            roofGroupMaxX[groupId] += 50;
            roofGroupMaxZ[groupId] += 50;
            roofGroupMinZ[groupId] -= 50;
        }
        return true;
    }
}

void ScriptRunner::openUrl(jvm::Ref<JagString> targetUrl, bool newWindow) {
    // Java hands the URL to the page hosting the applet: AppletContext.showDocument (target "_top",
    // or "_blank" for a new window), or with GL and openWindowJavaScript first the page's "openjs"
    // function through BrowserControl. Every attempt catches its exceptions, and the application
    // has neither: GameShell.getAppletContext is null when the client has its own frame, and
    // BrowserControl has no page to call. Nothing happens, as in the Java application; there the
    // URL is opened by the SignLink's openUrl request (Protocol's URL_OPEN, script op 5421).
}

void ScriptRunner::setOverheadScreenCoordinateOffsets(int halfHeight, int zoomH, jvm::Ref<PathingEntity> entity, int zoomV, int overheadHeight, int halfWidth) {
    projectToScreen(halfWidth, zoomH, entity->yFine, overheadHeight, halfHeight, entity->xFine, zoomV);
}

void ScriptRunner::projectToScreen(int halfWidth, int zoomH, int yFine, int projHeight, int halfHeight, int xFine, int zoomV) {
    if ((xFine < 128) || (yFine < 128) || (xFine > 13056) || (yFine > 13056)) {
        screenY = -1;
        screenX = -1;
        return;
    }
    int heightAboveTile = SceneGraph::getTileHeight(Player::plane, xFine, yFine) - projHeight;
    int dy = yFine - Camera::renderY;
    int dz = heightAboveTile - Camera::renderZ;
    int dx = xFine - Camera::renderX;
    int sinPitch = MathUtils::sin[Camera::cameraPitch];
    int cosPitch = MathUtils::cos[Camera::cameraPitch];
    int sinYaw = MathUtils::sin[Camera::cameraYaw];
    int cosYaw = MathUtils::cos[Camera::cameraYaw];
    int rotatedX = (dx * cosYaw + sinYaw * dy) >> 16;
    int rotatedZ = (dy * cosYaw - sinYaw * dx) >> 16;
    int screenDx = rotatedX;
    int screenDy = (cosPitch * dz - rotatedZ * sinPitch) >> 16;
    int depth = (rotatedZ * cosPitch + dz * sinPitch) >> 16;
    if (depth < 50) {
        screenY = -1;
        screenX = -1;
    } else if (GlRenderer::enabled) {
        int scaledHalfWidth = (zoomH * 512) >> 8;
        screenX = jvm::idiv(scaledHalfWidth * screenDx, depth) + halfWidth;
        int scaledHalfHeight = (zoomV * 512) >> 8;
        screenY = jvm::idiv(scaledHalfHeight * screenDy, depth) + halfHeight;
    } else {
        screenX = jvm::idiv((screenDx << 9), depth) + halfWidth;
        screenY = jvm::idiv((screenDy << 9), depth) + halfHeight;
    }
}

jvm::Ref<World> ScriptRunner::getWorld(int worldId) {
    return WorldList::loaded && worldId >= WorldList::minId && worldId <= WorldList::maxId ? WorldList::worlds[worldId - WorldList::minId] : jvm::Ref<World>();
}

void ScriptRunner::clearSceneScenery() {
    for (int i = 0; i < SceneGraph::sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = SceneGraph::scenery[i];
        SceneGraph::removeScenery(scenery);
        SceneGraph::scenery[i] = nullptr;
    }
    SceneGraph::sceneryLen = 0;
}

jvm::Ref<JagString> ScriptRunner::buildSettingsUrl() {
    jvm::Ref<JagString> domain = WWW;
    jvm::Ref<JagString> settingsParam = JagString::EMPTY;
    if (client::modeWhere != 0) {
        domain = WWW_QA;
    }
    if (client::settings != nullptr) {
        settingsParam = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{PARAM_SETTINGS, client::settings});
    }
    return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{HTTP_PREFIX, domain, DOMAIN_LANG, JagString::parseInt(client::language), PARAM_AFFILIATE, JagString::parseInt(client::affiliate), settingsParam, SLASH});
}

bool ScriptRunner::addAttachedEntityToScene(int plane, int xFine, int yFine, int tileHeight, jvm::Ref<Entity> entity, int angle, int64_t key, int x0, int y0, int x1, int y1) {
    return (entity == nullptr) || SceneGraph::addSceneryEntity(plane, x0, y0, x1 + 1 - x0, y1 - y0 + 1, xFine, yFine, tileHeight, entity, angle, true, key);
}

bool ScriptRunner::isShowingVideoAd() {
    // Java: with client.objectTag, !(Boolean) SHOWING_VIDEO_AD.browserControlCall(applet). This
    // fork's BrowserControl.call returns null (it has no page to call), so unboxing it throws a
    // NullPointerException, which is caught: the answer is always true.
    return true;
}

void ScriptRunner::updateRoofVisibilityGroups() {
    (void)0;
    if (getRoofRemovalMode() != 2) {
        return;
    }
    (void)0;
    bool roofVisibilityActive = false;
    int8_t staleValue = (int8_t)((renderCycle - 4) & 0xFF);
    int column = renderCycle % 104;
    int i = 0;
    int cameraTileY = 0;
    for (i = 0; i < 4; i++) {
        for (cameraTileY = 0; cameraTileY < 104; cameraTileY++) {
            roofVisibility[i][column][cameraTileY] = staleValue;
        }
    }
    if (Player::plane == 3) {
        return;
    }
    for (i = 0; i < roofGroupMaxHeight.length(); i++) {
        roofGroupMaxHeight[i] = -1000000;
        roofGroupMinX[i] = 1000000;
        roofGroupMaxX[i] = 0;
        roofGroupMinZ[i] = 1000000;
        roofGroupMaxZ[i] = 0;
    }
    if (Camera::cameraType != 1) {
        i = SceneGraph::getTileHeight(Player::plane, Camera::renderX, Camera::renderY);
        if (i - Camera::renderZ < 800 && (SceneGraph::renderFlags[Player::plane][Camera::renderX >> 7][Camera::renderY >> 7] & 4) != 0) {
            floodFillRoofVisibilityGroup(false, Camera::renderX >> 7, Camera::renderY >> 7, SceneGraph::tiles, 1);
        }
        return;
    }
    if ((SceneGraph::renderFlags[Player::plane][PadSky::x() >> 7][PadSky::y() >> 7] & 4) != 0) {
        floodFillRoofVisibilityGroup(false, PadSky::x() >> 7, PadSky::y() >> 7, SceneGraph::tiles, 0);
    }
    if (roofVisibilityActive) {
        (void)0;
    }
    if (Camera::cameraPitch >= 310) {
        return;
    }
    int playerTileY = PadSky::y() >> 7;
    cameraTileY = Camera::renderY >> 7;
    int deltaY = 0;
    if (cameraTileY < playerTileY) {
        deltaY = playerTileY - cameraTileY;
    } else {
        deltaY = cameraTileY - playerTileY;
    }
    i = Camera::renderX >> 7;
    int playerTileX = PadSky::x() >> 7;
    int deltaX = 0;
    if (playerTileX > i) {
        deltaX = playerTileX - i;
    } else {
        deltaX = i - playerTileX;
    }
    int stepFraction = 0;
    int accumulator = 0;
    if (deltaX <= deltaY) {
        accumulator = 32768;
        stepFraction = jvm::idiv(deltaX * 65536, deltaY);
        while (cameraTileY != playerTileY) {
            if (cameraTileY < playerTileY) {
                cameraTileY++;
            } else if (cameraTileY > playerTileY) {
                cameraTileY--;
            }
            if ((SceneGraph::renderFlags[Player::plane][i][cameraTileY] & 4) != 0) {
                floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
                break;
            }
            accumulator += stepFraction;
            if (accumulator >= 65536) {
                if (playerTileX > i) {
                    i++;
                } else if (playerTileX < i) {
                    i--;
                }
                accumulator -= 65536;
                if ((SceneGraph::renderFlags[Player::plane][i][cameraTileY] & 4) != 0) {
                    floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
                    break;
                }
            }
        }
        return;
    }
    accumulator = 32768;
    stepFraction = jvm::idiv(deltaY * 65536, deltaX);
    while (playerTileX != i) {
        if (playerTileX > i) {
            i++;
        } else if (i > playerTileX) {
            i--;
        }
        if ((SceneGraph::renderFlags[Player::plane][i][cameraTileY] & 4) != 0) {
            floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
            break;
        }
        accumulator += stepFraction;
        if (accumulator >= 65536) {
            if (cameraTileY < playerTileY) {
                cameraTileY++;
            } else if (playerTileY < cameraTileY) {
                cameraTileY--;
            }
            accumulator -= 65536;
            if ((SceneGraph::renderFlags[Player::plane][i][cameraTileY] & 4) != 0) {
                floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
                break;
            }
        }
    }
}

void ScriptRunner::refreshGameStateAfterSettingsChange() {
    if (client::gameState == 10 && GlRenderer::enabled) {
        client::setGameState(28);
    }
    if (client::gameState == 30) {
        client::setGameState(25);
    }
}

void ScriptRunner::layoutMiniMenu() {
    int menuWidth = Fonts::b12Full->getStringWidth(LocalizedText::CHOOSE_OPTION);
    int menuHeight = 0;
    int menuX = 0;
    for (menuHeight = 0; menuHeight < MiniMenu::size; menuHeight++) {
        menuX = Fonts::b12Full->getStringWidth(MiniMenu::getOp(menuHeight));
        if (menuX > menuWidth) {
            menuWidth = menuX;
        }
    }
    menuHeight = MiniMenu::size * 15 + 21;
    int menuY = interfaceMouseY;
    menuWidth += 8;
    menuX = interfaceMouseX - menuWidth / 2;
    if (menuY + menuHeight > GameShell::canvasHeight) {
        menuY = GameShell::canvasHeight - menuHeight;
    }
    if (GameShell::canvasWidth < menuX + menuWidth) {
        menuX = GameShell::canvasWidth - menuWidth;
    }
    if (menuX < 0) {
        menuX = 0;
    }
    if (menuY < 0) {
        menuY = 0;
    }
    if (MiniMenu::clickProcessingState == 1) {
        if (interfaceMouseX == Mouse::lastHandledClickX && Mouse::lastHandledClickY == interfaceMouseY) {
            InterfaceList::menuHeight = MiniMenu::size * 15 + (InterfaceList::useStyledMenu ? 26 : 22);
            MiniMenu::clickProcessingState = 0;
            InterfaceList::menuY = menuY;
            InterfaceList::menuX = menuX;
            Cs1ScriptRunner::isMenuOpen = true;
            InterfaceList::menuWidth = menuWidth;
        }
    } else if (interfaceMouseX == Mouse::clickX && ScriptRunner::interfaceMouseY == Mouse::clickY) {
        InterfaceList::menuX = menuX;
        MiniMenu::clickProcessingState = 0;
        InterfaceList::menuWidth = menuWidth;
        InterfaceList::menuY = menuY;
        InterfaceList::menuHeight = (InterfaceList::useStyledMenu ? 26 : 22) + MiniMenu::size * 15;
        Cs1ScriptRunner::isMenuOpen = true;
    } else {
        Mouse::lastHandledClickY = Mouse::clickY;
        Mouse::lastHandledClickX = Mouse::clickX;
        MiniMenu::clickProcessingState = 1;
    }
}

void ScriptRunner::forceRedrawAllRectangles() {
    for (int i = 0; i < 100; i++) {
        InterfaceList::rectangleDirty[i] = true;
    }
}

void ScriptRunner::run(int maxCycles, jvm::Ref<HookRequest> request) {
    jvm::JArray<jvm::Ref<jvm::JObject> > arguments = request->arguments;
    int sid = jvm::jcast<jvm::JInteger>(arguments[0])->value;
    jvm::Ref<ClientScript> script = ClientScriptList::get(sid);
    if (script == nullptr) {
        return;
    }
    fp = 0;
    int ssp = 0;
    int isp = 0;
    int pc = -1;
    jvm::JArray<int> intOperands = script->intOperands;
    jvm::JArray<int> opcodes = script->opcodes;
    int8_t op = (int8_t)-1;
    int cycles = 0;
    try {
        intLocals = jvm::JArray<int>(script->intLocals);
        int intLocalIndex = 0;
        stringLocals = jvm::JArray<jvm::Ref<JagString> >(script->stringLocals);
        int stringLocalIndex = 0;
        int id = 0;
        jvm::Ref<JagString> value;
        for (cycles = 1; cycles < arguments.length(); cycles++) {
            if (jvm::instanceOf<jvm::JInteger>(arguments[cycles])) {
                id = jvm::jcast<jvm::JInteger>(arguments[cycles])->value;
                if (id == -2147483647) {
                    id = request->mouseX;
                }
                if (id == -2147483646) {
                    id = request->mouseY;
                }
                if (id == -2147483645) {
                    id = request->source == nullptr ? -1 : request->source->id;
                }
                if (id == -2147483644) {
                    id = request->op;
                }
                if (id == -2147483643) {
                    id = request->source == nullptr ? -1 : request->source->createdComponentId;
                }
                if (id == -2147483642) {
                    id = request->target == nullptr ? -1 : request->target->id;
                }
                if (id == -2147483641) {
                    id = request->target == nullptr ? -1 : request->target->createdComponentId;
                }
                if (id == -2147483640) {
                    id = request->keyCode;
                }
                if (id == -2147483639) {
                    id = request->keyChar;
                }
                intLocals[intLocalIndex++] = id;
            } else if (jvm::instanceOf<JagString>(arguments[cycles])) {
                value = jvm::jcast<JagString>(arguments[cycles]);
                if (value->strEquals(EVENT_OPBASE)) {
                    value = request->opBase;
                }
                stringLocals[stringLocalIndex++] = value;
            }
        }
        cycles = 0;
        while (true) {
            {
                cycles++;
                if (maxCycles < cycles) {
                    throw jvm::RuntimeException(jvm::String("slow"));
                }
                pc++;
                int opcode = opcodes[pc];
                int int3 = 0;
                int argIndex = 0;
                int int1 = 0;
                jvm::Ref<JagString> string;
                if (opcode < 100) {
                    if (opcode == 0) {
                        intStack[isp++] = intOperands[pc];
                        continue;
                    }
                    if (opcode == 1) {
                        id = intOperands[pc];
                        intStack[isp++] = VarpDomain::activeVarps[id];
                        continue;
                    }
                    if (opcode == 2) {
                        id = intOperands[pc];
                        isp--;
                        VarpDomain::setVarp(id, intStack[isp]);
                        continue;
                    }
                    if (opcode == 3) {
                        stringStack[ssp++] = script->stringOperands[pc];
                        continue;
                    }
                    if (opcode == 6) {
                        pc += intOperands[pc];
                        continue;
                    }
                    if (opcode == 7) {
                        isp -= 2;
                        if (intStack[isp] != intStack[isp + 1]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 8) {
                        isp -= 2;
                        if (intStack[isp + 1] == intStack[isp]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 9) {
                        isp -= 2;
                        if (intStack[isp] < intStack[isp + 1]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 10) {
                        isp -= 2;
                        if (intStack[isp + 1] < intStack[isp]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 21) {
                        if (fp == 0) {
                            return;
                        }
                        jvm::Ref<GoSubFrame> frame = callStack[--fp];
                        script = frame->script;
                        intLocals = frame->intLocals;
                        opcodes = script->opcodes;
                        pc = frame->pc;
                        stringLocals = frame->stringLocals;
                        intOperands = script->intOperands;
                        continue;
                    }
                    if (opcode == 25) {
                        id = intOperands[pc];
                        [&]() -> int { jvm::JArray<int> seq1 = intStack; int seq2 = isp++; return seq1[seq2] = VarpDomain::getVarbit(id); }();
                        continue;
                    }
                    if (opcode == 27) {
                        id = intOperands[pc];
                        isp--;
                        VarpDomain::setVarbitClient(id, intStack[isp]);
                        continue;
                    }
                    if (opcode == 31) {
                        isp -= 2;
                        if (intStack[isp + 1] >= intStack[isp]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 32) {
                        isp -= 2;
                        if (intStack[isp] >= intStack[isp + 1]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 33) {
                        intStack[isp++] = intLocals[intOperands[pc]];
                        continue;
                    }
                    int local = 0;
                    if (opcode == 34) {
                        local = intOperands[pc];
                        isp--;
                        intLocals[local] = intStack[isp];
                        continue;
                    }
                    if (opcode == 35) {
                        stringStack[ssp++] = stringLocals[intOperands[pc]];
                        continue;
                    }
                    if (opcode == 36) {
                        local = intOperands[pc];
                        ssp--;
                        stringLocals[local] = stringStack[ssp];
                        continue;
                    }
                    if (opcode == 37) {
                        id = intOperands[pc];
                        ssp -= id;
                        string = JagString::concatenateRange(ssp, id, stringStack);
                        stringStack[ssp++] = string;
                        continue;
                    }
                    if (opcode == 38) {
                        isp--;
                        continue;
                    }
                    if (opcode == 39) {
                        ssp--;
                        continue;
                    }
                    if (opcode == 40) {
                        id = intOperands[pc];
                        jvm::Ref<ClientScript> gosubScript = ClientScriptList::get(id);
                        jvm::JArray<int> gosubIntLocals = jvm::JArray<int>(gosubScript->intLocals);
                        jvm::JArray<jvm::Ref<JagString> > gosubStringLocals = jvm::JArray<jvm::Ref<JagString> >(gosubScript->stringLocals);
                        for (argIndex = 0; argIndex < gosubScript->intArgs; argIndex++) {
                            gosubIntLocals[argIndex] = intStack[argIndex + isp - gosubScript->intArgs];
                        }
                        for (argIndex = 0; argIndex < gosubScript->stringArgs; argIndex++) {
                            gosubStringLocals[argIndex] = stringStack[argIndex + ssp - gosubScript->stringArgs];
                        }
                        isp -= gosubScript->intArgs;
                        ssp -= gosubScript->stringArgs;
                        jvm::Ref<GoSubFrame> gosubFrame = jvm::jnew<GoSubFrame>();
                        gosubFrame->stringLocals = stringLocals;
                        gosubFrame->intLocals = intLocals;
                        gosubFrame->pc = pc;
                        gosubFrame->script = script;
                        if (fp >= callStack.length()) {
                            throw jvm::RuntimeException();
                        }
                        script = gosubScript;
                        pc = -1;
                        callStack[fp++] = gosubFrame;
                        intLocals = gosubIntLocals;
                        intOperands = gosubScript->intOperands;
                        opcodes = gosubScript->opcodes;
                        stringLocals = gosubStringLocals;
                        continue;
                    }
                    if (opcode == 42) {
                        intStack[isp++] = VarcDomain::varcs[intOperands[pc]];
                        continue;
                    }
                    if (opcode == 43) {
                        id = intOperands[pc];
                        isp--;
                        VarcDomain::varcs[id] = intStack[isp];
                        DelayedStateChange::setVarpClient(id);
                        continue;
                    }
                    if (opcode == 44) {
                        id = intOperands[pc] >> 16;
                        isp--;
                        int3 = intStack[isp];
                        int1 = intOperands[pc] & 0xFFFF;
                        if (int3 >= 0 && int3 <= 5000) {
                            globalArrayLengths[id] = int3;
                            int8_t defaultValue = (int8_t)-1;
                            if (int1 == 105) {
                                defaultValue = (int8_t)0;
                            }
                            argIndex = 0;
                            while (true) {
                                if (int3 <= argIndex) {
                                    goto nextOp_continue1;
                                }
                                globalArrays[id][argIndex] = (int)defaultValue;
                                argIndex++;
                            }
                        }
                        throw jvm::RuntimeException();
                    }
                    if (opcode == 45) {
                        id = intOperands[pc];
                        isp--;
                        int1 = intStack[isp];
                        if (int1 >= 0 && int1 < globalArrayLengths[id]) {
                            intStack[isp++] = globalArrays[id][int1];
                            continue;
                        }
                        throw jvm::RuntimeException();
                    }
                    if (opcode == 46) {
                        id = intOperands[pc];
                        isp -= 2;
                        int1 = intStack[isp];
                        if (int1 >= 0 && int1 < globalArrayLengths[id]) {
                            globalArrays[id][int1] = intStack[isp + 1];
                            continue;
                        }
                        throw jvm::RuntimeException();
                    }
                    if (opcode == 47) {
                        value = VarcDomain::varcstrs[intOperands[pc]];
                        if (value == nullptr) {
                            value = VarpDomain::NULL_STRING;
                        }
                        stringStack[ssp++] = value;
                        continue;
                    }
                    if (opcode == 48) {
                        id = intOperands[pc];
                        ssp--;
                        VarcDomain::varcstrs[id] = stringStack[ssp];
                        DelayedStateChange::setVarcStrClient(id);
                        continue;
                    }
                    if (opcode == 51) {
                        jvm::Ref<HashTable> switchTable = script->switchTables[intOperands[pc]];
                        isp--;
                        jvm::Ref<IntNode> switchEntry = jvm::jcast<IntNode>(switchTable->get((int64_t)intStack[isp]));
                        if (switchEntry != nullptr) {
                            pc += switchEntry->value;
                        }
                        continue;
                    }
                }
                bool useActiveComponent1 = false;
                useActiveComponent1 = intOperands[pc] == 1;
                jvm::Ref<Component> component;
                int int2 = 0;
                jvm::Ref<Component> parentComponent;
                int j = 0;
                jvm::Ref<Component> targetComponent;
                if (opcode < 300) {
                    if (opcode == 100) {
                        isp -= 3;
                        int1 = intStack[isp];
                        int3 = intStack[isp + 1];
                        int2 = intStack[isp + 2];
                        if (int3 != 0) {
                            parentComponent = InterfaceList::getComponent(int1);
                            if (parentComponent->createdComponents == nullptr) {
                                parentComponent->createdComponents = jvm::JArray<jvm::Ref<Component> >(int2 + 1);
                            }
                            if (int2 >= parentComponent->createdComponents.length()) {
                                jvm::JArray<jvm::Ref<Component> > expandedArray = jvm::JArray<jvm::Ref<Component> >(int2 + 1);
                                for (j = 0; j < parentComponent->createdComponents.length(); j++) {
                                    expandedArray[j] = parentComponent->createdComponents[j];
                                }
                                parentComponent->createdComponents = expandedArray;
                            }
                            if (int2 > 0 && parentComponent->createdComponents[int2 - 1] == nullptr) {
                                throw jvm::RuntimeException(jvm::String("Gap at:") + jvm::str((int2 - 1)));
                            }
                            jvm::Ref<Component> createdComponent = jvm::jnew<Component>();
                            createdComponent->if3 = true;
                            createdComponent->createdComponentId = int2;
                            createdComponent->overlayer = createdComponent->id = parentComponent->id;
                            createdComponent->type = int3;
                            parentComponent->createdComponents[int2] = createdComponent;
                            if (useActiveComponent1) {
                                staticActiveComponent1 = createdComponent;
                            } else {
                                staticActiveComponent2 = createdComponent;
                            }
                            InterfaceList::redraw(parentComponent);
                            continue;
                        }
                        throw jvm::RuntimeException();
                    }
                    jvm::Ref<Component> ownerComponent;
                    if (opcode == 101) {
                        component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                        if (component->createdComponentId == -1) {
                            if (!useActiveComponent1) {
                                throw jvm::RuntimeException(jvm::String("Tried to cc_delete static active-component!"));
                            }
                            throw jvm::RuntimeException(jvm::String("Tried to .cc_delete static .active-component!"));
                        }
                        ownerComponent = InterfaceList::getComponent(component->id);
                        ownerComponent->createdComponents[component->createdComponentId] = nullptr;
                        InterfaceList::redraw(ownerComponent);
                        continue;
                    }
                    if (opcode == 102) {
                        isp--;
                        component = InterfaceList::getComponent(intStack[isp]);
                        component->createdComponents = nullptr;
                        InterfaceList::redraw(component);
                        continue;
                    }
                    if (opcode == ScriptRunner::Cs2Opcodes::setChild) {
                        isp -= 2;
                        int1 = intStack[isp];
                        int3 = intStack[isp + 1];
                        targetComponent = InterfaceList::getComponent(int1, int3);
                        if (targetComponent != nullptr && int3 != -1) {
                            intStack[isp++] = 1;
                            if (useActiveComponent1) {
                                staticActiveComponent1 = targetComponent;
                            } else {
                                staticActiveComponent2 = targetComponent;
                            }
                            continue;
                        }
                        intStack[isp++] = 0;
                        continue;
                    }
                    if (opcode == ScriptRunner::Cs2Opcodes::setChild2) {
                        isp--;
                        int1 = intStack[isp];
                        ownerComponent = InterfaceList::getComponent(int1);
                        if (ownerComponent == nullptr) {
                            intStack[isp++] = 0;
                        } else {
                            intStack[isp++] = 1;
                            if (useActiveComponent1) {
                                staticActiveComponent1 = ownerComponent;
                            } else {
                                staticActiveComponent2 = ownerComponent;
                            }
                        }
                        continue;
                    }
                } else {
                    bool boolResult = false;
                    if (opcode < 500) {
                        if (opcode == ScriptRunner::Cs2Opcodes::setBaseIdkit) {
                            isp -= 2;
                            int3 = intStack[isp + 1];
                            int1 = intStack[isp];
                            for (int2 = 0; int2 < PlayerAppearance::MALE_FEATURES.length(); int2++) {
                                if (int1 == PlayerAppearance::MALE_FEATURES[int2]) {
                                    PlayerList::self->appearance->setIdentikit(int2, int3);
                                    goto nextOp_continue1;
                                }
                            }
                            int2 = 0;
                            while (true) {
                                if (int2 >= PlayerAppearance::FEMALE_FEATURES.length()) {
                                    goto nextOp_continue1;
                                }
                                if (int1 == PlayerAppearance::FEMALE_FEATURES[int2]) {
                                    PlayerList::self->appearance->setIdentikit(int2, int3);
                                    goto nextOp_continue1;
                                }
                                int2++;
                            }
                        }
                        if (opcode == ScriptRunner::Cs2Opcodes::setBaseColor) {
                            isp -= 2;
                            int1 = intStack[isp];
                            int3 = intStack[isp + 1];
                            PlayerList::self->appearance->setColor(int1, int3);
                            continue;
                        }
                        if (opcode == ScriptRunner::Cs2Opcodes::setFemale) {
                            isp--;
                            boolResult = intStack[isp] != 0;
                            PlayerList::self->appearance->setGender(boolResult);
                            continue;
                        }
                    } else {
                        bool boolValue = false;
                        if (((opcode < 1000) || (opcode >= 1100)) && ((opcode < 2000) || (opcode >= 2100))) {
                            jvm::Ref<JagString> str1;
                            if ((opcode >= 1100 && opcode < 1200) || !((opcode < 2100) || (opcode >= 2200))) {
                                if (opcode < 2000) {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                } else {
                                    opcode -= 1000;
                                    isp--;
                                    component = InterfaceList::getComponent(intStack[isp]);
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setScrollPos) {
                                    isp -= 2;
                                    component->scrollX = intStack[isp];
                                    if (component->scrollX > component->scrollMaxH - component->width) {
                                        component->scrollX = component->scrollMaxH - component->width;
                                    }
                                    if (component->scrollX < 0) {
                                        component->scrollX = 0;
                                    }
                                    component->scrollY = intStack[isp + 1];
                                    if (component->scrollY > component->scrollMaxV - component->height) {
                                        component->scrollY = component->scrollMaxV - component->height;
                                    }
                                    if (component->scrollY < 0) {
                                        component->scrollY = 0;
                                    }
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentScrollClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setRGB) {
                                    isp--;
                                    component->color = intStack[isp];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentColorClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setFilled) {
                                    isp--;
                                    component->filled = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTrans) {
                                    isp--;
                                    component->alpha = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setLineWid) {
                                    isp--;
                                    component->lineWidth = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setSprite) {
                                    isp--;
                                    component->spriteId = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::set2DAngle) {
                                    isp--;
                                    component->angle2d = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setSpriteTiling) {
                                    isp--;
                                    component->spriteTiling = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setModel) {
                                    component->modelType = 1;
                                    isp--;
                                    component->modelId = intStack[isp];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::set3DRotation) {
                                    isp -= 6;
                                    component->modelXOffset = intStack[isp];
                                    component->modelZOffset = intStack[isp + 1];
                                    component->modelXAngle = intStack[isp + 2];
                                    component->modelYAngle = intStack[isp + 3];
                                    component->modelYOffset = intStack[isp + 4];
                                    component->modelZoom = intStack[isp + 5];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelAngleClient(component->id);
                                        DelayedStateChange::setComponentModelOffsetClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setAnimation) {
                                    isp--;
                                    int3 = intStack[isp];
                                    if (component->modelSeqId != int3) {
                                        component->modelSeqId = int3;
                                        component->seqFrame = 0;
                                        component->seqCycle = 0;
                                        component->seqNextFrame = 1;
                                        InterfaceList::redraw(component);
                                    }
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentAnimClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setModelOrthog) {
                                    isp--;
                                    component->modelOrtho = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setText) {
                                    ssp--;
                                    str1 = stringStack[ssp];
                                    if (!str1->strEquals(component->text)) {
                                        component->text = str1;
                                        InterfaceList::redraw(component);
                                    }
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentTextClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setFont) {
                                    isp--;
                                    component->font = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTextAlignment) {
                                    isp -= 3;
                                    component->halign = intStack[isp];
                                    component->valign = intStack[isp + 1];
                                    component->vpadding = intStack[isp + 2];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTextAntiMacro) {
                                    isp--;
                                    component->shadowed = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setOutlineThickness) {
                                    isp--;
                                    component->outlineThickness = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setShadowColor) {
                                    isp--;
                                    component->shadowColor = intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setVFlip) {
                                    isp--;
                                    component->vFlip = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setHFlip) {
                                    isp--;
                                    component->hFlip = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setScrollMax) {
                                    isp -= 2;
                                    component->scrollMaxH = intStack[isp];
                                    component->scrollMaxV = intStack[isp + 1];
                                    InterfaceList::redraw(component);
                                    if (component->type == 0) {
                                        InterfaceList::layoutComponent(component, false);
                                    }
                                    continue;
                                }
                                if (opcode == 1121) {
                                    isp -= 2;
                                    component->modelViewAngle = (int16_t)intStack[isp];
                                    component->modelNearClip = (int16_t)intStack[isp + 1];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setAlpha) {
                                    isp--;
                                    component->hasAlpha = intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::set3DViewDistance) {
                                    isp--;
                                    component->modelZoom = intStack[isp];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelAngleClient(component->id);
                                    }
                                    continue;
                                }
                            } else if ((opcode >= 1200 && opcode < 1300) || !((opcode < 2200) || (opcode >= 2300))) {
                                if (opcode < 2000) {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                } else {
                                    isp--;
                                    component = InterfaceList::getComponent(intStack[isp]);
                                    opcode -= 1000;
                                }
                                InterfaceList::redraw(component);
                                if ((opcode == ScriptRunner::Cs2Opcodes::setItem) || (opcode == ScriptRunner::Cs2Opcodes::setItemNoNum)) {
                                    isp -= 2;
                                    int2 = intStack[isp + 1];
                                    int3 = intStack[isp];
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentObjClient(component->id);
                                        DelayedStateChange::setComponentModelAngleClient(component->id);
                                        DelayedStateChange::setComponentModelOffsetClient(component->id);
                                    }
                                    if (int3 == -1) {
                                        component->modelId = -1;
                                        component->modelType = 1;
                                        component->objId = -1;
                                    } else {
                                        component->objId = int3;
                                        component->objCount = int2;
                                        jvm::Ref<ObjType> objType = ObjTypeList::get(int3);
                                        component->modelYOffset = objType->zAngle2D;
                                        component->modelXOffset = objType->xOffset2D;
                                        component->modelXAngle = objType->xAngle2D;
                                        component->modelZOffset = objType->yOffset2D;
                                        component->modelYAngle = objType->yAngle2D;
                                        component->modelZoom = objType->zoom2d;
                                        if (component->modelViewportWidth > 0) {
                                            component->modelZoom = jvm::idiv(component->modelZoom * 32, component->modelViewportWidth);
                                        } else if (component->baseWidth > 0) {
                                            component->modelZoom = jvm::idiv(component->modelZoom * 32, component->baseWidth);
                                        }
                                        component->objDrawText = opcode != ScriptRunner::Cs2Opcodes::setItemNoNum;
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setNpcHead) {
                                    component->modelType = 2;
                                    isp--;
                                    component->modelId = intStack[isp];
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == 1202) {
                                    component->modelType = 3;
                                    component->modelId = PlayerList::self->appearance->getAppearanceHash();
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setPlayerHead) {
                                    component->modelType = 6;
                                    isp--;
                                    component->modelId = intStack[isp];
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setPlayerFull) {
                                    component->modelType = 5;
                                    isp--;
                                    component->modelId = intStack[isp];
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                            } else if ((opcode >= 1300 && opcode < 1400) || (opcode >= 2300 && opcode < 2400)) {
                                if (opcode >= 2000) {
                                    isp--;
                                    component = InterfaceList::getComponent(intStack[isp]);
                                    opcode -= 1000;
                                } else {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setContextMenuOption) {
                                    isp--;
                                    int3 = intStack[isp] - 1;
                                    if (int3 >= 0 && int3 <= 9) {
                                        ssp--;
                                        component->setOp(stringStack[ssp], int3);
                                        continue;
                                    }
                                    ssp--;
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDraggable) {
                                    isp -= 2;
                                    int2 = intStack[isp + 1];
                                    int3 = intStack[isp];
                                    component->dragParent = InterfaceList::getComponent(int3, int2);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDragRenderBehaviour) {
                                    isp--;
                                    component->dragRenderBehavior = intStack[isp] == 1;
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDragDeadZone) {
                                    isp--;
                                    component->dragDeadzone = intStack[isp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDragDeadTime) {
                                    isp--;
                                    component->dragDeadtime = intStack[isp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setOptionBase) {
                                    ssp--;
                                    component->optionBase = stringStack[ssp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTargetVerb) {
                                    ssp--;
                                    component->optionCircumfix = stringStack[ssp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setNoOptions) {
                                    component->ops = nullptr;
                                    continue;
                                }
                                if (opcode == 1308) {
                                    isp--;
                                    component->defaultTargetCursor = intStack[isp];
                                    isp--;
                                    component->targetCursor = intStack[isp];
                                    continue;
                                }
                                if (opcode == 1309) {
                                    isp--;
                                    int3 = intStack[isp];
                                    isp--;
                                    int2 = intStack[isp];
                                    if (int2 >= 1 && int2 <= 10) {
                                        component->setDragTarget(int2 - 1, int3);
                                    }
                                    continue;
                                }
                            } else {
                                int c = 0;
                                if ((opcode >= 1400 && opcode < 1500) || (opcode >= 2400 && opcode < 2500)) {
                                    if (opcode < 2000) {
                                        component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                    } else {
                                        opcode -= 1000;
                                        isp--;
                                        component = InterfaceList::getComponent(intStack[isp]);
                                    }
                                    jvm::JArray<int> triggers = nullptr;
                                    ssp--;
                                    str1 = stringStack[ssp];
                                    if (str1->length() > 0 && str1->charAt(str1->length() - 1) == 89) {
                                        isp--;
                                        argIndex = intStack[isp];
                                        if (argIndex > 0) {
                                            triggers = jvm::JArray<int>(argIndex);
                                            while (argIndex-- > 0) {
                                                isp--;
                                                triggers[argIndex] = intStack[isp];
                                            }
                                        }
                                        str1 = str1->substring(str1->length() - 1, 0);
                                    }
                                    jvm::JArray<jvm::Ref<jvm::JObject> > hookArgs = jvm::JArray<jvm::Ref<jvm::JObject> >(str1->length() + 1);
                                    for (c = hookArgs.length() - 1; c >= 1; c--) {
                                        if (str1->charAt(c - 1) == 115) {
                                            ssp--;
                                            hookArgs[c] = stringStack[ssp];
                                        } else {
                                            isp--;
                                            hookArgs[c] = jvm::Ref<jvm::JObject>(jvm::boxInt(intStack[isp]));
                                        }
                                    }
                                    isp--;
                                    c = intStack[isp];
                                    if (c == -1) {
                                        hookArgs = nullptr;
                                    } else {
                                        hookArgs[0] = jvm::Ref<jvm::JObject>(jvm::boxInt(c));
                                    }
                                    component->hasEventHandlers = true;
                                    if (opcode == ScriptRunner::Cs2Opcodes::hookMousePress) {
                                        component->onClickRepeat = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookDraggedOver) {
                                        component->onHold = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMouseRelease) {
                                        component->onRelease = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMouseEnter) {
                                        component->onMouseOver = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMouseExit) {
                                        component->onMouseLeave = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookDragStart) {
                                        component->onDragStart = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookUseWith) {
                                        component->onUseWith = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookVARP) {
                                        component->varpTriggers = triggers;
                                        component->onVarpTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookFrame) {
                                        component->onTimer = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookOptionClick) {
                                        component->onOptionClick = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookDragRelease) {
                                        component->onDragRelease = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookDrag) {
                                        component->onDrag = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMouseHover) {
                                        component->onMouseRepeat = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookContainer) {
                                        component->inventoryTriggers = triggers;
                                        component->onInvTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookSkill) {
                                        component->statTriggers = triggers;
                                        component->onStatTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookOnUse) {
                                        component->onUse = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookScroll) {
                                        component->onScroll = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMsg) {
                                        component->onMsg = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookKey) {
                                        component->onKey = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookFriendList) {
                                        component->onFriendTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookClanList) {
                                        component->onClanTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMiscData) {
                                        component->onMiscTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookDialogAbort) {
                                        component->onDialogAbort = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookWidgetsOpenClose) {
                                        component->onWidgetsOpenClose = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookGEUpdate) {
                                        component->onStockTransmit = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookMinimapUnlock) {
                                        component->onMinimapUnlock = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookResize) {
                                        component->onResize = hookArgs;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookVARC) {
                                        component->onVarcTransmit = hookArgs;
                                        component->varcTriggers = triggers;
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::hookSTRING) {
                                        component->varcstrTriggers = triggers;
                                        component->onVarcstrTransmit = hookArgs;
                                    }
                                    continue;
                                }
                                if (opcode < 1600) {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getX) {
                                        intStack[isp++] = component->x;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getY) {
                                        intStack[isp++] = component->y;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getWidth) {
                                        intStack[isp++] = component->width;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getHeight) {
                                        intStack[isp++] = component->height;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getHidden) {
                                        intStack[isp++] = component->hidden ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLayer) {
                                        intStack[isp++] = component->overlayer;
                                        continue;
                                    }
                                } else if (opcode < 1700) {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollX) {
                                        intStack[isp++] = component->scrollX;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollY) {
                                        intStack[isp++] = component->scrollY;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getText) {
                                        stringStack[ssp++] = component->text;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxH) {
                                        intStack[isp++] = component->scrollMaxH;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxV) {
                                        intStack[isp++] = component->scrollMaxV;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::get3DDistance) {
                                        intStack[isp++] = component->modelZoom;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateX) {
                                        intStack[isp++] = component->modelXAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateZ) {
                                        intStack[isp++] = component->modelYOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateY) {
                                        intStack[isp++] = component->modelYAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getAlpha) {
                                        intStack[isp++] = component->alpha;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelXOffset) {
                                        intStack[isp++] = component->modelXOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelYOffset) {
                                        intStack[isp++] = component->modelZOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSpriteId) {
                                        intStack[isp++] = component->spriteId;
                                        continue;
                                    }
                                } else if (opcode < 1800) {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemId) {
                                        intStack[isp++] = component->objId;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmt) {
                                        if (component->objId == -1) {
                                            intStack[isp++] = 0;
                                        } else {
                                            intStack[isp++] = component->objCount;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getChildId) {
                                        intStack[isp++] = component->createdComponentId;
                                        continue;
                                    }
                                } else if (opcode < 1900) {
                                    component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getTargetMask) {
                                        [&]() -> int { jvm::JArray<int> seq3 = intStack; int seq4 = isp++; return seq3[seq4] = InterfaceList::getServerActiveProperties(component)->getTargetMask(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOption) {
                                        isp--;
                                        int3 = intStack[isp];
                                        int3--;
                                        if (component->ops != nullptr && int3 < component->ops.length() && component->ops[int3] != nullptr) {
                                            stringStack[ssp++] = component->ops[int3];
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOptionBase) {
                                        if (component->optionBase == nullptr) {
                                            stringStack[ssp++] = EMPTY_STRING;
                                        } else {
                                            stringStack[ssp++] = component->optionBase;
                                        }
                                        continue;
                                    }
                                } else if (opcode < 2600) {
                                    isp--;
                                    component = InterfaceList::getComponent(intStack[isp]);
                                    if (opcode == ScriptRunner::Cs2Opcodes::getX2) {
                                        intStack[isp++] = component->x;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getY2) {
                                        intStack[isp++] = component->y;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getWidth2) {
                                        intStack[isp++] = component->width;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getHeight2) {
                                        intStack[isp++] = component->height;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isHidden2) {
                                        intStack[isp++] = component->hidden ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLayer2) {
                                        intStack[isp++] = component->overlayer;
                                        continue;
                                    }
                                } else if (opcode < 2700) {
                                    isp--;
                                    component = InterfaceList::getComponent(intStack[isp]);
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollX2) {
                                        intStack[isp++] = component->scrollX;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollY2) {
                                        intStack[isp++] = component->scrollY;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getText2) {
                                        stringStack[ssp++] = component->text;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxH2) {
                                        intStack[isp++] = component->scrollMaxH;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxV2) {
                                        intStack[isp++] = component->scrollMaxV;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::get3DDistance2) {
                                        intStack[isp++] = component->modelZoom;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateX2) {
                                        intStack[isp++] = component->modelXAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateZ2) {
                                        intStack[isp++] = component->modelYOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateY2) {
                                        intStack[isp++] = component->modelYAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getAlpha2) {
                                        intStack[isp++] = component->alpha;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelXOffset2) {
                                        intStack[isp++] = component->modelXOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelYOffset2) {
                                        intStack[isp++] = component->modelZOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSpriteId2) {
                                        intStack[isp++] = component->spriteId;
                                        continue;
                                    }
                                } else if (opcode < 2800) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemId2) {
                                        isp--;
                                        component = InterfaceList::getComponent(intStack[isp]);
                                        intStack[isp++] = component->objId;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmt2) {
                                        isp--;
                                        component = InterfaceList::getComponent(intStack[isp]);
                                        if (component->objId == -1) {
                                            intStack[isp++] = 0;
                                        } else {
                                            intStack[isp++] = component->objCount;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::hasChild) {
                                        isp--;
                                        int1 = intStack[isp];
                                        jvm::Ref<ComponentPointer> componentPointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)int1));
                                        if (componentPointer == nullptr) {
                                            intStack[isp++] = 0;
                                        } else {
                                            intStack[isp++] = 1;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::nextChild) {
                                        isp--;
                                        component = InterfaceList::getComponent(intStack[isp]);
                                        if (component->createdComponents == nullptr) {
                                            intStack[isp++] = 0;
                                            continue;
                                        }
                                        int3 = component->createdComponents.length();
                                        for (int2 = 0; int2 < component->createdComponents.length(); int2++) {
                                            if (component->createdComponents[int2] == nullptr) {
                                                int3 = int2;
                                                break;
                                            }
                                        }
                                        intStack[isp++] = int3;
                                        continue;
                                    }
                                    if ((opcode == ScriptRunner::Cs2Opcodes::hasChildModal) || (opcode == ScriptRunner::Cs2Opcodes::hasChildOverlay)) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        jvm::Ref<ComponentPointer> componentPointer2 = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((int64_t)int1));
                                        if (componentPointer2 != nullptr && componentPointer2->interfaceId == int3) {
                                            intStack[isp++] = 1;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                } else if (opcode < 2900) {
                                    isp--;
                                    component = InterfaceList::getComponent(intStack[isp]);
                                    if (opcode == ScriptRunner::Cs2Opcodes::getTargetMask2) {
                                        [&]() -> int { jvm::JArray<int> seq5 = intStack; int seq6 = isp++; return seq5[seq6] = InterfaceList::getServerActiveProperties(component)->getTargetMask(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOption2) {
                                        isp--;
                                        int3 = intStack[isp];
                                        int3--;
                                        if (component->ops != nullptr && component->ops.length() > int3 && component->ops[int3] != nullptr) {
                                            stringStack[ssp++] = component->ops[int3];
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOptionBase2) {
                                        if (component->optionBase == nullptr) {
                                            stringStack[ssp++] = EMPTY_STRING;
                                        } else {
                                            stringStack[ssp++] = component->optionBase;
                                        }
                                        continue;
                                    }
                                } else if (opcode < 3200) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::msg) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        Chat::add(EMPTY_STRING, 0, string);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::animateSelf) {
                                        isp -= 2;
                                        Player::animate(intStack[isp + 1], intStack[isp], PlayerList::self);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendCloseWidgetPacket) {
                                        ClientProt::closeWidget();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendIntegerInput) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        int3 = 0;
                                        if (string->isInt()) {
                                            int3 = string->parseInt();
                                        }
                                        Protocol::outboundBuffer->p1isaac(ClientProt::RESUME_P_COUNTDIALOG);
                                        Protocol::outboundBuffer->p4(int3);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendNameInput) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        Protocol::outboundBuffer->p1isaac(ClientProt::RESUME_P_NAMEDIALOG);
                                        Protocol::outboundBuffer->p8(string->encode37());
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendStringInput) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        Protocol::outboundBuffer->p1isaac(ClientProt::RESUME_P_STRINGDIALOG);
                                        Protocol::outboundBuffer->p1(string->length() + 1);
                                        Protocol::outboundBuffer->pjstr(string);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clickPlayerOption) {
                                        isp--;
                                        int1 = intStack[isp];
                                        ssp--;
                                        str1 = stringStack[ssp];
                                        ClientProt::clickPlayerOption(int1, str1);
                                        continue;
                                    }
                                    if (opcode == 3108) {
                                        isp -= 3;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        int2 = intStack[isp + 2];
                                        parentComponent = InterfaceList::getComponent(int2);
                                        Cs1ScriptRunner::startComponentDrag(int3, int1, parentComponent);
                                        continue;
                                    }
                                    if (opcode == 3109) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        targetComponent = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                                        int3 = intStack[isp + 1];
                                        Cs1ScriptRunner::startComponentDrag(int3, int1, targetComponent);
                                        continue;
                                    }
                                    if (opcode == 3110) {
                                        isp--;
                                        int1 = intStack[isp];
                                        Protocol::outboundBuffer->p1isaac(111);
                                        Protocol::outboundBuffer->p2(int1);
                                        continue;
                                    }
                                } else if (opcode < 3300) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::playSoundEffect) {
                                        isp -= 3;
                                        SoundPlayer::play(intStack[isp + 1], intStack[isp], intStack[isp + 2]);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::playMusic) {
                                        isp--;
                                        MusicPlayer::playSong(intStack[isp]);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::playMusicEffect) {
                                        isp -= 2;
                                        MusicPlayer::playJingle(intStack[isp + 1], intStack[isp]);
                                        continue;
                                    }
                                } else if (opcode < 3400) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getClientCycle) {
                                        intStack[isp++] = client::loop;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemIdInSlot) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        [&]() -> int { jvm::JArray<int> seq7 = intStack; int seq8 = isp++; return seq7[seq8] = Inv::getItemType(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInSlot) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq9 = intStack; int seq10 = isp++; return seq9[seq10] = Inv::getItemCount(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInContainer) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq11 = intStack; int seq12 = isp++; return seq11[seq12] = Inv::getSlotTotal(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemContainerLength) {
                                        isp--;
                                        int1 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq13 = intStack; int seq14 = isp++; return seq13[seq14] = InvTypeList::get(int1)->size; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSkillCurrentLvl) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = PlayerSkillXpTable::boostedLevels[int1];
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSkillActualLvl) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = PlayerSkillXpTable::baseLevels[int1];
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSkillXp) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = PlayerSkillXpTable::experience[int1];
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getMyLocation) {
                                        int1 = Player::plane;
                                        int3 = Camera::originX + (PlayerList::self->xFine >> 7);
                                        int2 = (PlayerList::self->yFine >> 7) + Camera::originY;
                                        intStack[isp++] = (int1 << 28) - (-(int3 << 14) - int2);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::x) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = (int1 >> 14) & 0x3FFF;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::z) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = int1 >> 28;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::y) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = int1 & 0x3FFF;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isMember) {
                                        intStack[isp++] = LoginManager::mapMembers ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemIdInInpsectingSlot) {
                                        isp -= 2;
                                        int1 = intStack[isp] + 32768;
                                        int3 = intStack[isp + 1];
                                        [&]() -> int { jvm::JArray<int> seq15 = intStack; int seq16 = isp++; return seq15[seq16] = Inv::getItemType(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInInspectingSlot) {
                                        isp -= 2;
                                        int1 = intStack[isp] + 32768;
                                        int3 = intStack[isp + 1];
                                        [&]() -> int { jvm::JArray<int> seq17 = intStack; int seq18 = isp++; return seq17[seq18] = Inv::getItemCount(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInInspectingContainer) {
                                        isp -= 2;
                                        int1 = intStack[isp] + 32768;
                                        int3 = intStack[isp + 1];
                                        [&]() -> int { jvm::JArray<int> seq19 = intStack; int seq20 = isp++; return seq19[seq20] = Inv::getSlotTotal(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getClientRights) {
                                        if (LoginManager::staffModLevel < 2) {
                                            intStack[isp++] = 0;
                                        } else {
                                            intStack[isp++] = LoginManager::staffModLevel;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSystemUpdateTimer) {
                                        intStack[isp++] = Player::rebootTimer;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getWorldId) {
                                        intStack[isp++] = Player::worldId;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRunEnergy) {
                                        intStack[isp++] = Player::runEnergy;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getPlayerWeight) {
                                        intStack[isp++] = Player::weight;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::hasMoreThen5Blackmarks) {
                                        if (LoginManager::blackmarks >= 5 && LoginManager::blackmarks <= 9) {
                                            intStack[isp++] = 1;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getBlackmarks) {
                                        if (LoginManager::blackmarks >= 5 && LoginManager::blackmarks <= 9) {
                                            intStack[isp++] = LoginManager::blackmarks;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isSiteSettingsMembers) {
                                        intStack[isp++] = LoginManager::playerMember ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getMyCombat) {
                                        intStack[isp++] = PlayerList::self->combatLevel;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::IsFemale) {
                                        intStack[isp++] = PlayerList::self->appearance->gender ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == 3328) {
                                        intStack[isp++] = LoginManager::playerUnderage && !LoginManager::parentalChatConsent ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::mapQuickchat) {
                                        intStack[isp++] = LoginManager::mapQuickChat ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getContainerFreeSlots) {
                                        isp--;
                                        int1 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq21 = intStack; int seq22 = isp++; return seq21[seq22] = Inv::getFreeSpace(int1); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getContainerIntAttrCountIgnoreStacks) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq23 = intStack; int seq24 = isp++; return seq23[seq24] = Inv::getTotalParam(false, int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getContainerIntAttrCount) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        [&]() -> int { jvm::JArray<int> seq25 = intStack; int seq26 = isp++; return seq25[seq26] = Inv::getTotalParam(true, int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLoginTypeRelatedMethod3333) {
                                        intStack[isp++] = LoginManager::loginType;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLanguage) {
                                        intStack[isp++] = client::language;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::moveCoord) {
                                        isp -= 4;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        int1 += int3 << 14;
                                        argIndex = intStack[isp + 3];
                                        int2 = intStack[isp + 2];
                                        int1 += int2 << 28;
                                        int1 += argIndex;
                                        intStack[isp++] = int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getAffid) {
                                        intStack[isp++] = client::affiliate;
                                        continue;
                                    }
                                } else if (opcode < 3500) {
                                    jvm::Ref<EnumType> enumType;
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamap) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        enumType = EnumTypeList::get(int1);
                                        if (enumType->valueType == 115) {
                                        }
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq27 = stringStack; int seq28 = ssp++; return seq27[seq28] = enumType->getString(int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamap2) {
                                        isp -= 4;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        argIndex = intStack[isp + 3];
                                        int2 = intStack[isp + 2];
                                        jvm::Ref<EnumType> enumType2 = EnumTypeList::get(int2);
                                        if (enumType2->keyType == int1 && enumType2->valueType == int3) {
                                            if (int3 == 115) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq29 = stringStack; int seq30 = ssp++; return seq29[seq30] = enumType2->getString(argIndex); }();
                                            } else {
                                                [&]() -> int { jvm::JArray<int> seq31 = intStack; int seq32 = isp++; return seq31[seq32] = enumType2->getInt(argIndex); }();
                                            }
                                            continue;
                                        }
                                        throw jvm::RuntimeException(jvm::String("C3408-1"));
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamapContainsValue) {
                                        isp -= 3;
                                        int3 = intStack[isp + 1];
                                        int2 = intStack[isp + 2];
                                        int1 = intStack[isp];
                                        if (int3 == -1) {
                                            throw jvm::RuntimeException(jvm::String("C3409-2"));
                                        }
                                        jvm::Ref<EnumType> enumType3 = EnumTypeList::get(int3);
                                        if (enumType3->valueType != int1) {
                                            throw jvm::RuntimeException(jvm::String("C3409-1"));
                                        }
                                        [&]() -> int { jvm::JArray<int> seq33 = intStack; int seq34 = isp++; return seq33[seq34] = enumType3->containsValue(int2) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamapContainsValue2) {
                                        isp--;
                                        int1 = intStack[isp];
                                        ssp--;
                                        str1 = stringStack[ssp];
                                        if (int1 == -1) {
                                            throw jvm::RuntimeException(jvm::String("C3410-2"));
                                        }
                                        enumType = EnumTypeList::get(int1);
                                        if (enumType->valueType != 115) {
                                            throw jvm::RuntimeException(jvm::String("C3410-1"));
                                        }
                                        [&]() -> int { jvm::JArray<int> seq35 = intStack; int seq36 = isp++; return seq35[seq36] = enumType->containsValue(str1) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamapSize) {
                                        isp--;
                                        int1 = intStack[isp];
                                        jvm::Ref<EnumType> enumType4 = EnumTypeList::get(int1);
                                        [&]() -> int { jvm::JArray<int> seq37 = intStack; int seq38 = isp++; return seq37[seq38] = enumType4->table->size(); }();
                                        continue;
                                    }
                                } else if (opcode < 3700) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendCount) {
                                        if (FriendsList::state == 0) {
                                            intStack[isp++] = -2;
                                        } else if (FriendsList::state == 1) {
                                            intStack[isp++] = -1;
                                        } else {
                                            intStack[isp++] = FriendsList::size;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendName) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (FriendsList::state == 2 && int1 < FriendsList::size) {
                                            stringStack[ssp++] = FriendsList::usernames[int1];
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendWorld) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (FriendsList::state == 2 && FriendsList::size > int1) {
                                            intStack[isp++] = FriendsList::worlds[int1];
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendRank) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (FriendsList::state == 2 && FriendsList::size > int1) {
                                            intStack[isp++] = FriendsList::ranks[int1];
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3604) {
                                        isp--;
                                        int3 = intStack[isp];
                                        ssp--;
                                        string = stringStack[ssp];
                                        FriendsList::setRank(string, int3);
                                        continue;
                                    }
                                    if (opcode == 3605) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        FriendsList::add(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3606) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        FriendsList::remove(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3607) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        IgnoreList::add(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3608) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        IgnoreList::remove(string->encode37());
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isFriend) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        if (string->startsWith(IMG0) || string->startsWith(IMG1)) {
                                            string = string->substring(7);
                                        }
                                        [&]() -> int { jvm::JArray<int> seq39 = intStack; int seq40 = isp++; return seq39[seq40] = FriendsList::contains(string) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendWorldName) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (FriendsList::state == 2 && FriendsList::size > int1) {
                                            stringStack[ssp++] = FriendsList::worldNames[int1];
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatDisplayName) {
                                        if (ClanChat::name == nullptr) {
                                            stringStack[ssp++] = EMPTY_STRING;
                                        } else {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq41 = stringStack; int seq42 = ssp++; return seq41[seq42] = ClanChat::name->toTitleCase(); }();
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanGetChatCount) {
                                        if (ClanChat::name == nullptr) {
                                            intStack[isp++] = 0;
                                        } else {
                                            intStack[isp++] = ClanChat::size;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatUsername) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (ClanChat::name != nullptr && ClanChat::size > int1) {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq43 = stringStack; int seq44 = ssp++; return seq43[seq44] = ClanChat::members[int1]->username->toTitleCase(); }();
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatUserWorld) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (ClanChat::name != nullptr && int1 < ClanChat::size) {
                                            intStack[isp++] = ClanChat::members[int1]->world;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatUserRank) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (ClanChat::name != nullptr && ClanChat::size > int1) {
                                            intStack[isp++] = (int)ClanChat::members[int1]->rank;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3616) {
                                        intStack[isp++] = (int)ClanChat::minKick;
                                        continue;
                                    }
                                    if (opcode == 3617) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        ClanChat::kick(string);
                                        continue;
                                    }
                                    if (opcode == 3618) {
                                        intStack[isp++] = (int)ClanChat::rank;
                                        continue;
                                    }
                                    if (opcode == 3619) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        ClanChat::join(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3620) {
                                        ClanChat::leave();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getIgnoreCount) {
                                        if (FriendsList::state == 0) {
                                            intStack[isp++] = -1;
                                        } else {
                                            intStack[isp++] = IgnoreList::size;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getIgnoreName) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (FriendsList::state != 0 && IgnoreList::size > int1) {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq45 = stringStack; int seq46 = ssp++; return seq45[seq46] = Base37::decode37(IgnoreList::encodedUsernames[int1])->toTitleCase(); }();
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == 3623) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        if (string->startsWith(IMG0) || string->startsWith(IMG1)) {
                                            string = string->substring(7);
                                        }
                                        [&]() -> int { jvm::JArray<int> seq47 = intStack; int seq48 = isp++; return seq47[seq48] = IgnoreList::contains(string) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == 3624) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (ClanChat::members != nullptr && ClanChat::size > int1 && ClanChat::members[int1]->username->equalsIgnoreCase(PlayerList::self->username)) {
                                            intStack[isp++] = 1;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3625) {
                                        if (ClanChat::owner == nullptr) {
                                            stringStack[ssp++] = EMPTY_STRING;
                                        } else {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq49 = stringStack; int seq50 = ssp++; return seq49[seq50] = ClanChat::owner->toTitleCase(); }();
                                        }
                                        continue;
                                    }
                                    if (opcode == 3626) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (ClanChat::name != nullptr && ClanChat::size > int1) {
                                            stringStack[ssp++] = ClanChat::members[int1]->worldName;
                                            continue;
                                        }
                                        stringStack[ssp++] = EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == 3627) {
                                        isp--;
                                        int1 = intStack[isp];
                                        if (FriendsList::state == 2 && int1 >= 0 && int1 < FriendsList::size) {
                                            intStack[isp++] = FriendsList::sameGame[int1] ? 1 : 0;
                                            continue;
                                        }
                                        intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3628) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        if (string->startsWith(IMG0) || string->startsWith(IMG1)) {
                                            string = string->substring(7);
                                        }
                                        [&]() -> int { jvm::JArray<int> seq51 = intStack; int seq52 = isp++; return seq51[seq52] = FriendsList::indexOf(string); }();
                                        continue;
                                    }
                                    if (opcode == 3629) {
                                        intStack[isp++] = client::country;
                                        continue;
                                    }
                                } else if (opcode < 4000) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsSelling) {
                                        isp--;
                                        int1 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq53 = intStack; int seq54 = isp++; return seq53[seq54] = StockMarketManager::offers[int1]->getType(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItem) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = StockMarketManager::offers[int1]->item;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItemPrice) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = StockMarketManager::offers[int1]->price;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItemAmt) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = StockMarketManager::offers[int1]->count;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItemAmtTransfered) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = StockMarketManager::offers[int1]->completedCount;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGECashTransfered) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = StockMarketManager::offers[int1]->completedGold;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGENotStarted) {
                                        isp--;
                                        int1 = intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        intStack[isp++] = int3 == 0 ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsStatus2) {
                                        isp--;
                                        int1 = intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        intStack[isp++] = int3 == 2 ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsDone) {
                                        isp--;
                                        int1 = intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        intStack[isp++] = int3 == 5 ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsStatus1) {
                                        isp--;
                                        int1 = intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        intStack[isp++] = int3 == 1 ? 1 : 0;
                                        continue;
                                    }
                                } else if (opcode < 4100) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::add) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = int3 + int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::subtract) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = int1 - int3;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::multiply) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = int3 * int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::divide) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = jvm::idiv(int1, int3);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::rndExcl) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = jvm::d2i(((double)int1 * jvm::mathRandom()));
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::rnd) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = jvm::d2i((jvm::mathRandom() * (double)(int1 + 1)));
                                        continue;
                                    }
                                    if (opcode == 4006) {
                                        isp -= 5;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        argIndex = intStack[isp + 3];
                                        int2 = intStack[isp + 2];
                                        c = intStack[isp + 4];
                                        intStack[isp++] = jvm::idiv((int3 - int1) * (c + -int2), (argIndex - int2)) + int1;
                                        continue;
                                    }
                                    int64_t longVal2 = 0;
                                    int64_t longVal1 = 0;
                                    if (opcode == ScriptRunner::Cs2Opcodes::addPercent) {
                                        isp -= 2;
                                        longVal1 = (int64_t)intStack[isp];
                                        longVal2 = (int64_t)intStack[isp + 1];
                                        intStack[isp++] = (int)(longVal1 * longVal2 / INT64_C(100) + longVal1);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::flagBit) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = int1 | (jvm::ishl(0x1, int3));
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::unflagBit) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = (-(jvm::ishl(0x1, int3)) - 1) & int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isBitFlagged) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = (int1 & (jvm::ishl(0x1, int3))) == 0 ? 0 : 1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::mod) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        intStack[isp++] = jvm::irem(int1, int3);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::pow) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        if (int1 == 0) {
                                            intStack[isp++] = 0;
                                        } else {
                                            intStack[isp++] = jvm::d2i(std::pow((double)int1, (double)int3));
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::root) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        if (int1 == 0) {
                                            intStack[isp++] = 0;
                                        } else if (int3 == 0) {
                                            intStack[isp++] = 2147483647;
                                        } else {
                                            intStack[isp++] = jvm::d2i(std::pow((double)int1, 1.0 / (double)int3));
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::bitAnd) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        intStack[isp++] = int3 & int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::bitOr) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = int1 | int3;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::min_) {
                                        isp -= 2;
                                        int1 = intStack[isp];
                                        int3 = intStack[isp + 1];
                                        intStack[isp++] = int1 < int3 ? int1 : int3;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::max_) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        intStack[isp++] = int3 >= int1 ? int3 : int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::multiplyDivide) {
                                        isp -= 3;
                                        longVal1 = (int64_t)intStack[isp];
                                        longVal2 = (int64_t)intStack[isp + 1];
                                        int64_t longVal3 = (int64_t)intStack[isp + 2];
                                        intStack[isp++] = (int)(jvm::ldiv(longVal1 * longVal3, longVal2));
                                        continue;
                                    }
                                } else if (opcode >= 4200) {
                                    jvm::Ref<ParamType> paramType;
                                    if (opcode < 4300) {
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemName) {
                                            isp--;
                                            int1 = intStack[isp];
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq55 = stringStack; int seq56 = ssp++; return seq55[seq56] = ObjTypeList::get(int1)->name; }();
                                            continue;
                                        }
                                        jvm::Ref<ObjType> itemType;
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemGroundOption) {
                                            isp -= 2;
                                            int1 = intStack[isp];
                                            int3 = intStack[isp + 1];
                                            itemType = ObjTypeList::get(int1);
                                            if (int3 >= 1 && int3 <= 5 && itemType->ops[int3 - 1] != nullptr) {
                                                stringStack[ssp++] = itemType->ops[int3 - 1];
                                                continue;
                                            }
                                            stringStack[ssp++] = EMPTY_STRING;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemOption) {
                                            isp -= 2;
                                            int1 = intStack[isp];
                                            int3 = intStack[isp + 1];
                                            itemType = ObjTypeList::get(int1);
                                            if (int3 >= 1 && int3 <= 5 && itemType->iops[int3 - 1] != nullptr) {
                                                stringStack[ssp++] = itemType->iops[int3 - 1];
                                                continue;
                                            }
                                            stringStack[ssp++] = EMPTY_STRING;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemValue) {
                                            isp--;
                                            int1 = intStack[isp];
                                            [&]() -> int { jvm::JArray<int> seq57 = intStack; int seq58 = isp++; return seq57[seq58] = ObjTypeList::get(int1)->cost; }();
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::itemIsStackable) {
                                            isp--;
                                            int1 = intStack[isp];
                                            [&]() -> int { jvm::JArray<int> seq59 = intStack; int seq60 = isp++; return seq59[seq60] = ObjTypeList::get(int1)->stackable == 1 ? 1 : 0; }();
                                            continue;
                                        }
                                        jvm::Ref<ObjType> certType;
                                        if (opcode == ScriptRunner::Cs2Opcodes::getNotedItem) {
                                            isp--;
                                            int1 = intStack[isp];
                                            certType = ObjTypeList::get(int1);
                                            if (certType->certtemplate == -1 && certType->certlink >= 0) {
                                                intStack[isp++] = certType->certlink;
                                                continue;
                                            }
                                            intStack[isp++] = int1;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::getRealItem) {
                                            isp--;
                                            int1 = intStack[isp];
                                            certType = ObjTypeList::get(int1);
                                            if (certType->certtemplate >= 0 && certType->certlink >= 0) {
                                                intStack[isp++] = certType->certlink;
                                                continue;
                                            }
                                            intStack[isp++] = int1;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::itemIsMembers) {
                                            isp--;
                                            int1 = intStack[isp];
                                            [&]() -> int { jvm::JArray<int> seq61 = intStack; int seq62 = isp++; return seq61[seq62] = ObjTypeList::get(int1)->members ? 1 : 0; }();
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::itemAttribute) {
                                            isp -= 2;
                                            int1 = intStack[isp];
                                            int3 = intStack[isp + 1];
                                            paramType = ParamTypeList::get(int3);
                                            if (paramType->isString()) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq63 = stringStack; int seq64 = ssp++; return seq63[seq64] = ObjTypeList::get(int1)->getParam(paramType->defaultString, int3); }();
                                            } else {
                                                [&]() -> int { jvm::JArray<int> seq65 = intStack; int seq66 = isp++; return seq65[seq66] = ObjTypeList::get(int1)->getParam(paramType->defaultInt, int3); }();
                                            }
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::searchItem) {
                                            ssp--;
                                            string = stringStack[ssp];
                                            isp--;
                                            int3 = intStack[isp];
                                            Find::search(int3 == 1, string);
                                            intStack[isp++] = Find::index;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::nextSearchResult) {
                                            if (Find::results != nullptr && Find::size < Find::index) {
                                                [&]() -> int { jvm::JArray<int> seq67 = intStack; int seq68 = isp++; return seq67[seq68] = Find::results[Find::size++] & 0xFFFF; }();
                                                continue;
                                            }
                                            intStack[isp++] = -1;
                                            continue;
                                        }
                                        if (opcode == 4212) {
                                            Find::size = 0;
                                            continue;
                                        }
                                    } else if (opcode < 4400) {
                                        if (opcode == ScriptRunner::Cs2Opcodes::getNpcAttribute) {
                                            isp -= 2;
                                            int1 = intStack[isp];
                                            int3 = intStack[isp + 1];
                                            paramType = ParamTypeList::get(int3);
                                            if (paramType->isString()) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq69 = stringStack; int seq70 = ssp++; return seq69[seq70] = NpcTypeList::get(int1)->getParam(int3, paramType->defaultString); }();
                                            } else {
                                                [&]() -> int { jvm::JArray<int> seq71 = intStack; int seq72 = isp++; return seq71[seq72] = NpcTypeList::get(int1)->getParam(int3, paramType->defaultInt); }();
                                            }
                                            continue;
                                        }
                                    } else if (opcode >= 4500) {
                                        if (opcode >= 4600) {
                                            if (opcode < 5100) {
                                                if (opcode == ScriptRunner::Cs2Opcodes::getPublicChatSetting) {
                                                    intStack[isp++] = Chat::publicFilter;
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::setChatSettings) {
                                                    isp -= 3;
                                                    Chat::publicFilter = intStack[isp];
                                                    Chat::privateFilter = intStack[isp + 1];
                                                    Chat::tradeFilter = intStack[isp + 2];
                                                    Protocol::outboundBuffer->p1isaac(ClientProt::SET_CHATFILTERSETTINGS);
                                                    Protocol::outboundBuffer->p1(Chat::publicFilter);
                                                    Protocol::outboundBuffer->p1(Chat::privateFilter);
                                                    Protocol::outboundBuffer->p1(Chat::tradeFilter);
                                                    continue;
                                                }
                                                if (opcode == 5002) {
                                                    ssp--;
                                                    string = stringStack[ssp];
                                                    isp -= 2;
                                                    int3 = intStack[isp];
                                                    int2 = intStack[isp + 1];
                                                    Protocol::outboundBuffer->p1isaac(ClientProt::BUG_REPORT);
                                                    Protocol::outboundBuffer->p8(string->encode37());
                                                    Protocol::outboundBuffer->p1(int3 - 1);
                                                    Protocol::outboundBuffer->p1(int2);
                                                    continue;
                                                }
                                                if (opcode == 5003) {
                                                    str1 = nullptr;
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    if (int1 < 100) {
                                                        str1 = Chat::messages[int1];
                                                    }
                                                    if (str1 == nullptr) {
                                                        str1 = EMPTY_STRING;
                                                    }
                                                    stringStack[ssp++] = str1;
                                                    continue;
                                                }
                                                if (opcode == 5004) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    int3 = -1;
                                                    if (int1 < 100 && Chat::messages[int1] != nullptr) {
                                                        int3 = Chat::types[int1];
                                                    }
                                                    intStack[isp++] = int3;
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::getPrivateChatSetting) {
                                                    intStack[isp++] = Chat::privateFilter;
                                                    continue;
                                                }
                                                if (opcode == 5008) {
                                                    ssp--;
                                                    string = stringStack[ssp];
                                                    if (!string->startsWith(DOUBLE_COLON)) {
                                                        if (LoginManager::staffModLevel == 0 && ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat)) {
                                                            continue;
                                                        }
                                                        str1 = string->toLowerCase();
                                                        int8_t chatColor = (int8_t)0;
                                                        if (str1->startsWith(LocalizedText::STABLE_CHATCOL0)) {
                                                            chatColor = (int8_t)0;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL0->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL1)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL1->length());
                                                            chatColor = (int8_t)1;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL2)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL2->length());
                                                            chatColor = (int8_t)2;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL3)) {
                                                            chatColor = (int8_t)3;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL3->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL4)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL4->length());
                                                            chatColor = (int8_t)4;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL5)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL5->length());
                                                            chatColor = (int8_t)5;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL6)) {
                                                            chatColor = (int8_t)6;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL6->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL7)) {
                                                            chatColor = (int8_t)7;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL7->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL8)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL8->length());
                                                            chatColor = (int8_t)8;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL9)) {
                                                            chatColor = (int8_t)9;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL9->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL10)) {
                                                            chatColor = (int8_t)10;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL10->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL11)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL11->length());
                                                            chatColor = (int8_t)11;
                                                        } else if (client::language != 0) {
                                                            if (str1->startsWith(LocalizedText::CHATCOL0)) {
                                                                chatColor = (int8_t)0;
                                                                string = string->substring(LocalizedText::CHATCOL0->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL1)) {
                                                                string = string->substring(LocalizedText::CHATCOL1->length());
                                                                chatColor = (int8_t)1;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL2)) {
                                                                string = string->substring(LocalizedText::CHATCOL2->length());
                                                                chatColor = (int8_t)2;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL3)) {
                                                                string = string->substring(LocalizedText::CHATCOL3->length());
                                                                chatColor = (int8_t)3;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL4)) {
                                                                string = string->substring(LocalizedText::CHATCOL4->length());
                                                                chatColor = (int8_t)4;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL5)) {
                                                                chatColor = (int8_t)5;
                                                                string = string->substring(LocalizedText::CHATCOL5->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL6)) {
                                                                string = string->substring(LocalizedText::CHATCOL6->length());
                                                                chatColor = (int8_t)6;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL7)) {
                                                                chatColor = (int8_t)7;
                                                                string = string->substring(LocalizedText::CHATCOL7->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL8)) {
                                                                chatColor = (int8_t)8;
                                                                string = string->substring(LocalizedText::CHATCOL8->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL9)) {
                                                                chatColor = (int8_t)9;
                                                                string = string->substring(LocalizedText::CHATCOL9->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL10)) {
                                                                string = string->substring(LocalizedText::CHATCOL10->length());
                                                                chatColor = (int8_t)10;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL11)) {
                                                                string = string->substring(LocalizedText::CHATCOL11->length());
                                                                chatColor = (int8_t)11;
                                                            }
                                                        }
                                                        int8_t chatEffect = (int8_t)0;
                                                        str1 = string->toLowerCase();
                                                        if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT1)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT1->length());
                                                            chatEffect = (int8_t)1;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT2)) {
                                                            chatEffect = (int8_t)2;
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT2->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT3)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT3->length());
                                                            chatEffect = (int8_t)3;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT4)) {
                                                            chatEffect = (int8_t)4;
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT4->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECTC5)) {
                                                            chatEffect = (int8_t)5;
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECTC5->length());
                                                        } else if (client::language != 0) {
                                                            if (str1->startsWith(LocalizedText::CHATEFFECT1)) {
                                                                string = string->substring(LocalizedText::CHATEFFECT1->length());
                                                                chatEffect = (int8_t)1;
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT2)) {
                                                                chatEffect = (int8_t)2;
                                                                string = string->substring(LocalizedText::CHATEFFECT2->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT3)) {
                                                                chatEffect = (int8_t)3;
                                                                string = string->substring(LocalizedText::CHATEFFECT3->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT4)) {
                                                                chatEffect = (int8_t)4;
                                                                string = string->substring(LocalizedText::CHATEFFECT4->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT5)) {
                                                                string = string->substring(LocalizedText::CHATEFFECT5->length());
                                                                chatEffect = (int8_t)5;
                                                            }
                                                        }
                                                        Protocol::outboundBuffer->p1isaac(237);
                                                        Protocol::outboundBuffer->p1(0);
                                                        c = Protocol::outboundBuffer->offset;
                                                        Protocol::outboundBuffer->p1((int)chatColor);
                                                        Protocol::outboundBuffer->p1((int)chatEffect);
                                                        WordPack::encode(Protocol::outboundBuffer, string);
                                                        Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - c);
                                                        continue;
                                                    }
                                                    Cheat::execute(string);
                                                    continue;
                                                }
                                                if (opcode == 5009) {
                                                    ssp -= 2;
                                                    str1 = stringStack[ssp + 1];
                                                    string = stringStack[ssp];
                                                    if ((LoginManager::staffModLevel != 0) || ((!LoginManager::playerUnderage || LoginManager::parentalChatConsent) && !LoginManager::mapQuickChat)) {
                                                        Protocol::outboundBuffer->p1isaac(201);
                                                        Protocol::outboundBuffer->p1(0);
                                                        int2 = Protocol::outboundBuffer->offset;
                                                        Protocol::outboundBuffer->p8(string->encode37());
                                                        WordPack::encode(Protocol::outboundBuffer, str1);
                                                        Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int2);
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5010) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    str1 = nullptr;
                                                    if (int1 < 100) {
                                                        str1 = Chat::names[int1];
                                                    }
                                                    if (str1 == nullptr) {
                                                        str1 = EMPTY_STRING;
                                                    }
                                                    stringStack[ssp++] = str1;
                                                    continue;
                                                }
                                                if (opcode == 5011) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    str1 = nullptr;
                                                    if (int1 < 100) {
                                                        str1 = Chat::clans[int1];
                                                    }
                                                    if (str1 == nullptr) {
                                                        str1 = EMPTY_STRING;
                                                    }
                                                    stringStack[ssp++] = str1;
                                                    continue;
                                                }
                                                if (opcode == 5012) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    int3 = -1;
                                                    if (int1 < 100) {
                                                        int3 = Chat::phraseIds[int1];
                                                    }
                                                    intStack[isp++] = int3;
                                                    continue;
                                                }
                                                if (opcode == 5015) {
                                                    if ((PlayerList::self == nullptr) || (PlayerList::self->username == nullptr)) {
                                                        string = Player::usernameInput;
                                                    } else {
                                                        string = PlayerList::self->getName();
                                                    }
                                                    stringStack[ssp++] = string;
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::getTradeSetting) {
                                                    intStack[isp++] = Chat::tradeFilter;
                                                    continue;
                                                }
                                                if (opcode == 5017) {
                                                    intStack[isp++] = Chat::size;
                                                    continue;
                                                }
                                                if (opcode == 5050) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq73 = stringStack; int seq74 = ssp++; return seq73[seq74] = QuickChatCatTypeList::get(int1)->description; }();
                                                    continue;
                                                }
                                                jvm::Ref<QuickChatCatType> quickChatCat;
                                                if (opcode == 5051) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    quickChatCat = QuickChatCatTypeList::get(int1);
                                                    if (quickChatCat->subcategories == nullptr) {
                                                        intStack[isp++] = 0;
                                                    } else {
                                                        intStack[isp++] = quickChatCat->subcategories.length();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5052) {
                                                    isp -= 2;
                                                    int1 = intStack[isp];
                                                    int3 = intStack[isp + 1];
                                                    jvm::Ref<QuickChatCatType> quickChatCat2 = QuickChatCatTypeList::get(int1);
                                                    argIndex = quickChatCat2->subcategories[int3];
                                                    intStack[isp++] = argIndex;
                                                    continue;
                                                }
                                                if (opcode == 5053) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    quickChatCat = QuickChatCatTypeList::get(int1);
                                                    if (quickChatCat->phrases == nullptr) {
                                                        intStack[isp++] = 0;
                                                    } else {
                                                        intStack[isp++] = quickChatCat->phrases.length();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5054) {
                                                    isp -= 2;
                                                    int3 = intStack[isp + 1];
                                                    int1 = intStack[isp];
                                                    [&]() -> int { jvm::JArray<int> seq75 = intStack; int seq76 = isp++; return seq75[seq76] = QuickChatCatTypeList::get(int1)->phrases[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5055) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq77 = stringStack; int seq78 = ssp++; return seq77[seq78] = QuickChatPhraseTypeList::get(int1)->getText(); }();
                                                    continue;
                                                }
                                                if (opcode == 5056) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    jvm::Ref<QuickChatPhraseType> phraseType = QuickChatPhraseTypeList::get(int1);
                                                    if (phraseType->automaticResponses == nullptr) {
                                                        intStack[isp++] = 0;
                                                    } else {
                                                        intStack[isp++] = phraseType->automaticResponses.length();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5057) {
                                                    isp -= 2;
                                                    int3 = intStack[isp + 1];
                                                    int1 = intStack[isp];
                                                    [&]() -> int { jvm::JArray<int> seq79 = intStack; int seq80 = isp++; return seq79[seq80] = QuickChatPhraseTypeList::get(int1)->automaticResponses[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5058) {
                                                    activePhrase = jvm::jnew<QuickChatPhrase>();
                                                    isp--;
                                                    activePhrase->id = intStack[isp];
                                                    activePhrase->type = QuickChatPhraseTypeList::get(activePhrase->id);
                                                    activePhrase->values = jvm::JArray<int>(activePhrase->type->getDynamicCommandCount());
                                                    continue;
                                                }
                                                if (opcode == 5059) {
                                                    Protocol::outboundBuffer->p1isaac(167);
                                                    Protocol::outboundBuffer->p1(0);
                                                    int1 = Protocol::outboundBuffer->offset;
                                                    Protocol::outboundBuffer->p1(0);
                                                    Protocol::outboundBuffer->p2(activePhrase->id);
                                                    activePhrase->type->encodeMessage(Protocol::outboundBuffer, activePhrase->values);
                                                    Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int1);
                                                    continue;
                                                }
                                                if (opcode == 5060) {
                                                    ssp--;
                                                    string = stringStack[ssp];
                                                    Protocol::outboundBuffer->p1isaac(178);
                                                    Protocol::outboundBuffer->p1(0);
                                                    int3 = Protocol::outboundBuffer->offset;
                                                    Protocol::outboundBuffer->p8(string->encode37());
                                                    Protocol::outboundBuffer->p2(activePhrase->id);
                                                    activePhrase->type->encodeMessage(Protocol::outboundBuffer, activePhrase->values);
                                                    Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int3);
                                                    continue;
                                                }
                                                if (opcode == 5061) {
                                                    Protocol::outboundBuffer->p1isaac(167);
                                                    Protocol::outboundBuffer->p1(0);
                                                    int1 = Protocol::outboundBuffer->offset;
                                                    Protocol::outboundBuffer->p1(1);
                                                    Protocol::outboundBuffer->p2(activePhrase->id);
                                                    activePhrase->type->encodeMessage(Protocol::outboundBuffer, activePhrase->values);
                                                    Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int1);
                                                    continue;
                                                }
                                                if (opcode == 5062) {
                                                    isp -= 2;
                                                    int3 = intStack[isp + 1];
                                                    int1 = intStack[isp];
                                                    [&]() -> int { jvm::JArray<int> seq81 = intStack; int seq82 = isp++; return seq81[seq82] = QuickChatCatTypeList::get(int1)->subcategoryShortcuts[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5063) {
                                                    isp -= 2;
                                                    int3 = intStack[isp + 1];
                                                    int1 = intStack[isp];
                                                    [&]() -> int { jvm::JArray<int> seq83 = intStack; int seq84 = isp++; return seq83[seq84] = QuickChatCatTypeList::get(int1)->phraseShortcuts[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5064) {
                                                    isp -= 2;
                                                    int3 = intStack[isp + 1];
                                                    int1 = intStack[isp];
                                                    if (int3 == -1) {
                                                        intStack[isp++] = -1;
                                                    } else {
                                                        [&]() -> int { jvm::JArray<int> seq85 = intStack; int seq86 = isp++; return seq85[seq86] = QuickChatCatTypeList::get(int1)->getSubcategoryByShortcut(int3); }();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5065) {
                                                    isp -= 2;
                                                    int1 = intStack[isp];
                                                    int3 = intStack[isp + 1];
                                                    if (int3 == -1) {
                                                        intStack[isp++] = -1;
                                                    } else {
                                                        [&]() -> int { jvm::JArray<int> seq87 = intStack; int seq88 = isp++; return seq87[seq88] = QuickChatCatTypeList::get(int1)->getPhraseByShortcut(int3); }();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5066) {
                                                    isp--;
                                                    int1 = intStack[isp];
                                                    [&]() -> int { jvm::JArray<int> seq89 = intStack; int seq90 = isp++; return seq89[seq90] = QuickChatPhraseTypeList::get(int1)->getDynamicCommandCount(); }();
                                                    continue;
                                                }
                                                if (opcode == 5067) {
                                                    isp -= 2;
                                                    int3 = intStack[isp + 1];
                                                    int1 = intStack[isp];
                                                    int2 = QuickChatPhraseTypeList::get(int1)->getDynamicCommand(int3);
                                                    intStack[isp++] = int2;
                                                    continue;
                                                }
                                                if (opcode == 5068) {
                                                    isp -= 2;
                                                    int1 = intStack[isp];
                                                    int3 = intStack[isp + 1];
                                                    activePhrase->values[int1] = int3;
                                                    continue;
                                                }
                                                if (opcode == 5069) {
                                                    isp -= 2;
                                                    int1 = intStack[isp];
                                                    int3 = intStack[isp + 1];
                                                    activePhrase->values[int1] = int3;
                                                    continue;
                                                }
                                                if (opcode == 5070) {
                                                    isp -= 3;
                                                    int1 = intStack[isp];
                                                    int2 = intStack[isp + 2];
                                                    int3 = intStack[isp + 1];
                                                    jvm::Ref<QuickChatPhraseType> type = QuickChatPhraseTypeList::get(int1);
                                                    if (type->getDynamicCommand(int3) != 0) {
                                                        throw jvm::RuntimeException(jvm::String("bad command"));
                                                    }
                                                    [&]() -> int { jvm::JArray<int> seq91 = intStack; int seq92 = isp++; return seq91[seq92] = type->getDynamicCommandParam(int2, int3); }();
                                                    continue;
                                                }
                                                if (opcode == 5071) {
                                                    ssp--;
                                                    string = stringStack[ssp];
                                                    isp--;
                                                    boolValue = intStack[isp] == 1;
                                                    Find::findQuickChatPhrases(boolValue, string);
                                                    intStack[isp++] = Find::index;
                                                    continue;
                                                }
                                                if (opcode == 5072) {
                                                    if (Find::results != nullptr && Find::size < Find::index) {
                                                        [&]() -> int { jvm::JArray<int> seq93 = intStack; int seq94 = isp++; return seq93[seq94] = Find::results[Find::size++] & 0xFFFF; }();
                                                        continue;
                                                    }
                                                    intStack[isp++] = -1;
                                                    continue;
                                                }
                                                if (opcode == 5073) {
                                                    Find::size = 0;
                                                    continue;
                                                }
                                            } else if (opcode < 5200) {
                                                if (opcode == ScriptRunner::Cs2Opcodes::isHoldingAlt) {
                                                    if (Keyboard::pressedKeys[Keyboard::KEY_ALT]) {
                                                        intStack[isp++] = 1;
                                                    } else {
                                                        intStack[isp++] = 0;
                                                    }
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::isHoldingCtrl) {
                                                    if (Keyboard::pressedKeys[Keyboard::KEY_CTRL]) {
                                                        intStack[isp++] = 1;
                                                    } else {
                                                        intStack[isp++] = 0;
                                                    }
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::isHoldingShift) {
                                                    if (Keyboard::pressedKeys[Keyboard::KEY_SHIFT]) {
                                                        intStack[isp++] = 1;
                                                    } else {
                                                        intStack[isp++] = 0;
                                                    }
                                                    continue;
                                                }
                                            } else {
                                                bool found = false;
                                                if (opcode < 5300) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setWorldmapZoom) {
                                                        isp--;
                                                        WorldMap::setTargetZoom(intStack[isp]);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getWorldmapZoom) {
                                                        [&]() -> int { jvm::JArray<int> seq95 = intStack; int seq96 = isp++; return seq95[seq96] = WorldMap::getTargetZoom(); }();
                                                        continue;
                                                    }
                                                    if (opcode == 5202) {
                                                        isp--;
                                                        WorldMap::highlightMapElement(intStack[isp]);
                                                        continue;
                                                    }
                                                    if (opcode == 5203) {
                                                        ssp--;
                                                        WorldMap::panToLabelByPrefix(stringStack[ssp]);
                                                        continue;
                                                    }
                                                    if (opcode == 5204) {
                                                        stringStack[ssp - 1] = WorldMap::getLabelTextByPrefix(stringStack[ssp - 1]);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::loadDungeonmap) {
                                                        ssp--;
                                                        WorldMap::switchMap(stringStack[ssp]);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDungeonmap) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        jvm::Ref<Map> sourceMap = MapList::getContainingSource((int1 >> 14) & 0x3FFF, int1 & 0x3FFF);
                                                        if (sourceMap == nullptr) {
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                        } else {
                                                            stringStack[ssp++] = sourceMap->group;
                                                        }
                                                        continue;
                                                    }
                                                    jvm::Ref<Map> map;
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDungeonMapName) {
                                                        ssp--;
                                                        map = MapList::get(stringStack[ssp]);
                                                        if (map != nullptr && map->name != nullptr) {
                                                            stringStack[ssp++] = map->name;
                                                            continue;
                                                        }
                                                        stringStack[ssp++] = EMPTY_STRING;
                                                        continue;
                                                    }
                                                    if (opcode == 5208) {
                                                        intStack[isp++] = WorldMap::viewportWidth;
                                                        intStack[isp++] = WorldMap::viewportHeight;
                                                        continue;
                                                    }
                                                    if (opcode == 5209) {
                                                        intStack[isp++] = WorldMap::originX + WorldMap::viewX;
                                                        intStack[isp++] = WorldMap::originY + WorldMap::length - WorldMap::viewY - 1;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDungeonmapCenter) {
                                                        map = WorldMap::getCurrentMap();
                                                        if (map == nullptr) {
                                                            intStack[isp++] = 0;
                                                            intStack[isp++] = 0;
                                                        } else {
                                                            intStack[isp++] = map->originX * 64;
                                                            intStack[isp++] = map->originY * 64;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5211) {
                                                        map = WorldMap::getCurrentMap();
                                                        if (map == nullptr) {
                                                            intStack[isp++] = 0;
                                                            intStack[isp++] = 0;
                                                        } else {
                                                            intStack[isp++] = map->displayMaxZ - map->displayMinX;
                                                            intStack[isp++] = map->displayMinZ - map->displayMaxX;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5212) {
                                                        int1 = WorldMap::getFirstVisibleLabel();
                                                        int2 = 0;
                                                        if (int1 == -1) {
                                                            str1 = EMPTY_STRING;
                                                        } else {
                                                            str1 = WorldMap::labels->names[int1];
                                                            int2 = WorldMap::labels->getLabelSize(int1);
                                                        }
                                                        str1 = str1->replaceAll(SPACE, BR_TAG);
                                                        stringStack[ssp++] = str1;
                                                        intStack[isp++] = int2;
                                                        continue;
                                                    }
                                                    if (opcode == 5213) {
                                                        int2 = 0;
                                                        int1 = WorldMap::getNextVisibleLabel();
                                                        if (int1 == -1) {
                                                            str1 = EMPTY_STRING;
                                                        } else {
                                                            str1 = WorldMap::labels->names[int1];
                                                            int2 = WorldMap::labels->getLabelSize(int1);
                                                        }
                                                        str1 = str1->replaceAll(SPACE, BR_TAG);
                                                        stringStack[ssp++] = str1;
                                                        intStack[isp++] = int2;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setPositionInMap) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        WorldMap::panToCoords((int1 >> 14) & 0x3FFF, int1 & 0x3FFF);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::dungeonmapContains) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        ssp--;
                                                        str1 = stringStack[ssp];
                                                        found = false;
                                                        jvm::Ref<SecondaryLinkedList> mapsAtCoord = findMapsAtCoordinate((int1 >> 14) & 0x3FFF, int1 & 0x3FFF);
                                                        for (jvm::Ref<Map> mapEntry = jvm::jcast<Map>(mapsAtCoord->head()); mapEntry != nullptr; mapEntry = jvm::jcast<Map>(mapsAtCoord->next())) {
                                                            if (mapEntry->group->equalsIgnoreCase(str1)) {
                                                                found = true;
                                                                break;
                                                            }
                                                        }
                                                        if (found) {
                                                            intStack[isp++] = 1;
                                                        } else {
                                                            intStack[isp++] = 0;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5216) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        MapList::toggleMapVisibility(int1);
                                                        continue;
                                                    }
                                                    if (opcode == 5217) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (MapList::isMapVisible(int1)) {
                                                            intStack[isp++] = 1;
                                                        } else {
                                                            intStack[isp++] = 0;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getMapDefaultZoom) {
                                                        map = WorldMap::getCurrentMap();
                                                        if (map == nullptr) {
                                                            intStack[isp++] = -1;
                                                        } else {
                                                            intStack[isp++] = map->defaultZoom;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5219) {
                                                        ssp--;
                                                        WorldMap::panToLabelByExactName(stringStack[ssp]);
                                                        continue;
                                                    }
                                                    if (opcode == 5220) {
                                                        intStack[isp++] = WorldMap::loadPercentage == 100 ? 1 : 0;
                                                        continue;
                                                    }
                                                } else if (opcode < 5400) {
                                                    if (opcode == 5300) {
                                                        isp -= 2;
                                                        int3 = intStack[isp + 1];
                                                        int1 = intStack[isp];
                                                        DisplayMode::setWindowMode(false, 3, int1, int3);
                                                        intStack[isp++] = GameShell::fullScreenFrame == nullptr ? 0 : 1;
                                                        continue;
                                                    }
                                                    if (opcode == 5301) {
                                                        if (GameShell::fullScreenFrame != nullptr) {
                                                            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5302) {
                                                        jvm::JArray<jvm::Ref<DisplayMode> > displayModes = DisplayMode::getDisplayModes();
                                                        intStack[isp++] = displayModes.length();
                                                        continue;
                                                    }
                                                    if (opcode == 5303) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        jvm::JArray<jvm::Ref<DisplayMode> > displayModes = DisplayMode::getDisplayModes();
                                                        intStack[isp++] = displayModes[int1]->width;
                                                        intStack[isp++] = displayModes[int1]->height;
                                                        continue;
                                                    }
                                                    if (opcode == 5305) {
                                                        int3 = Preferences::fullScreenHeight;
                                                        int1 = Preferences::fullScreenWidth;
                                                        int2 = -1;
                                                        jvm::JArray<jvm::Ref<DisplayMode> > displayModes = DisplayMode::getDisplayModes();
                                                        for (c = 0; c < displayModes.length(); c++) {
                                                            jvm::Ref<DisplayMode> displayMode = displayModes[c];
                                                            if (int1 == displayMode->width && displayMode->height == int3) {
                                                                int2 = c;
                                                                break;
                                                            }
                                                        }
                                                        intStack[isp++] = int2;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDisplayMode) {
                                                        [&]() -> int { jvm::JArray<int> seq97 = intStack; int seq98 = isp++; return seq97[seq98] = DisplayMode::getWindowMode(); }();
                                                        continue;
                                                    }
                                                    if (opcode == 5307) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        DisplayMode::setWindowMode(false, int1, -1, -1);
                                                        continue;
                                                    }
                                                    if (opcode == 5308) {
                                                        intStack[isp++] = Preferences::favoriteWorlds;
                                                        continue;
                                                    }
                                                    if (opcode == 5309) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        Preferences::favoriteWorlds = int1;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                } else if (opcode < 5500) {
                                                    if (opcode == 5400) {
                                                        ssp -= 2;
                                                        string = stringStack[ssp];
                                                        str1 = stringStack[ssp + 1];
                                                        isp--;
                                                        int2 = intStack[isp];
                                                        Protocol::outboundBuffer->p1isaac(117);
                                                        Protocol::outboundBuffer->p1([&]() -> int { int seq99 = Buffer::gjstrlen(string); return seq99 + Buffer::gjstrlen(str1); }() + 1);
                                                        Protocol::outboundBuffer->pjstr(string);
                                                        Protocol::outboundBuffer->pjstr(str1);
                                                        Protocol::outboundBuffer->p1(int2);
                                                        continue;
                                                    }
                                                    if (opcode == 5401) {
                                                        isp -= 2;
                                                        client::scriptRecolorPalette[intStack[isp]] = (int16_t)ColorUtils::rgbToHsl(intStack[isp + 1]);
                                                        ObjTypeList::clearModels();
                                                        ObjTypeList::clearSprites();
                                                        NpcTypeList::clearModels();
                                                        NpcTypeList::clearHeadModels();
                                                        forceRedrawAllRectangles();
                                                        continue;
                                                    }
                                                    if (opcode == 5405) {
                                                        isp -= 2;
                                                        int1 = intStack[isp];
                                                        int3 = intStack[isp + 1];
                                                        if (int1 >= 0 && int1 < 2) {
                                                            Camera::cameraPathData[int1] = jvm::newArray2D<int>(int3 << 1, 4);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5406) {
                                                        isp -= 7;
                                                        int1 = intStack[isp];
                                                        int3 = intStack[isp + 1] << 1;
                                                        argIndex = intStack[isp + 3];
                                                        int2 = intStack[isp + 2];
                                                        c = intStack[isp + 4];
                                                        int speed = intStack[isp + 6];
                                                        j = intStack[isp + 5];
                                                        if (int1 >= 0 && int1 < 2 && Camera::cameraPathData[int1] != nullptr && int3 >= 0 && Camera::cameraPathData[int1].length() > int3) {
                                                            Camera::cameraPathData[int1][int3] = jvm::JArray<int>{((int2 >> 14) & 0x3FFF) * 128, argIndex, (int2 & 0x3FFF) * 128, speed};
                                                            Camera::cameraPathData[int1][int3 + 1] = jvm::JArray<int>{((c >> 14) & 0x3FFF) * 128, j, (c & 0x3FFF) * 128};
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5407) {
                                                        isp--;
                                                        int1 = Camera::cameraPathData[intStack[isp]].length() >> 1;
                                                        intStack[isp++] = int1;
                                                        continue;
                                                    }
                                                    if (opcode == 5411) {
                                                        if (GameShell::fullScreenFrame != nullptr) {
                                                            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
                                                        }
                                                        if (GameShell::frame == nullptr) {
                                                            openUrl(buildSettingsUrl(), false);
                                                        } else {
                                                            jvm::systemExit(0);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getLastIp5419) {
                                                        string = EMPTY_STRING;
                                                        if (Player::lastLogAddress != nullptr) {
                                                            string = JagString::formatIp(Player::lastLogAddress->intArg2);
                                                            if (Player::lastLogAddress->result != nullptr) {
                                                                jvm::JArray<int8_t> ipBytes = jvm::getBytesLatin1((jvm::jcast<jvm::JStringBox>(Player::lastLogAddress->result)->value));
                                                                string = JagString::decodeString(ipBytes, ipBytes.length(), 0);
                                                            }
                                                        }
                                                        stringStack[ssp++] = string;
                                                        continue;
                                                    }
                                                    if (opcode == 5420) {
                                                        intStack[isp++] = SignLink::clientMode == 3 ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 5421) {
                                                        if (GameShell::fullScreenFrame != nullptr) {
                                                            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
                                                        }
                                                        isp--;
                                                        boolValue = intStack[isp] == 1;
                                                        ssp--;
                                                        string = stringStack[ssp];
                                                        jvm::Ref<JagString> fullUrl = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{buildSettingsUrl(), string});
                                                        if ((GameShell::frame != nullptr) || (boolValue && SignLink::clientMode != 3 && jvm::startsWith(SignLink::osName, jvm::String("win")) && !client::haveIe6)) {
                                                            Protocol::newTab = boolValue;
                                                            url = fullUrl;
                                                            Protocol::openUrlRequest = GameShell::signLink->openUrl(jvm::newStringLatin1(fullUrl->toByteArray()));
                                                            continue;
                                                        }
                                                        openUrl(fullUrl, boolValue);
                                                        continue;
                                                    }
                                                    if (opcode == 5422) {
                                                        isp--;
                                                        int2 = intStack[isp];
                                                        ssp -= 2;
                                                        str1 = stringStack[ssp + 1];
                                                        string = stringStack[ssp];
                                                        if (string->length() > 0) {
                                                            if (PlayerList::playerNames == nullptr) {
                                                                PlayerList::playerNames = jvm::JArray<jvm::Ref<JagString> >(PlayerList::nameSlotCounts[client::game]);
                                                            }
                                                            PlayerList::playerNames[int2] = string;
                                                        }
                                                        if (str1->length() > 0) {
                                                            if (PlayerList::playerNames2 == nullptr) {
                                                                PlayerList::playerNames2 = jvm::JArray<jvm::Ref<JagString> >(PlayerList::nameSlotCounts[client::game]);
                                                            }
                                                            PlayerList::playerNames2[int2] = str1;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5423) {
                                                        ssp--;
                                                        stringStack[ssp]->print();
                                                        continue;
                                                    }
                                                    if (opcode == 5424) {
                                                        isp -= 11;
                                                        LoginManager::menuFillColor = intStack[isp];
                                                        LoginManager::menuFillTransparency = intStack[isp + 1];
                                                        LoginManager::menuHighlightColor = intStack[isp + 2];
                                                        LoginManager::menuHighlightTransparency = intStack[isp + 3];
                                                        LoginManager::menuHeaderFillSpriteId = intStack[isp + 4];
                                                        LoginManager::menuHeaderEdgeSpriteId = intStack[isp + 5];
                                                        LoginManager::menuBottomFillSpriteId = intStack[isp + 6];
                                                        LoginManager::menuSideFillSpriteId = intStack[isp + 7];
                                                        LoginManager::menuBottomEdgeSpriteId = intStack[isp + 8];
                                                        LoginManager::menuTextColor = intStack[isp + 9];
                                                        LoginManager::menuHighlightTextColor = intStack[isp + 10];
                                                        client::js5Archive8->isFileReady(LoginManager::menuHeaderFillSpriteId);
                                                        client::js5Archive8->isFileReady(LoginManager::menuHeaderEdgeSpriteId);
                                                        client::js5Archive8->isFileReady(LoginManager::menuBottomFillSpriteId);
                                                        client::js5Archive8->isFileReady(LoginManager::menuSideFillSpriteId);
                                                        client::js5Archive8->isFileReady(LoginManager::menuBottomEdgeSpriteId);
                                                        InterfaceList::useStyledMenu = true;
                                                        continue;
                                                    }
                                                    if (opcode == 5425) {
                                                        LoginManager::clearLoginScreenSprites();
                                                        InterfaceList::useStyledMenu = false;
                                                        continue;
                                                    }
                                                    if (opcode == 5426) {
                                                        isp--;
                                                        scriptCursorId = intStack[isp];
                                                        continue;
                                                    }
                                                    if (opcode == 5427) {
                                                        isp -= 2;
                                                        MiniMap::useCursor = intStack[isp];
                                                        MiniMap::examineCursor = intStack[isp + 1];
                                                        continue;
                                                    }
                                                } else if (opcode < 5600) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraMoveTo) {
                                                        isp -= 4;
                                                        int1 = intStack[isp];
                                                        argIndex = intStack[isp + 3];
                                                        int2 = intStack[isp + 2];
                                                        int3 = intStack[isp + 1];
                                                        Camera::setLockedPosition(false, int2, int3, argIndex, (int1 & 0x3FFF) - Camera::originY, ((int1 >> 14) & 0x3FFF) - Camera::originX);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraPointAt) {
                                                        isp -= 4;
                                                        int3 = intStack[isp + 1];
                                                        int1 = intStack[isp];
                                                        argIndex = intStack[isp + 3];
                                                        int2 = intStack[isp + 2];
                                                        Camera::setLockedLookAt(int3, (int1 & 0x3FFF) - Camera::originY, int2, ((int1 >> 14) & 0x3FFF) - Camera::originX, argIndex);
                                                        continue;
                                                    }
                                                    if (opcode == 5502) {
                                                        isp -= 6;
                                                        int1 = intStack[isp];
                                                        if (int1 >= 2) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::movePathId = int1;
                                                        int3 = intStack[isp + 1];
                                                        if (Camera::cameraPathData[Camera::movePathId].length() >> 1 <= int3 + 1) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::moveSplineIndex = int3;
                                                        Camera::splineProgress = 0;
                                                        Camera::moveSplineSpeedStart = intStack[isp + 2];
                                                        Camera::moveSplineSpeedEnd = intStack[isp + 3];
                                                        int2 = intStack[isp + 4];
                                                        if (int2 >= 2) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::lookAtPathId = int2;
                                                        argIndex = intStack[isp + 5];
                                                        if (Camera::cameraPathData[Camera::lookAtPathId].length() >> 1 <= argIndex + 1) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::lookAtSplineIndex = argIndex;
                                                        Camera::cameraType = 3;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraUnlock) {
                                                        Camera::resetCameraEffects();
                                                        continue;
                                                    }
                                                    if (opcode == 5504) {
                                                        isp -= 2;
                                                        Camera::pitchTarget = (double)intStack[isp];
                                                        Camera::yawTarget = (double)intStack[isp + 1];
                                                        if (Camera::cameraType == 2) {
                                                            Camera::cameraYaw = jvm::d2i(Camera::yawTarget);
                                                            Camera::cameraPitch = jvm::d2i(Camera::pitchTarget);
                                                        }
                                                        Camera::clampCameraAngle();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraGetVrot) {
                                                        intStack[isp++] = jvm::d2i(Camera::pitchTarget);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraGetHrot) {
                                                        intStack[isp++] = jvm::d2i(Camera::yawTarget);
                                                        continue;
                                                    }
                                                } else if (opcode < 5700) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::directlogin) {
                                                        ssp -= 2;
                                                        string = stringStack[ssp];
                                                        str1 = stringStack[ssp + 1];
                                                        isp--;
                                                        int2 = intStack[isp];
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0 && WorldList::step == 0) {
                                                            LoginManager::startLogin(string, str1, int2);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::skipLoginstage10) {
                                                        LoginManager::continueDelayedLogin();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::resetRCs) {
                                                        if (LoginManager::step == 0) {
                                                            LoginManager::reply = -2;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5603) {
                                                        isp -= 4;
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0 && WorldList::step == 0) {
                                                            CreateManager::checkInfo(intStack[isp + 2], intStack[isp + 3], intStack[isp], intStack[isp + 1]);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::sendRequestAccount) {
                                                        ssp--;
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0 && WorldList::step == 0) {
                                                            CreateManager::checkName(stringStack[ssp]->encode37());
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::sendCreateAccount) {
                                                        isp -= 4;
                                                        ssp -= 2;
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0 && WorldList::step == 0) {
                                                            CreateManager::createAccount(intStack[isp], intStack[isp + 3], intStack[isp + 1], stringStack[ssp + 1], stringStack[ssp]->encode37(), intStack[isp + 2]);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::resetAccountCreateRC) {
                                                        if (CreateManager::step == 0) {
                                                            CreateManager::reply = -2;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getGameloginRc) {
                                                        intStack[isp++] = LoginManager::reply;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getWorldswitchTimer) {
                                                        intStack[isp++] = LoginManager::hopTime;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getAccountCreateRC) {
                                                        intStack[isp++] = CreateManager::reply;
                                                        continue;
                                                    }
                                                    if (opcode == 5610) {
                                                        for (int1 = 0; int1 < 5; int1++) {
                                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq100 = stringStack; int seq101 = ssp++; return seq100[seq101] = CreateManager::suggestedNames.length() > int1 ? CreateManager::suggestedNames[int1]->toTitleCase() : EMPTY_STRING; }();
                                                        }
                                                        CreateManager::suggestedNames = nullptr;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDetailedRC) {
                                                        intStack[isp++] = LoginManager::disallowResult;
                                                        continue;
                                                    }
                                                } else if (opcode < 6100) {
                                                    if (opcode == 6001) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (int1 < 1) {
                                                            int1 = 1;
                                                        }
                                                        if (int1 > 4) {
                                                            int1 = 4;
                                                        }
                                                        Preferences::brightness = int1;
                                                        if (!GlRenderer::enabled || !Preferences::highDetailLighting) {
                                                            if (Preferences::brightness == 1) {
                                                                Rasteriser::setBrightness(0.9f);
                                                            }
                                                            if (Preferences::brightness == 2) {
                                                                Rasteriser::setBrightness(0.8f);
                                                            }
                                                            if (Preferences::brightness == 3) {
                                                                Rasteriser::setBrightness(0.7f);
                                                            }
                                                            if (Preferences::brightness == 4) {
                                                                Rasteriser::setBrightness(0.6f);
                                                            }
                                                        }
                                                        if (GlRenderer::enabled) {
                                                            FogManager::setInstantFade();
                                                            if (!Preferences::highDetailLighting) {
                                                                refreshGameStateAfterSettingsChange();
                                                            }
                                                        }
                                                        ObjTypeList::clearSprites();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6002) {
                                                        isp--;
                                                        Preferences::setAllVisibleLevels(intStack[isp] == 1);
                                                        LocTypeList::clear();
                                                        refreshGameStateAfterSettingsChange();
                                                        updateRoofRemovalMode();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6003) {
                                                        isp--;
                                                        Preferences::removeRoofsSelectively = intStack[isp] == 1;
                                                        updateRoofRemovalMode();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6005) {
                                                        isp--;
                                                        Preferences::showGroundDecorations = intStack[isp] == 1;
                                                        refreshGameStateAfterSettingsChange();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6006) {
                                                        isp--;
                                                        Preferences::highDetailTextures = intStack[isp] == 1;
                                                        (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->setLowDetail(!Preferences::highDetailTextures);
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6007) {
                                                        isp--;
                                                        Preferences::manyIdleAnimations = intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6008) {
                                                        isp--;
                                                        Preferences::flickeringEffectsOn = intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6009) {
                                                        isp--;
                                                        Preferences::manyGroundTextures = intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6010) {
                                                        isp--;
                                                        Preferences::characterShadowsOn = intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6011) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        Preferences::sceneryShadowsType = int1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6012) {
                                                        if (GlRenderer::enabled) {
                                                            MaterialManager::setMaterial(0, 0);
                                                        }
                                                        isp--;
                                                        Preferences::highDetailLighting = intStack[isp] == 1;
                                                        if (GlRenderer::enabled && Preferences::highDetailLighting) {
                                                            Rasteriser::setBrightness(0.7f);
                                                        } else {
                                                            if (Preferences::brightness == 1) {
                                                                Rasteriser::setBrightness(0.9f);
                                                            }
                                                            if (Preferences::brightness == 2) {
                                                                Rasteriser::setBrightness(0.8f);
                                                            }
                                                            if (Preferences::brightness == 3) {
                                                                Rasteriser::setBrightness(0.7f);
                                                            }
                                                            if (Preferences::brightness == 4) {
                                                                Rasteriser::setBrightness(0.6f);
                                                            }
                                                        }
                                                        refreshGameStateAfterSettingsChange();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6014) {
                                                        isp--;
                                                        Preferences::highWaterDetail = intStack[isp] == 1;
                                                        if (GlRenderer::enabled) {
                                                            refreshGameStateAfterSettingsChange();
                                                        }
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6015) {
                                                        isp--;
                                                        Preferences::fogEnabled = intStack[isp] == 1;
                                                        if (GlRenderer::enabled) {
                                                            FogManager::setInstantFade();
                                                        }
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == SmaaMenu::OP_SET) {  // not in Java
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        SmaaMenu::set((int1 < 0) || (int1 > 4) ? platform::Smaa::OFF : (platform::Smaa::Preset)int1);
                                                        continue;
                                                    }
                                                    if (opcode == 6016) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (GlRenderer::enabled) {
                                                            GameShell::replaceCanvas = true;
                                                        }
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        Preferences::antiAliasingMode = int1;
                                                        continue;
                                                    }
                                                    if (opcode == 6017) {
                                                        isp--;
                                                        Preferences::stereo = intStack[isp] == 1;
                                                        client::reinitAudio();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6018) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (int1 < 0) {
                                                            int1 = 0;
                                                        }
                                                        if (int1 > 127) {
                                                            int1 = 127;
                                                        }
                                                        Preferences::soundEffectVolume = int1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6019) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (int1 < 0) {
                                                            int1 = 0;
                                                        }
                                                        if (int1 > 255) {
                                                            int1 = 255;
                                                        }
                                                        if (int1 != Preferences::musicVolume) {
                                                            if (Preferences::musicVolume == 0 && MusicPlayer::groupId != -1) {
                                                                MidiPlayer::playImmediate(client::js5Archive6, MusicPlayer::groupId, int1);
                                                                MidiPlayer::jingle = false;
                                                            } else if (int1 == 0) {
                                                                MidiPlayer::stop();
                                                                MidiPlayer::jingle = false;
                                                            } else {
                                                                MidiPlayer::setVolume(int1);
                                                            }
                                                            Preferences::musicVolume = int1;
                                                        }
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6020) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (int1 < 0) {
                                                            int1 = 0;
                                                        }
                                                        if (int1 > 127) {
                                                            int1 = 127;
                                                        }
                                                        Preferences::ambientSoundsVolume = int1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6021) {
                                                        isp--;
                                                        neverRemoveRoofs = intStack[isp] == 1;
                                                        updateRoofRemovalMode();
                                                        continue;
                                                    }
                                                    if (opcode == 6023) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (int1 < 0) {
                                                            int1 = 0;
                                                        }
                                                        if (int1 > 2) {
                                                            int1 = 2;
                                                        }
                                                        boolValue = false;
                                                        if (GameShell::maxMemory < 96) {
                                                            boolValue = true;
                                                            int1 = 0;
                                                        }
                                                        Preferences::setParticles(int1);
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        intStack[isp++] = boolValue ? 0 : 1;
                                                        continue;
                                                    }
                                                    if (opcode == 6024) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        Preferences::windowMode = int1;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                    if (opcode == 6028) {
                                                        isp--;
                                                        Preferences::cursorsEnabled = intStack[isp] != 0;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                } else if (opcode < 6200) {
                                                    if (opcode == 6101) {
                                                        intStack[isp++] = Preferences::brightness;
                                                        continue;
                                                    }
                                                    if (opcode == 6102) {
                                                        [&]() -> int { jvm::JArray<int> seq102 = intStack; int seq103 = isp++; return seq102[seq103] = SceneGraph::allLevelsAreVisible() ? 1 : 0; }();
                                                        continue;
                                                    }
                                                    if (opcode == 6103) {
                                                        intStack[isp++] = Preferences::removeRoofsSelectively ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6105) {
                                                        intStack[isp++] = Preferences::showGroundDecorations ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6106) {
                                                        intStack[isp++] = Preferences::highDetailTextures ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6107) {
                                                        intStack[isp++] = Preferences::manyIdleAnimations ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6108) {
                                                        intStack[isp++] = Preferences::flickeringEffectsOn ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6109) {
                                                        intStack[isp++] = Preferences::manyGroundTextures ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6110) {
                                                        intStack[isp++] = Preferences::characterShadowsOn ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6111) {
                                                        intStack[isp++] = Preferences::sceneryShadowsType;
                                                        continue;
                                                    }
                                                    if (opcode == 6112) {
                                                        intStack[isp++] = Preferences::highDetailLighting ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6114) {
                                                        intStack[isp++] = Preferences::highWaterDetail ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6115) {
                                                        intStack[isp++] = Preferences::fogEnabled ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == SmaaMenu::OP_GET) {  // not in Java
                                                        intStack[isp++] = (int)platform::Smaa::preset();
                                                        continue;
                                                    }
                                                    if (opcode == SmaaMenu::OP_SUPPORTED) {  // not in Java
                                                        intStack[isp++] = SmaaMenu::supported() ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6116) {
                                                        intStack[isp++] = Preferences::antiAliasingMode;
                                                        continue;
                                                    }
                                                    if (opcode == 6117) {
                                                        intStack[isp++] = Preferences::stereo ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6118) {
                                                        intStack[isp++] = Preferences::soundEffectVolume;
                                                        continue;
                                                    }
                                                    if (opcode == 6119) {
                                                        intStack[isp++] = Preferences::musicVolume;
                                                        continue;
                                                    }
                                                    if (opcode == 6120) {
                                                        intStack[isp++] = Preferences::ambientSoundsVolume;
                                                        continue;
                                                    }
                                                    if (opcode == 6121) {
                                                        if (GlRenderer::enabled) {
                                                            intStack[isp++] = GlRenderer::arbMultisampleSupported ? 1 : 0;
                                                        } else {
                                                            intStack[isp++] = 0;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6123) {
                                                        [&]() -> int { jvm::JArray<int> seq104 = intStack; int seq105 = isp++; return seq104[seq105] = Preferences::getParticleSetting(); }();
                                                        continue;
                                                    }
                                                    if (opcode == 6124) {
                                                        intStack[isp++] = Preferences::windowMode;
                                                        continue;
                                                    }
                                                    if (opcode == 6128) {
                                                        intStack[isp++] = Preferences::cursorsEnabled ? 1 : 0;
                                                        continue;
                                                    }
                                                } else if (opcode < 6300) {
                                                    if (opcode == 6200) {
                                                        isp -= 2;
                                                        nearZoom = (int16_t)intStack[isp];
                                                        if (nearZoom <= 0) {
                                                            nearZoom = (int16_t)256;
                                                        }
                                                        farZoom = (int16_t)intStack[isp + 1];
                                                        if (farZoom <= 0) {
                                                            farZoom = (int16_t)205;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6201) {
                                                        isp -= 2;
                                                        minViewDistance = (int16_t)intStack[isp];
                                                        if (minViewDistance <= 0) {
                                                            minViewDistance = (int16_t)256;
                                                        }
                                                        maxViewDistance = (int16_t)intStack[isp + 1];
                                                        if (maxViewDistance <= 0) {
                                                            maxViewDistance = (int16_t)320;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6202) {
                                                        isp -= 4;
                                                        minZoom = (int16_t)intStack[isp];
                                                        if (minZoom <= 0) {
                                                            minZoom = (int16_t)1;
                                                        }
                                                        maxZoom = (int16_t)intStack[isp + 1];
                                                        if (maxZoom <= 0) {
                                                            maxZoom = (int16_t)32767;
                                                        } else if (minZoom > maxZoom) {
                                                            maxZoom = minZoom;
                                                        }
                                                        minFov = (int16_t)intStack[isp + 2];
                                                        if (minFov <= 0) {
                                                            minFov = (int16_t)1;
                                                        }
                                                        maxFov = (int16_t)intStack[isp + 3];
                                                        if (maxFov <= 0) {
                                                            maxFov = (int16_t)32767;
                                                        } else if (maxFov < minFov) {
                                                            maxFov = minFov;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6203) {
                                                        calculateViewportBounds(InterfaceList::gameViewportComponent->width, 0, InterfaceList::gameViewportComponent->height, 0, false);
                                                        intStack[isp++] = viewportWidth;
                                                        intStack[isp++] = viewportHeight;
                                                        continue;
                                                    }
                                                    if (opcode == 6204) {
                                                        intStack[isp++] = (int)minViewDistance;
                                                        intStack[isp++] = (int)maxViewDistance;
                                                        continue;
                                                    }
                                                    if (opcode == 6205) {
                                                        intStack[isp++] = (int)nearZoom;
                                                        intStack[isp++] = (int)farZoom;
                                                        continue;
                                                    }
                                                } else if (opcode < 6400) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getMinute) {
                                                        [&]() -> int { jvm::JArray<int> seq106 = intStack; int seq107 = isp++; return seq106[seq107] = (int)(MonotonicClock::currentTimeMillis() / INT64_C(60000)); }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getCurrentDaysSinceLaunch) {
                                                        [&]() -> int { jvm::JArray<int> seq108 = intStack; int seq109 = isp++; return seq108[seq109] = (int)(MonotonicClock::currentTimeMillis() / INT64_C(86400000)) - 11745; }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDaysSinceLaunch) {
                                                        isp -= 3;
                                                        int2 = intStack[isp + 2];
                                                        int3 = intStack[isp + 1];
                                                        int1 = intStack[isp];
                                                        aCalendar2->clear();
                                                        aCalendar2->set(jext::java_util_Calendar::HOUR_OF_DAY, 12);
                                                        aCalendar2->set(int2, int3, int1);
                                                        [&]() -> int { jvm::JArray<int> seq110 = intStack; int seq111 = isp++; return seq110[seq111] = (int)(aCalendar2->getTime()->getTime() / INT64_C(86400000)) - 11745; }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getYear) {
                                                        aCalendar2->clear();
                                                        aCalendar2->setTime(jvm::jnew<jext::java_util_Date>(MonotonicClock::currentTimeMillis()));
                                                        [&]() -> int { jvm::JArray<int> seq112 = intStack; int seq113 = isp++; return seq112[seq113] = aCalendar2->get(jext::java_util_Calendar::YEAR); }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::isLeapYear) {
                                                        boolValue = true;
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (int1 < 0) {
                                                            boolValue = (int1 + 1) % 4 == 0;
                                                        } else if (int1 < 1582) {
                                                            boolValue = int1 % 4 == 0;
                                                        } else if (int1 % 4 != 0) {
                                                            boolValue = false;
                                                        } else if (int1 % 100 != 0) {
                                                            boolValue = true;
                                                        } else if (int1 % 400 != 0) {
                                                            boolValue = false;
                                                        }
                                                        intStack[isp++] = boolValue ? 1 : 0;
                                                        continue;
                                                    }
                                                } else if (opcode < 6500) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::canShowVideoAd) {
                                                        [&]() -> int { jvm::JArray<int> seq114 = intStack; int seq115 = isp++; return seq114[seq115] = client::showVideoAd() ? 1 : 0; }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::isShowingVideoAd) {
                                                        [&]() -> int { jvm::JArray<int> seq116 = intStack; int seq117 = isp++; return seq116[seq117] = isShowingVideoAd() ? 1 : 0; }();
                                                        continue;
                                                    }
                                                } else if (opcode < 6600) {
                                                    if (opcode == 6500) {
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0) {
                                                            [&]() -> int { jvm::JArray<int> seq118 = intStack; int seq119 = isp++; return seq118[seq119] = WorldList::fetch() == -1 ? 0 : 1; }();
                                                            continue;
                                                        }
                                                        intStack[isp++] = 1;
                                                        continue;
                                                    }
                                                    jvm::Ref<WorldInfo> worldInfo;
                                                    jvm::Ref<World> world;
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getFirstWorldData) {
                                                        world = WorldList::getFirstWorld();
                                                        if (world == nullptr) {
                                                            intStack[isp++] = -1;
                                                            intStack[isp++] = 0;
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                            intStack[isp++] = 0;
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                            intStack[isp++] = 0;
                                                        } else {
                                                            intStack[isp++] = world->id;
                                                            intStack[isp++] = world->flags;
                                                            stringStack[ssp++] = world->activity;
                                                            worldInfo = world->getWorldInfo();
                                                            intStack[isp++] = worldInfo->flag;
                                                            stringStack[ssp++] = worldInfo->name;
                                                            intStack[isp++] = world->players;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getNextWorldData) {
                                                        world = WorldList::getNextWorld();
                                                        if (world == nullptr) {
                                                            intStack[isp++] = -1;
                                                            intStack[isp++] = 0;
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                            intStack[isp++] = 0;
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                            intStack[isp++] = 0;
                                                        } else {
                                                            intStack[isp++] = world->id;
                                                            intStack[isp++] = world->flags;
                                                            stringStack[ssp++] = world->activity;
                                                            worldInfo = world->getWorldInfo();
                                                            intStack[isp++] = worldInfo->flag;
                                                            stringStack[ssp++] = worldInfo->name;
                                                            intStack[isp++] = world->players;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setWorldHost) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0) {
                                                            [&]() -> int { jvm::JArray<int> seq120 = intStack; int seq121 = isp++; return seq120[seq121] = WorldList::hopWorld(int1) ? 1 : 0; }();
                                                            continue;
                                                        }
                                                        intStack[isp++] = 0;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setLastWorld) {
                                                        isp--;
                                                        Preferences::lastWorldId = intStack[isp];
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getLastWorld) {
                                                        intStack[isp++] = Preferences::lastWorldId;
                                                        continue;
                                                    }
                                                    if (opcode == 6506) {
                                                        isp--;
                                                        int1 = intStack[isp];
                                                        jvm::Ref<World> selectedWorld = getWorld(int1);
                                                        if (selectedWorld == nullptr) {
                                                            intStack[isp++] = -1;
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                            intStack[isp++] = 0;
                                                            stringStack[ssp++] = EMPTY_STRING;
                                                            intStack[isp++] = 0;
                                                        } else {
                                                            intStack[isp++] = selectedWorld->flags;
                                                            stringStack[ssp++] = selectedWorld->activity;
                                                            jvm::Ref<WorldInfo> selectedWorldInfo = selectedWorld->getWorldInfo();
                                                            intStack[isp++] = selectedWorldInfo->flag;
                                                            stringStack[ssp++] = selectedWorldInfo->name;
                                                            intStack[isp++] = selectedWorld->players;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::sortWorldList) {
                                                        isp -= 4;
                                                        int2 = intStack[isp + 2];
                                                        int1 = intStack[isp];
                                                        found = intStack[isp + 3] == 1;
                                                        boolValue = intStack[isp + 1] == 1;
                                                        WorldList::sortWorldList(int2, boolValue, int1, found);
                                                        continue;
                                                    }
                                                } else if (opcode < 6700) {
                                                    if (opcode == 6600) {
                                                        isp--;
                                                        Preferences::keyboardCameraEnabled = intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                    if (opcode == 6601) {
                                                        intStack[isp++] = Preferences::keyboardCameraEnabled ? 1 : 0;
                                                        continue;
                                                    }
                                                }
                                            }
                                        } else if (opcode == ScriptRunner::Cs2Opcodes::getStructParam) {
                                            isp -= 2;
                                            int1 = intStack[isp];
                                            int3 = intStack[isp + 1];
                                            paramType = ParamTypeList::get(int3);
                                            if (paramType->isString()) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq122 = stringStack; int seq123 = ssp++; return seq122[seq123] = StructTypeList::get(int1)->getParam(paramType->defaultString, int3); }();
                                            } else {
                                                [&]() -> int { jvm::JArray<int> seq124 = intStack; int seq125 = isp++; return seq124[seq125] = StructTypeList::get(int1)->getParam(int3, paramType->defaultInt); }();
                                            }
                                            continue;
                                        }
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::getLocParam) {
                                        isp -= 2;
                                        int3 = intStack[isp + 1];
                                        int1 = intStack[isp];
                                        paramType = ParamTypeList::get(int3);
                                        if (paramType->isString()) {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq126 = stringStack; int seq127 = ssp++; return seq126[seq127] = LocTypeList::get(int1)->getParam(paramType->defaultString, int3); }();
                                        } else {
                                            [&]() -> int { jvm::JArray<int> seq128 = intStack; int seq129 = isp++; return seq128[seq129] = LocTypeList::get(int1)->getParam(paramType->defaultInt, int3); }();
                                        }
                                        continue;
                                    }
                                } else {
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatInt) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        isp--;
                                        int3 = intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq130 = stringStack; int seq131 = ssp++; return seq130[seq131] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{string, JagString::parseInt(int3)}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatString) {
                                        ssp -= 2;
                                        str1 = stringStack[ssp + 1];
                                        string = stringStack[ssp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq132 = stringStack; int seq133 = ssp++; return seq132[seq133] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{string, str1}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatSignedInt) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        isp--;
                                        int3 = intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq134 = stringStack; int seq135 = ssp++; return seq134[seq135] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{string, JagString::parseIntTrue(int3)}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::toLowerStr) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq136 = stringStack; int seq137 = ssp++; return seq136[seq137] = string->toLowerCase(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::timeToStr) {
                                        isp--;
                                        int1 = intStack[isp];
                                        int64_t millis = (int64_t)int1 * INT64_C(86400000) + INT64_C(1014768000000);
                                        aCalendar2->setTime(jvm::jnew<jext::java_util_Date>(millis));
                                        argIndex = aCalendar2->get(jext::java_util_Calendar::DATE);
                                        c = aCalendar2->get(jext::java_util_Calendar::MONTH);
                                        j = aCalendar2->get(jext::java_util_Calendar::YEAR);
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq138 = stringStack; int seq139 = ssp++; return seq138[seq139] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::parseInt(argIndex), DASH, DateUtil::SCRIPT_MONTHS[c], DASH, JagString::parseInt(j)}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::strForGender) {
                                        ssp -= 2;
                                        str1 = stringStack[ssp + 1];
                                        string = stringStack[ssp];
                                        if (PlayerList::self->appearance != nullptr && PlayerList::self->appearance->gender) {
                                            stringStack[ssp++] = str1;
                                            continue;
                                        }
                                        stringStack[ssp++] = string;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::parseInt) {
                                        isp--;
                                        int1 = intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq140 = stringStack; int seq141 = ssp++; return seq140[seq141] = JagString::parseInt(int1); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::compare) {
                                        ssp -= 2;
                                        [&]() -> int { jvm::JArray<int> seq142 = intStack; int seq143 = isp++; return seq142[seq143] = stringStack[ssp]->compare(stringStack[ssp + 1]); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLineCount) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        isp -= 2;
                                        int2 = intStack[isp + 1];
                                        int3 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq144 = intStack; int seq145 = isp++; return seq144[seq145] = FontMetricsList::get(int2)->getParagraphLineCount(string, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getMaxLineWidth) {
                                        isp -= 2;
                                        ssp--;
                                        string = stringStack[ssp];
                                        int2 = intStack[isp + 1];
                                        int3 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq146 = intStack; int seq147 = isp++; return seq146[seq147] = FontMetricsList::get(int2)->getMaxLineWidth(string, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::chooseString) {
                                        ssp -= 2;
                                        string = stringStack[ssp];
                                        str1 = stringStack[ssp + 1];
                                        isp--;
                                        if (intStack[isp] == 1) {
                                            stringStack[ssp++] = string;
                                        } else {
                                            stringStack[ssp++] = str1;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::escape) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq148 = stringStack; int seq149 = ssp++; return seq148[seq149] = Font::escape(string); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatChar) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        isp--;
                                        int3 = intStack[isp];
                                        if (int3 == -1) {
                                            throw jvm::RuntimeException(jvm::String("null char"));
                                        }
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq150 = stringStack; int seq151 = ssp++; return seq150[seq151] = string->concatChar(int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isValidChar) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = CharUtils::isValidChar(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isAlphaNumeric) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = CharUtils::isLetterOrDigit(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isLetter) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = CharUtils::isLetter(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isDigit) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = CharUtils::isDigit(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::length) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        if (string == nullptr) {
                                            intStack[isp++] = 0;
                                        } else {
                                            [&]() -> int { jvm::JArray<int> seq152 = intStack; int seq153 = isp++; return seq152[seq153] = string->length(); }();
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::substr) {
                                        isp -= 2;
                                        ssp--;
                                        string = stringStack[ssp];
                                        int3 = intStack[isp];
                                        int2 = intStack[isp + 1];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq154 = stringStack; int seq155 = ssp++; return seq154[seq155] = string->substring(int2, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::removeTags) {
                                        ssp--;
                                        string = stringStack[ssp];
                                        str1 = JagString::allocate(string->length());
                                        bool inTag = false;
                                        for (argIndex = 0; argIndex < string->length(); argIndex++) {
                                            c = string->charAt(argIndex);
                                            if (c == 60) {
                                                inTag = true;
                                            } else if (c == 62) {
                                                inTag = false;
                                            } else if (!inTag) {
                                                str1->append(c);
                                            }
                                        }
                                        str1->compact();
                                        stringStack[ssp++] = str1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::indexOfChar) {
                                        isp -= 2;
                                        ssp--;
                                        string = stringStack[ssp];
                                        int3 = intStack[isp];
                                        int2 = intStack[isp + 1];
                                        [&]() -> int { jvm::JArray<int> seq156 = intStack; int seq157 = isp++; return seq156[seq157] = string->indexOf(int3, int2); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::indexOfStr) {
                                        ssp -= 2;
                                        string = stringStack[ssp];
                                        str1 = stringStack[ssp + 1];
                                        isp--;
                                        int2 = intStack[isp];
                                        [&]() -> int { jvm::JArray<int> seq158 = intStack; int seq159 = isp++; return seq158[seq159] = string->indexOf(str1, int2); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::toLower) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = CharUtils::toLowerCase(int1);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::toUpper) {
                                        isp--;
                                        int1 = intStack[isp];
                                        intStack[isp++] = CharUtils::toUpperCase(int1);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::formatNumber) {
                                        isp--;
                                        boolResult = intStack[isp] != 0;
                                        isp--;
                                        int3 = intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq160 = stringStack; int seq161 = ssp++; return seq160[seq161] = StringUtils::formatNumber(client::language, boolResult, 0, (int64_t)int3); }();
                                        continue;
                                    }
                                }
                            }
                        } else {
                            if (opcode < 2000) {
                                component = useActiveComponent1 ? staticActiveComponent1 : staticActiveComponent2;
                            } else {
                                isp--;
                                component = InterfaceList::getComponent(intStack[isp]);
                                opcode -= 1000;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setPosition) {
                                isp -= 4;
                                component->baseX = intStack[isp];
                                component->baseY = intStack[isp + 1];
                                int2 = intStack[isp + 3];
                                if (int2 < 0) {
                                    int2 = 0;
                                } else if (int2 > 5) {
                                    int2 = 5;
                                }
                                int3 = intStack[isp + 2];
                                if (int3 < 0) {
                                    int3 = 0;
                                } else if (int3 > 5) {
                                    int3 = 5;
                                }
                                component->xMode = (int8_t)int2;
                                component->yMode = (int8_t)int3;
                                InterfaceList::redraw(component);
                                InterfaceList::update(component);
                                if (component->createdComponentId == -1) {
                                    DelayedStateChange::setComponentPositionClient(component->id);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setSize) {
                                isp -= 4;
                                component->baseWidth = intStack[isp];
                                component->baseHeight = intStack[isp + 1];
                                component->modelViewportWidth = 0;
                                component->modelViewportHeight = 0;
                                int3 = intStack[isp + 2];
                                int2 = intStack[isp + 3];
                                if (int2 < 0) {
                                    int2 = 0;
                                } else if (int2 > 4) {
                                    int2 = 4;
                                }
                                component->dynamicHeightValue = (int8_t)int2;
                                if (int3 < 0) {
                                    int3 = 0;
                                } else if (int3 > 4) {
                                    int3 = 4;
                                }
                                component->dynamicWidthValue = (int8_t)int3;
                                InterfaceList::redraw(component);
                                InterfaceList::update(component);
                                if (component->type == 0) {
                                    InterfaceList::layoutComponent(component, false);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setHidden) {
                                isp--;
                                boolValue = intStack[isp] == 1;
                                if (boolValue != component->hidden) {
                                    component->hidden = boolValue;
                                    InterfaceList::redraw(component);
                                }
                                if (component->createdComponentId == -1) {
                                    DelayedStateChange::setComponentHiddenClient(component->id);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setAspect) {
                                isp -= 2;
                                component->aspectWidth = intStack[isp];
                                component->aspectHeight = intStack[isp + 1];
                                InterfaceList::redraw(component);
                                InterfaceList::update(component);
                                if (component->type == 0) {
                                    InterfaceList::layoutComponent(component, false);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setNoClickThrough) {
                                isp--;
                                component->noClickThrough = intStack[isp] == 1;
                                continue;
                            }
                        }
                    }
                }
                throw jvm::IllegalStateException();
            }
            nextOp_continue1:;
        }
    } catch (const jvm::Exception& ex) {
        if (script->name == nullptr) {
            if (client::modeWhere != 0) {
                Chat::add(EMPTY_STRING, 0, CS_ERROR);
            }
            TracingException::report(jvm::String("CS2 - scr:") + jvm::str(script->key) + jvm::String(" op:") + jvm::str(op), ex);
        } else {
            jvm::Ref<JagString> str = JagString::allocate(30);
            str->appendString(ERROR_IN)->appendString(script->name);
            for (cycles = fp - 1; cycles >= 0; cycles--) {
                str->appendString(ERROR_VIA)->appendString(callStack[cycles]->script->name);
            }
            if (op == 40) {
                cycles = intOperands[pc];
                [&]() -> jvm::Ref<JagString> { jvm::Ref<JagString> seq162 = str->appendString(ERROR_NONEXISTENT_GOSUB); return seq162->appendString(JagString::parseInt(cycles)); }();
            }
            if (client::modeWhere != 0) {
                Chat::add(EMPTY_STRING, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{CLIENTSCRIPT_ERROR, script->name}));
            }
            TracingException::report(jvm::String("CS2 - scr:") + jvm::str(script->key) + jvm::String(" op:") + jvm::str(op) + jvm::newStringLatin1(str->toByteArray()), ex);
        }
    }
}

void ScriptRunner::run(jvm::Ref<HookRequest> request) {
    run(200000, request);
}

// static initializers, in Java's textual order
void ScriptRunner::clinit() {
    stringStack = jvm::JArray<jvm::Ref<JagString> >(1000);
    intStack = jvm::JArray<int>(1000);
    EMPTY_STRING = JagString::parse(jvm::String(""));
    DOUBLE_COLON = JagString::parse(jvm::String("::"));
    EVENT_OPBASE = JagString::parse(jvm::String("event_opbase"));
    ERROR_VIA = JagString::parse(jvm::String("(U0a )2 via: "));
    IMG0 = JagString::parse(jvm::String("<img=0>"));
    CLIENTSCRIPT_ERROR = JagString::parse(jvm::String("Clientscript error in: "));
    IMG1 = JagString::parse(jvm::String("<img=1>"));
    aCalendar2 = jext::java_util_Calendar::getInstance();
    CS_ERROR = JagString::parse(jvm::String("Clientscript error )2 check log for details"));
    callStack = jvm::JArray<jvm::Ref<GoSubFrame> >(50);
    globalArrayLengths = jvm::JArray<int>(5);
    globalArrays = jvm::newArray2D<int>(5, 5000);
    ERROR_IN = JagString::parse(jvm::String("(U0a )2 in: "));
    SPACE = JagString::parse(jvm::String(" "));
    SLASH = JagString::parse(jvm::String(")4"));
    WWW = JagString::parse(jvm::String("www"));
    WWW_QA = JagString::parse(jvm::String("www)2wtqa"));
    PARAM_SETTINGS = JagString::parse(jvm::String(")4p="));
    HTTP_PREFIX = JagString::parse(jvm::String("http:)4)4"));
    DOMAIN_LANG = JagString::parse(jvm::String(")3runescape)3com)4l="));
    PARAM_AFFILIATE = JagString::parse(jvm::String(")4a="));
    tileEntityCounts = jvm::newArray2D<int>(104, 104);
    DASH = JagString::parse(jvm::String(")2"));
    SHOWING_VIDEO_AD = JagString::parse(jvm::String("showingVideoAd"));
    ERROR_NONEXISTENT_GOSUB = JagString::parse(jvm::String("(U0a )2 non)2existant gosub script)2num: "));
    BR_TAG = JagString::parse(jvm::String("<br>"));
    roofGroupMinX = jvm::JArray<int>(8);
    roofGroupMaxX = jvm::JArray<int>(8);
    roofGroupMinZ = jvm::JArray<int>(8);
    roofGroupMaxZ = jvm::JArray<int>(8);
    roofGroupMaxHeight = jvm::JArray<int>(8);
}

// ---- ScriptRunner.Cs2Opcodes -----------------------------------------------

constexpr int ScriptRunner::Cs2Opcodes::setPosition;
constexpr int ScriptRunner::Cs2Opcodes::setSize;
constexpr int ScriptRunner::Cs2Opcodes::setHidden;
constexpr int ScriptRunner::Cs2Opcodes::setAspect;
constexpr int ScriptRunner::Cs2Opcodes::setNoClickThrough;
constexpr int ScriptRunner::Cs2Opcodes::setScrollPos;
constexpr int ScriptRunner::Cs2Opcodes::setTrans;
constexpr int ScriptRunner::Cs2Opcodes::setLineWid;
constexpr int ScriptRunner::Cs2Opcodes::setSprite;
constexpr int ScriptRunner::Cs2Opcodes::set2DAngle;
constexpr int ScriptRunner::Cs2Opcodes::setSpriteTiling;
constexpr int ScriptRunner::Cs2Opcodes::setModel;
constexpr int ScriptRunner::Cs2Opcodes::set3DRotation;
constexpr int ScriptRunner::Cs2Opcodes::setAnimation;
constexpr int ScriptRunner::Cs2Opcodes::setModelOrthog;
constexpr int ScriptRunner::Cs2Opcodes::setText;
constexpr int ScriptRunner::Cs2Opcodes::setFont;
constexpr int ScriptRunner::Cs2Opcodes::setTextAlignment;
constexpr int ScriptRunner::Cs2Opcodes::setTextAntiMacro;
constexpr int ScriptRunner::Cs2Opcodes::setOutlineThickness;
constexpr int ScriptRunner::Cs2Opcodes::setShadowColor;
constexpr int ScriptRunner::Cs2Opcodes::setVFlip;
constexpr int ScriptRunner::Cs2Opcodes::setHFlip;
constexpr int ScriptRunner::Cs2Opcodes::setScrollMax;
constexpr int ScriptRunner::Cs2Opcodes::setAlpha;
constexpr int ScriptRunner::Cs2Opcodes::set3DViewDistance;
constexpr int ScriptRunner::Cs2Opcodes::setItem;
constexpr int ScriptRunner::Cs2Opcodes::setNpcHead;
constexpr int ScriptRunner::Cs2Opcodes::setPlayerHead;
constexpr int ScriptRunner::Cs2Opcodes::setPlayerFull;
constexpr int ScriptRunner::Cs2Opcodes::setItemNoNum;
constexpr int ScriptRunner::Cs2Opcodes::getX;
constexpr int ScriptRunner::Cs2Opcodes::getY;
constexpr int ScriptRunner::Cs2Opcodes::getWidth;
constexpr int ScriptRunner::Cs2Opcodes::getHeight;
constexpr int ScriptRunner::Cs2Opcodes::getHidden;
constexpr int ScriptRunner::Cs2Opcodes::getLayer;
constexpr int ScriptRunner::Cs2Opcodes::addPercent;
constexpr int ScriptRunner::Cs2Opcodes::flagBit;
constexpr int ScriptRunner::Cs2Opcodes::unflagBit;
constexpr int ScriptRunner::Cs2Opcodes::isBitFlagged;
constexpr int ScriptRunner::Cs2Opcodes::mod;
constexpr int ScriptRunner::Cs2Opcodes::pow;
constexpr int ScriptRunner::Cs2Opcodes::root;
constexpr int ScriptRunner::Cs2Opcodes::bitAnd;
constexpr int ScriptRunner::Cs2Opcodes::bitOr;
constexpr int ScriptRunner::Cs2Opcodes::min_;
constexpr int ScriptRunner::Cs2Opcodes::max_;
constexpr int ScriptRunner::Cs2Opcodes::multiplyDivide;
constexpr int ScriptRunner::Cs2Opcodes::concatInt;
constexpr int ScriptRunner::Cs2Opcodes::concatString;
constexpr int ScriptRunner::Cs2Opcodes::concatSignedInt;
constexpr int ScriptRunner::Cs2Opcodes::toLowerStr;
constexpr int ScriptRunner::Cs2Opcodes::timeToStr;
constexpr int ScriptRunner::Cs2Opcodes::strForGender;
constexpr int ScriptRunner::Cs2Opcodes::parseInt;
constexpr int ScriptRunner::Cs2Opcodes::compare;
constexpr int ScriptRunner::Cs2Opcodes::getLineCount;
constexpr int ScriptRunner::Cs2Opcodes::getMaxLineWidth;
constexpr int ScriptRunner::Cs2Opcodes::chooseString;
constexpr int ScriptRunner::Cs2Opcodes::escape;
constexpr int ScriptRunner::Cs2Opcodes::concatChar;
constexpr int ScriptRunner::Cs2Opcodes::isValidChar;
constexpr int ScriptRunner::Cs2Opcodes::isAlphaNumeric;
constexpr int ScriptRunner::Cs2Opcodes::isLetter;
constexpr int ScriptRunner::Cs2Opcodes::isDigit;
constexpr int ScriptRunner::Cs2Opcodes::length;
constexpr int ScriptRunner::Cs2Opcodes::substr;
constexpr int ScriptRunner::Cs2Opcodes::removeTags;
constexpr int ScriptRunner::Cs2Opcodes::indexOfChar;
constexpr int ScriptRunner::Cs2Opcodes::indexOfStr;
constexpr int ScriptRunner::Cs2Opcodes::toLower;
constexpr int ScriptRunner::Cs2Opcodes::toUpper;
constexpr int ScriptRunner::Cs2Opcodes::formatNumber;
constexpr int ScriptRunner::Cs2Opcodes::itemIsMembers;
constexpr int ScriptRunner::Cs2Opcodes::itemAttribute;
constexpr int ScriptRunner::Cs2Opcodes::searchItem;
constexpr int ScriptRunner::Cs2Opcodes::getLocParam;
constexpr int ScriptRunner::Cs2Opcodes::getStructParam;
constexpr int ScriptRunner::Cs2Opcodes::getPublicChatSetting;
constexpr int ScriptRunner::Cs2Opcodes::setChatSettings;
constexpr int ScriptRunner::Cs2Opcodes::getPrivateChatSetting;
constexpr int ScriptRunner::Cs2Opcodes::canShowVideoAd;
constexpr int ScriptRunner::Cs2Opcodes::isShowingVideoAd;
constexpr int ScriptRunner::Cs2Opcodes::getFirstWorldData;
constexpr int ScriptRunner::Cs2Opcodes::getNextWorldData;
constexpr int ScriptRunner::Cs2Opcodes::setWorldHost;
constexpr int ScriptRunner::Cs2Opcodes::setLastWorld;
constexpr int ScriptRunner::Cs2Opcodes::getLastWorld;
constexpr int ScriptRunner::Cs2Opcodes::sortWorldList;
constexpr int ScriptRunner::Cs2Opcodes::setChild;
constexpr int ScriptRunner::Cs2Opcodes::setChild2;
constexpr int ScriptRunner::Cs2Opcodes::setBaseIdkit;
constexpr int ScriptRunner::Cs2Opcodes::setBaseColor;
constexpr int ScriptRunner::Cs2Opcodes::setFemale;
constexpr int ScriptRunner::Cs2Opcodes::setRGB;
constexpr int ScriptRunner::Cs2Opcodes::setFilled;
constexpr int ScriptRunner::Cs2Opcodes::setContextMenuOption;
constexpr int ScriptRunner::Cs2Opcodes::setDraggable;
constexpr int ScriptRunner::Cs2Opcodes::setDragRenderBehaviour;
constexpr int ScriptRunner::Cs2Opcodes::setDragDeadZone;
constexpr int ScriptRunner::Cs2Opcodes::setDragDeadTime;
constexpr int ScriptRunner::Cs2Opcodes::setOptionBase;
constexpr int ScriptRunner::Cs2Opcodes::setTargetVerb;
constexpr int ScriptRunner::Cs2Opcodes::hookMousePress;
constexpr int ScriptRunner::Cs2Opcodes::hookDraggedOver;
constexpr int ScriptRunner::Cs2Opcodes::hookMouseRelease;
constexpr int ScriptRunner::Cs2Opcodes::hookMouseEnter;
constexpr int ScriptRunner::Cs2Opcodes::hookMouseExit;
constexpr int ScriptRunner::Cs2Opcodes::hookDragStart;
constexpr int ScriptRunner::Cs2Opcodes::hookUseWith;
constexpr int ScriptRunner::Cs2Opcodes::hookVARP;
constexpr int ScriptRunner::Cs2Opcodes::hookFrame;
constexpr int ScriptRunner::Cs2Opcodes::hookOptionClick;
constexpr int ScriptRunner::Cs2Opcodes::hookDragRelease;
constexpr int ScriptRunner::Cs2Opcodes::hookDrag;
constexpr int ScriptRunner::Cs2Opcodes::hookMouseHover;
constexpr int ScriptRunner::Cs2Opcodes::hookContainer;
constexpr int ScriptRunner::Cs2Opcodes::hookSkill;
constexpr int ScriptRunner::Cs2Opcodes::hookOnUse;
constexpr int ScriptRunner::Cs2Opcodes::hookScroll;
constexpr int ScriptRunner::Cs2Opcodes::hookMsg;
constexpr int ScriptRunner::Cs2Opcodes::hookKey;
constexpr int ScriptRunner::Cs2Opcodes::hookFriendList;
constexpr int ScriptRunner::Cs2Opcodes::hookClanList;
constexpr int ScriptRunner::Cs2Opcodes::hookMiscData;
constexpr int ScriptRunner::Cs2Opcodes::hookDialogAbort;
constexpr int ScriptRunner::Cs2Opcodes::hookWidgetsOpenClose;
constexpr int ScriptRunner::Cs2Opcodes::hookGEUpdate;
constexpr int ScriptRunner::Cs2Opcodes::hookMinimapUnlock;
constexpr int ScriptRunner::Cs2Opcodes::hookResize;
constexpr int ScriptRunner::Cs2Opcodes::hookVARC;
constexpr int ScriptRunner::Cs2Opcodes::hookSTRING;
constexpr int ScriptRunner::Cs2Opcodes::getScrollX;
constexpr int ScriptRunner::Cs2Opcodes::getScrollY;
constexpr int ScriptRunner::Cs2Opcodes::getText;
constexpr int ScriptRunner::Cs2Opcodes::getScrollMaxH;
constexpr int ScriptRunner::Cs2Opcodes::getScrollMaxV;
constexpr int ScriptRunner::Cs2Opcodes::get3DDistance;
constexpr int ScriptRunner::Cs2Opcodes::getRotateX;
constexpr int ScriptRunner::Cs2Opcodes::getRotateZ;
constexpr int ScriptRunner::Cs2Opcodes::getRotateY;
constexpr int ScriptRunner::Cs2Opcodes::getAlpha;
constexpr int ScriptRunner::Cs2Opcodes::getModelXOffset;
constexpr int ScriptRunner::Cs2Opcodes::getModelYOffset;
constexpr int ScriptRunner::Cs2Opcodes::getSpriteId;
constexpr int ScriptRunner::Cs2Opcodes::getItemId;
constexpr int ScriptRunner::Cs2Opcodes::getItemAmt;
constexpr int ScriptRunner::Cs2Opcodes::getChildId;
constexpr int ScriptRunner::Cs2Opcodes::getTargetMask;
constexpr int ScriptRunner::Cs2Opcodes::getOption;
constexpr int ScriptRunner::Cs2Opcodes::getOptionBase;
constexpr int ScriptRunner::Cs2Opcodes::getX2;
constexpr int ScriptRunner::Cs2Opcodes::getY2;
constexpr int ScriptRunner::Cs2Opcodes::getWidth2;
constexpr int ScriptRunner::Cs2Opcodes::getHeight2;
constexpr int ScriptRunner::Cs2Opcodes::isHidden2;
constexpr int ScriptRunner::Cs2Opcodes::getLayer2;
constexpr int ScriptRunner::Cs2Opcodes::getScrollX2;
constexpr int ScriptRunner::Cs2Opcodes::getScrollY2;
constexpr int ScriptRunner::Cs2Opcodes::getText2;
constexpr int ScriptRunner::Cs2Opcodes::getScrollMaxH2;
constexpr int ScriptRunner::Cs2Opcodes::getScrollMaxV2;
constexpr int ScriptRunner::Cs2Opcodes::get3DDistance2;
constexpr int ScriptRunner::Cs2Opcodes::getRotateX2;
constexpr int ScriptRunner::Cs2Opcodes::getRotateZ2;
constexpr int ScriptRunner::Cs2Opcodes::getRotateY2;
constexpr int ScriptRunner::Cs2Opcodes::getAlpha2;
constexpr int ScriptRunner::Cs2Opcodes::getModelXOffset2;
constexpr int ScriptRunner::Cs2Opcodes::getModelYOffset2;
constexpr int ScriptRunner::Cs2Opcodes::getSpriteId2;
constexpr int ScriptRunner::Cs2Opcodes::getItemId2;
constexpr int ScriptRunner::Cs2Opcodes::getItemAmt2;
constexpr int ScriptRunner::Cs2Opcodes::hasChild;
constexpr int ScriptRunner::Cs2Opcodes::nextChild;
constexpr int ScriptRunner::Cs2Opcodes::hasChildModal;
constexpr int ScriptRunner::Cs2Opcodes::hasChildOverlay;
constexpr int ScriptRunner::Cs2Opcodes::getTargetMask2;
constexpr int ScriptRunner::Cs2Opcodes::getOption2;
constexpr int ScriptRunner::Cs2Opcodes::getOptionBase2;
constexpr int ScriptRunner::Cs2Opcodes::msg;
constexpr int ScriptRunner::Cs2Opcodes::animateSelf;
constexpr int ScriptRunner::Cs2Opcodes::sendIntegerInput;
constexpr int ScriptRunner::Cs2Opcodes::sendNameInput;
constexpr int ScriptRunner::Cs2Opcodes::sendStringInput;
constexpr int ScriptRunner::Cs2Opcodes::clickPlayerOption;
constexpr int ScriptRunner::Cs2Opcodes::playSoundEffect;
constexpr int ScriptRunner::Cs2Opcodes::playMusic;
constexpr int ScriptRunner::Cs2Opcodes::playMusicEffect;
constexpr int ScriptRunner::Cs2Opcodes::getClientCycle;
constexpr int ScriptRunner::Cs2Opcodes::getItemIdInSlot;
constexpr int ScriptRunner::Cs2Opcodes::getItemAmtInSlot;
constexpr int ScriptRunner::Cs2Opcodes::getItemAmtInContainer;
constexpr int ScriptRunner::Cs2Opcodes::getItemContainerLength;
constexpr int ScriptRunner::Cs2Opcodes::getSkillCurrentLvl;
constexpr int ScriptRunner::Cs2Opcodes::getSkillActualLvl;
constexpr int ScriptRunner::Cs2Opcodes::getSkillXp;
constexpr int ScriptRunner::Cs2Opcodes::getMyLocation;
constexpr int ScriptRunner::Cs2Opcodes::x;
constexpr int ScriptRunner::Cs2Opcodes::z;
constexpr int ScriptRunner::Cs2Opcodes::y;
constexpr int ScriptRunner::Cs2Opcodes::isMember;
constexpr int ScriptRunner::Cs2Opcodes::getItemIdInInpsectingSlot;
constexpr int ScriptRunner::Cs2Opcodes::getItemAmtInInspectingSlot;
constexpr int ScriptRunner::Cs2Opcodes::getItemAmtInInspectingContainer;
constexpr int ScriptRunner::Cs2Opcodes::getClientRights;
constexpr int ScriptRunner::Cs2Opcodes::getSystemUpdateTimer;
constexpr int ScriptRunner::Cs2Opcodes::getWorldId;
constexpr int ScriptRunner::Cs2Opcodes::getRunEnergy;
constexpr int ScriptRunner::Cs2Opcodes::getPlayerWeight;
constexpr int ScriptRunner::Cs2Opcodes::hasMoreThen5Blackmarks;
constexpr int ScriptRunner::Cs2Opcodes::getBlackmarks;
constexpr int ScriptRunner::Cs2Opcodes::isSiteSettingsMembers;
constexpr int ScriptRunner::Cs2Opcodes::getMyCombat;
constexpr int ScriptRunner::Cs2Opcodes::IsFemale;
constexpr int ScriptRunner::Cs2Opcodes::mapQuickchat;
constexpr int ScriptRunner::Cs2Opcodes::getContainerFreeSlots;
constexpr int ScriptRunner::Cs2Opcodes::getContainerIntAttrCountIgnoreStacks;
constexpr int ScriptRunner::Cs2Opcodes::getContainerIntAttrCount;
constexpr int ScriptRunner::Cs2Opcodes::getLoginTypeRelatedMethod3333;
constexpr int ScriptRunner::Cs2Opcodes::getLanguage;
constexpr int ScriptRunner::Cs2Opcodes::moveCoord;
constexpr int ScriptRunner::Cs2Opcodes::getAffid;
constexpr int ScriptRunner::Cs2Opcodes::datamap;
constexpr int ScriptRunner::Cs2Opcodes::datamap2;
constexpr int ScriptRunner::Cs2Opcodes::datamapContainsValue;
constexpr int ScriptRunner::Cs2Opcodes::datamapContainsValue2;
constexpr int ScriptRunner::Cs2Opcodes::datamapSize;
constexpr int ScriptRunner::Cs2Opcodes::getFriendCount;
constexpr int ScriptRunner::Cs2Opcodes::getFriendName;
constexpr int ScriptRunner::Cs2Opcodes::getFriendWorld;
constexpr int ScriptRunner::Cs2Opcodes::getFriendRank;
constexpr int ScriptRunner::Cs2Opcodes::isFriend;
constexpr int ScriptRunner::Cs2Opcodes::getFriendWorldName;
constexpr int ScriptRunner::Cs2Opcodes::clanChatDisplayName;
constexpr int ScriptRunner::Cs2Opcodes::clanGetChatCount;
constexpr int ScriptRunner::Cs2Opcodes::clanChatUsername;
constexpr int ScriptRunner::Cs2Opcodes::clanChatUserWorld;
constexpr int ScriptRunner::Cs2Opcodes::clanChatUserRank;
constexpr int ScriptRunner::Cs2Opcodes::getIgnoreCount;
constexpr int ScriptRunner::Cs2Opcodes::getIgnoreName;
constexpr int ScriptRunner::Cs2Opcodes::getGEIsSelling;
constexpr int ScriptRunner::Cs2Opcodes::getGEItem;
constexpr int ScriptRunner::Cs2Opcodes::getGEItemPrice;
constexpr int ScriptRunner::Cs2Opcodes::getGEItemAmt;
constexpr int ScriptRunner::Cs2Opcodes::getGEItemAmtTransfered;
constexpr int ScriptRunner::Cs2Opcodes::getGECashTransfered;
constexpr int ScriptRunner::Cs2Opcodes::getGENotStarted;
constexpr int ScriptRunner::Cs2Opcodes::getGEIsStatus2;
constexpr int ScriptRunner::Cs2Opcodes::getGEIsDone;
constexpr int ScriptRunner::Cs2Opcodes::getGEIsStatus1;
constexpr int ScriptRunner::Cs2Opcodes::add;
constexpr int ScriptRunner::Cs2Opcodes::subtract;
constexpr int ScriptRunner::Cs2Opcodes::multiply;
constexpr int ScriptRunner::Cs2Opcodes::divide;
constexpr int ScriptRunner::Cs2Opcodes::rndExcl;
constexpr int ScriptRunner::Cs2Opcodes::rnd;
constexpr int ScriptRunner::Cs2Opcodes::getItemName;
constexpr int ScriptRunner::Cs2Opcodes::getItemGroundOption;
constexpr int ScriptRunner::Cs2Opcodes::getItemOption;
constexpr int ScriptRunner::Cs2Opcodes::getItemValue;
constexpr int ScriptRunner::Cs2Opcodes::itemIsStackable;
constexpr int ScriptRunner::Cs2Opcodes::getNotedItem;
constexpr int ScriptRunner::Cs2Opcodes::getRealItem;
constexpr int ScriptRunner::Cs2Opcodes::nextSearchResult;
constexpr int ScriptRunner::Cs2Opcodes::getNpcAttribute;
constexpr int ScriptRunner::Cs2Opcodes::getTradeSetting;
constexpr int ScriptRunner::Cs2Opcodes::isHoldingAlt;
constexpr int ScriptRunner::Cs2Opcodes::isHoldingCtrl;
constexpr int ScriptRunner::Cs2Opcodes::isHoldingShift;
constexpr int ScriptRunner::Cs2Opcodes::setWorldmapZoom;
constexpr int ScriptRunner::Cs2Opcodes::getWorldmapZoom;
constexpr int ScriptRunner::Cs2Opcodes::loadDungeonmap;
constexpr int ScriptRunner::Cs2Opcodes::getDungeonmap;
constexpr int ScriptRunner::Cs2Opcodes::getDungeonMapName;
constexpr int ScriptRunner::Cs2Opcodes::getDungeonmapCenter;
constexpr int ScriptRunner::Cs2Opcodes::setPositionInMap;
constexpr int ScriptRunner::Cs2Opcodes::dungeonmapContains;
constexpr int ScriptRunner::Cs2Opcodes::getMapDefaultZoom;
constexpr int ScriptRunner::Cs2Opcodes::getDisplayMode;
constexpr int ScriptRunner::Cs2Opcodes::getLastIp5419;
constexpr int ScriptRunner::Cs2Opcodes::cameraMoveTo;
constexpr int ScriptRunner::Cs2Opcodes::cameraPointAt;
constexpr int ScriptRunner::Cs2Opcodes::cameraUnlock;
constexpr int ScriptRunner::Cs2Opcodes::cameraGetVrot;
constexpr int ScriptRunner::Cs2Opcodes::cameraGetHrot;
constexpr int ScriptRunner::Cs2Opcodes::directlogin;
constexpr int ScriptRunner::Cs2Opcodes::sendRequestAccount;
constexpr int ScriptRunner::Cs2Opcodes::sendCreateAccount;
constexpr int ScriptRunner::Cs2Opcodes::getGameloginRc;
constexpr int ScriptRunner::Cs2Opcodes::getWorldswitchTimer;
constexpr int ScriptRunner::Cs2Opcodes::getAccountCreateRC;
constexpr int ScriptRunner::Cs2Opcodes::getDetailedRC;
constexpr int ScriptRunner::Cs2Opcodes::getMinute;
constexpr int ScriptRunner::Cs2Opcodes::getCurrentDaysSinceLaunch;
constexpr int ScriptRunner::Cs2Opcodes::getDaysSinceLaunch;
constexpr int ScriptRunner::Cs2Opcodes::getYear;
constexpr int ScriptRunner::Cs2Opcodes::isLeapYear;
constexpr int ScriptRunner::Cs2Opcodes::setNoOptions;
constexpr int ScriptRunner::Cs2Opcodes::sendCloseWidgetPacket;
constexpr int ScriptRunner::Cs2Opcodes::skipLoginstage10;
constexpr int ScriptRunner::Cs2Opcodes::resetRCs;
constexpr int ScriptRunner::Cs2Opcodes::resetAccountCreateRC;

ScriptRunner::Cs2Opcodes::Cs2Opcodes() {
}

ScriptRunner::Cs2Opcodes::~Cs2Opcodes() {
}

} // namespace rt4
