// rt4/ScriptRunner.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- ScriptRunner ----------------------------------------------------------

jvm::JArray<jvm::Ref<JagString> > ScriptRunner::stringStack;
jvm::JArray<jint> ScriptRunner::intStack;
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
jvm::JArray<jint> ScriptRunner::globalArrayLengths;
jvm::JArray<jvm::JArray<jint> > ScriptRunner::globalArrays;
jvm::Ref<JagString> ScriptRunner::ERROR_IN;
jvm::Ref<JagString> ScriptRunner::SPACE;
jvm::Ref<JagString> ScriptRunner::SLASH;
jvm::Ref<JagString> ScriptRunner::WWW;
jvm::Ref<JagString> ScriptRunner::WWW_QA;
jvm::Ref<JagString> ScriptRunner::PARAM_SETTINGS;
jvm::Ref<JagString> ScriptRunner::HTTP_PREFIX;
jvm::Ref<JagString> ScriptRunner::DOMAIN_LANG;
jvm::Ref<JagString> ScriptRunner::PARAM_AFFILIATE;
jvm::JArray<jvm::JArray<jint> > ScriptRunner::tileEntityCounts;
jvm::Ref<JagString> ScriptRunner::DASH;
jvm::Ref<JagString> ScriptRunner::SHOWING_VIDEO_AD;
jvm::Ref<JagString> ScriptRunner::ERROR_NONEXISTENT_GOSUB;
jvm::Ref<JagString> ScriptRunner::BR_TAG;
jvm::Ref<QuickChatPhrase> ScriptRunner::activePhrase;
jvm::Ref<Component> ScriptRunner::staticActiveComponent1;
jvm::Ref<Component> ScriptRunner::staticActiveComponent2;
jvm::JArray<jvm::Ref<JagString> > ScriptRunner::stringLocals;
jvm::JArray<jint> ScriptRunner::intLocals;
jint ScriptRunner::fp = 0;
jshort ScriptRunner::nearZoom = (jshort)256;
jshort ScriptRunner::farZoom = (jshort)205;
jshort ScriptRunner::minZoom = (jshort)1;
jshort ScriptRunner::maxZoom = (jshort)32767;
jint ScriptRunner::viewportWidth = 0;
jint ScriptRunner::viewportHeight = 0;
jint ScriptRunner::viewportTop = 0;
jint ScriptRunner::viewportLeft = 0;
jint ScriptRunner::viewportZoom = 0;
jshort ScriptRunner::maxFov = (jshort)32767;
jshort ScriptRunner::minFov = (jshort)1;
jint ScriptRunner::renderCycle = 0;
jboolean ScriptRunner::loadingScene = true;
jint ScriptRunner::scriptCursorId = -1;
jboolean ScriptRunner::neverRemoveRoofs = false;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > ScriptRunner::roofVisibility;
jshort ScriptRunner::minViewDistance = (jshort)256;
jboolean ScriptRunner::glSceneNeedsRender = false;
jvm::JArray<jint> ScriptRunner::roofGroupMinX;
jvm::JArray<jint> ScriptRunner::roofGroupMaxX;
jvm::JArray<jint> ScriptRunner::roofGroupMinZ;
jvm::JArray<jint> ScriptRunner::roofGroupMaxZ;
jvm::JArray<jint> ScriptRunner::roofGroupMaxHeight;
jvm::Ref<JagString> ScriptRunner::url;
jint ScriptRunner::screenY = -1;
jshort ScriptRunner::maxViewDistance = (jshort)320;
jint ScriptRunner::screenX = -1;
jint ScriptRunner::interfaceMouseY;
jint ScriptRunner::interfaceMouseX;

ScriptRunner::ScriptRunner() {
}

ScriptRunner::~ScriptRunner() {
}

// client!ja.a (IIIIIZ)V
void ScriptRunner::calculateViewportBounds(jint width, jint top, jint height, jint left, jboolean fillBackground) {
    if (width < 1) {
        width = 1;
    }
    if (height < 1) {
        height = 1;
    }
    if (GlRenderer::enabled) {
        jint heightDelta = height - 334;
        if (heightDelta < 0) {
            heightDelta = 0;
        } else if (heightDelta > 100) {
            heightDelta = 100;
        }
        jint zoom = heightDelta * (ScriptRunner::farZoom - ScriptRunner::nearZoom) / 100 + ScriptRunner::nearZoom;
        if (ScriptRunner::minZoom > zoom) {
            zoom = (jint)ScriptRunner::minZoom;
        } else if (ScriptRunner::maxZoom < zoom) {
            zoom = (jint)ScriptRunner::maxZoom;
        }
        jint fov = jvm::idiv(zoom * height * 512, (width * 334));
        jint adjustedDim = 0;
        jint padding = 0;
        jshort fovLimit = 0;
        if (fov < ScriptRunner::minFov) {
            fovLimit = ScriptRunner::minFov;
            zoom = jvm::idiv(width * 334 * fovLimit, (height * 512));
            if (ScriptRunner::maxZoom < zoom) {
                zoom = (jint)ScriptRunner::maxZoom;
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
        } else if (ScriptRunner::maxFov < fov) {
            fovLimit = ScriptRunner::maxFov;
            zoom = jvm::idiv(fovLimit * width * 334, (height * 512));
            if (ScriptRunner::minZoom > zoom) {
                zoom = (jint)ScriptRunner::minZoom;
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
        ScriptRunner::viewportZoom = zoom * height / 334;
    }
    ScriptRunner::viewportWidth = (jint)(jshort)width;
    ScriptRunner::viewportHeight = (jint)(jshort)height;
    ScriptRunner::viewportTop = top;
    ScriptRunner::viewportLeft = left;
}

// client!ui.a (IIZIII)V
void ScriptRunner::renderGameScene(jint height, jboolean minimapOnly, jint left, jint width, jint top) {
    ScriptRunner::renderCycle++;
    ScriptRunner::clearTileEntityCounts();
    if (!minimapOnly) {
        ScriptRunner::addPlayersToScene(true);
        ScriptRunner::addNpcsToScene(true);
        ScriptRunner::addPlayersToScene(false);
    }
    ScriptRunner::addNpcsToScene(false);
    if (!minimapOnly) {
        ScriptRunner::updateSceneProjectiles();
    }
    ScriptRunner::updateSceneSpotAnims();
    if (GlRenderer::enabled) {
        ScriptRunner::calculateViewportBounds(width, top, height, left, true);
        left = ScriptRunner::viewportLeft;
        top = ScriptRunner::viewportTop;
        width = ScriptRunner::viewportWidth;
        height = ScriptRunner::viewportHeight;
    }
    jint savedRenderX = 0;
    jint savedRenderZ = 0;
    if (Camera::cameraType == 1) {
        savedRenderZ = (Camera::yawDrift + jvm::d2i(Camera::yawTarget)) & 0x7FF;
        savedRenderX = jvm::d2i(Camera::pitchTarget);
        if (savedRenderX < Camera::maxPitchDistance / 256) {
            savedRenderX = Camera::maxPitchDistance / 256;
        }
        if (Camera::customCameraActive[4] && Camera::cameraAmplitude[4] + 128 > savedRenderX) {
            savedRenderX = Camera::cameraAmplitude[4] + 128;
        }
        Camera::calculateRenderPosition(Camera::cameraX, height, SceneGraph::getTileHeight(Player::plane, PlayerList::self->xFine, PlayerList::self->yFine) - 50, Camera::ZOOM - -(savedRenderX * 3), savedRenderZ, Camera::cameraY, savedRenderX);
    }
    savedRenderZ = Camera::renderZ;
    savedRenderX = Camera::renderX;
    jint savedRenderY = Camera::renderY;
    jint savedCameraPitch = Camera::cameraPitch;
    jint savedCameraYaw = Camera::cameraYaw;
    jint i = 0;
    jint shakeOffset = 0;
    for (i = 0; i < 5; i++) {
        if (Camera::customCameraActive[i]) {
            shakeOffset = jvm::d2i(((jdouble)(-Camera::cameraJitter[i]) + (jdouble)(Camera::cameraJitter[i] * 2 + 1) * jvm::mathRandom() + std::sin((jdouble)Protocol::cameraShakePhase[i] * ((jdouble)Camera::cameraFrequency[i] / 100.0)) * (jdouble)Camera::cameraAmplitude[i]));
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
    ScriptRunner::updateRoofVisibilityGroups();
    if (GlRenderer::enabled) {
        GlRaster::setClip(left, top, left + width, top - -height);
        jfloat pitchDegrees = (jfloat)Camera::cameraPitch * 0.17578125f;
        jfloat yawDegrees = (jfloat)Camera::cameraYaw * 0.17578125f;
        if (Camera::cameraType == 3) {
            pitchDegrees = Camera::pitchRadians * 360.0f / 6.2831855f;
            yawDegrees = Camera::yawRadians * 360.0f / 6.2831855f;
        }
        GlRenderer::setupPerspectiveView(left, top, width, height, width / 2 + left, top - -(height / 2), pitchDegrees, yawDegrees, ScriptRunner::viewportZoom, ScriptRunner::viewportZoom);
    } else {
        SoftwareRaster::setClip(left, top, width + left, height + top);
        Rasteriser::prepare();
    }
    if (Cs1ScriptRunner::isMenuOpen || (ScriptRunner::interfaceMouseX < left) || (ScriptRunner::interfaceMouseX >= width + left) || (top > ScriptRunner::interfaceMouseY) || (height + top <= ScriptRunner::interfaceMouseY)) {
        RawModel::allowInput = false;
        MiniMenu::pickResultCount = 0;
    } else {
        RawModel::allowInput = true;
        MiniMenu::pickResultCount = 0;
        shakeOffset = Rasteriser::screenUpperX;
        jint screenLowerY = Rasteriser::screenLowerY;
        i = Rasteriser::screenLowerX;
        GlModel::pickScreenX = i + jvm::idiv((shakeOffset - i) * (-left + ScriptRunner::interfaceMouseX), width);
        jint screenUpperY = Rasteriser::screenUpperY;
        RawModel::pickScreenY = jvm::idiv((screenUpperY - screenLowerY) * (ScriptRunner::interfaceMouseY - top), height) + screenLowerY;
    }
    client::audioLoop();
    jbyte roofCycle = ScriptRunner::getRoofRemovalMode() == 2 ? (jbyte)ScriptRunner::renderCycle : (jbyte)1;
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
        SceneGraph::setPlainTile(Camera::renderX, Camera::renderZ, Camera::renderY, Camera::cameraPitch, Camera::cameraYaw, ScriptRunner::roofVisibility, ScriptRunner::roofGroupMaxHeight, ScriptRunner::roofGroupMinX, ScriptRunner::roofGroupMaxX, ScriptRunner::roofGroupMaxZ, ScriptRunner::roofGroupMinZ, Player::plane + 1, roofCycle, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
        ScriptRunner::glSceneNeedsRender = true;
        LightingManager::resetActiveLights();
        MaterialManager::setCameraTransform(0, 0, 0, 0, 0);
        // This port's own (off by default): the scene is done, what follows is drawn over it.
        GlRenderer::antiAliasViewport();
        client::audioLoop();
        ScriptRunner::clearSceneScenery();
        ScriptRunner::drawOverheads(top, width, left, ScriptRunner::viewportZoom, height, ScriptRunner::viewportZoom);
        MiniMap::renderHeadHints(width, left, height, ScriptRunner::viewportZoom, ScriptRunner::viewportZoom, top);
    } else {
        SoftwareRaster::fillRect(left, top, width, height, 0);
        SceneGraph::setPlainTile(Camera::renderX, Camera::renderZ, Camera::renderY, Camera::cameraPitch, Camera::cameraYaw, ScriptRunner::roofVisibility, ScriptRunner::roofGroupMaxHeight, ScriptRunner::roofGroupMinX, ScriptRunner::roofGroupMaxX, ScriptRunner::roofGroupMaxZ, ScriptRunner::roofGroupMinZ, Player::plane + 1, roofCycle, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
        client::audioLoop();
        ScriptRunner::clearSceneScenery();
        ScriptRunner::drawOverheads(top, width, left, 256, height, 256);
        MiniMap::renderHeadHints(width, left, height, 256, 256, top);
    }
    (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->resetAnimatedTextures(Protocol::sceneDelta);
    Player::renderCross(width, top, height, left);
    Camera::cameraPitch = savedCameraPitch;
    Camera::renderY = savedRenderY;
    Camera::renderZ = savedRenderZ;
    Camera::renderX = savedRenderX;
    Camera::cameraYaw = savedCameraYaw;
    if (ScriptRunner::loadingScene && client::js5NetQueue->getUrgentRequestCount() == 0) {
        ScriptRunner::loadingScene = false;
    }
    if (ScriptRunner::loadingScene) {
        if (GlRenderer::enabled) {
            GlRaster::fillRect(left, top, width, height, 0);
        } else {
            SoftwareRaster::fillRect(left, top, width, height, 0);
        }
        Fonts::drawTextOnScreen(false, LocalizedText::LOADING);
    }
    if (!minimapOnly && !ScriptRunner::loadingScene && PadControls::inWorld()) {  // not in Java
        PadTargets::scene(left, top, width, height);
    } else if (!minimapOnly && !ScriptRunner::loadingScene && !Cs1ScriptRunner::isMenuOpen && left <= ScriptRunner::interfaceMouseX && width + left > ScriptRunner::interfaceMouseX && top <= ScriptRunner::interfaceMouseY && height + top > ScriptRunner::interfaceMouseY) {
        MiniMenu::addEntries(top, width, height, left, ScriptRunner::interfaceMouseY, ScriptRunner::interfaceMouseX);
    }
}

// client!lc.a (IIIIIII)V
void ScriptRunner::drawOverheads(jint top, jint width, jint left, jint zoomH, jint height, jint zoomV) {
    OverheadChat::size = 0;
    jint entityIndex = 0;
    jint spriteHeight = 0;
    jint yOffset = 0;
    jint overheadHeight = 0;
    jint baseHeight = 0;
    jint posY = 0;
    jint fillWidth = 0;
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
            ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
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
            jint markerIndex = 0;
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
                    ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, overheadHeight, width >> 1);
                    if (ScriptRunner::screenX > -1) {
                        Sprites::headiconPrayers[npcType->headicon]->render(left + ScriptRunner::screenX - 12, top + -30 - -ScriptRunner::screenY);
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
                        ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, posY, width >> 1);
                        if (ScriptRunner::screenX > -1) {
                            Sprites::headhints[npcMarker->arrowSpriteId]->render(left + ScriptRunner::screenX - 12, ScriptRunner::screenY + -28 + top);
                        }
                    }
                }
            } else {
                yOffset = 30;
                jvm::Ref<Player> player = jvm::jcast<Player>(entity);
                if ((player->skullHeadIcon != -1) || (player->prayerHeadIcon != -1)) {
                    ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
                    if (ScriptRunner::screenX > -1) {
                        if (player->skullHeadIcon != -1) {
                            Sprites::headiconPks[player->skullHeadIcon]->render(ScriptRunner::screenX + left - 12, top + -30 + ScriptRunner::screenY);
                            yOffset += 25;
                        }
                        if (player->prayerHeadIcon != -1) {
                            Sprites::headiconPrayers[player->prayerHeadIcon]->render(left + ScriptRunner::screenX - 12, top - (-ScriptRunner::screenY + yOffset));
                            yOffset += 25;
                        }
                    }
                }
                if (entityIndex >= 0) {
                    jvm::JArray<jvm::Ref<MapMarker> > playerHintMarkers = MiniMap::hintMapMarkers;
                    for (markerIndex = 0; markerIndex < playerHintMarkers.length(); markerIndex++) {
                        jvm::Ref<MapMarker> playerMarker = playerHintMarkers[markerIndex];
                        if (playerMarker != nullptr && playerMarker->type == 10 && PlayerList::ids[entityIndex] == playerMarker->actorTargetId) {
                            ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
                            if (ScriptRunner::screenX > -1) {
                                Sprites::headhints[playerMarker->arrowSpriteId]->render(left + ScriptRunner::screenX - 12, top + (ScriptRunner::screenY - yOffset));
                            }
                        }
                    }
                }
            }
            if (entity->chatMessage != nullptr && ((entityIndex >= PlayerList::size) || (Chat::publicFilter == 0) || (Chat::publicFilter == 3) || (Chat::publicFilter == 1 && FriendsList::contains((jvm::jcast<Player>(entity))->username)))) {
                ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight(), width >> 1);
                if (ScriptRunner::screenX > -1 && OverheadChat::size < OverheadChat::CAPACITY) {
                    OverheadChat::textHalfWidths[OverheadChat::size] = Fonts::b12Full->getStringWidth(entity->chatMessage) / 2;
                    OverheadChat::textHeights[OverheadChat::size] = Fonts::b12Full->lineHeight;
                    OverheadChat::screenX[OverheadChat::size] = ScriptRunner::screenX;
                    OverheadChat::screenY[OverheadChat::size] = ScriptRunner::screenY;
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
                    jvm::JArray<jvm::Ref<Sprite> > customBarSprites = jvm::JArray<jvm::Ref<Sprite> >::fromObject(HitBarList::hitBars->get((jlong)npc->type->hitBarId));
                    if (customBarSprites == nullptr) {
                        customBarSprites = SpriteLoader::loadAlphaSprites(npc->type->hitBarId, client::js5Archive8);
                        if (customBarSprites != nullptr) {
                            HitBarList::hitBars->put(customBarSprites.toObject(), (jlong)npc->type->hitBarId);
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
                ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, emptyBarSprite->height + baseHeight + 10, width >> 1);
                if (ScriptRunner::screenX > -1) {
                    markerIndex = ScriptRunner::screenX + left - (emptyBarSprite->width >> 1);
                    posY = ScriptRunner::screenY + top - 3;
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
                    ScriptRunner::setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, overheadHeight, width >> 1);
                    if (ScriptRunner::screenX > -1) {
                        if (yOffset == 1) {
                            ScriptRunner::screenY -= 20;
                        }
                        if (yOffset == 2) {
                            ScriptRunner::screenY -= 10;
                            ScriptRunner::screenX -= 15;
                        }
                        if (yOffset == 3) {
                            ScriptRunner::screenY -= 10;
                            ScriptRunner::screenX += 15;
                        }
                        Sprites::hitmarks[entity->hitTypes[yOffset]]->render(left + ScriptRunner::screenX - 12, top + ScriptRunner::screenY - 12);
                        Fonts::p11Full->renderCenter(JagString::parseInt(entity->hitDamages[yOffset]), ScriptRunner::screenX + left - 1, ScriptRunner::screenY + 3 + top, 16777215, 0);
                    }
                }
            }
        }
    }
    for (entityIndex = 0; entityIndex < OverheadChat::size; entityIndex++) {
        yOffset = OverheadChat::screenY[entityIndex];
        jint chatScreenX = OverheadChat::screenX[entityIndex];
        baseHeight = OverheadChat::textHeights[entityIndex];
        overheadHeight = OverheadChat::textHalfWidths[entityIndex];
        jboolean hasOverlap = true;
        while (hasOverlap) {
            hasOverlap = false;
            for (posY = 0; posY < entityIndex; posY++) {
                if (OverheadChat::screenY[posY] - OverheadChat::textHeights[posY] < yOffset + 2 && yOffset - baseHeight < OverheadChat::screenY[posY] - -2 && chatScreenX - overheadHeight < OverheadChat::screenX[posY] + OverheadChat::textHalfWidths[posY] && OverheadChat::screenX[posY] - OverheadChat::textHalfWidths[posY] < overheadHeight + chatScreenX && OverheadChat::screenY[posY] - OverheadChat::textHeights[posY] < yOffset) {
                    yOffset = OverheadChat::screenY[posY] - OverheadChat::textHeights[posY];
                    hasOverlap = true;
                }
            }
        }
        ScriptRunner::screenX = OverheadChat::screenX[entityIndex];
        ScriptRunner::screenY = OverheadChat::screenY[entityIndex] = yOffset;
        jvm::Ref<JagString> chatMessage = OverheadChat::messages[entityIndex];
        if (VarpDomain::chatEffectsDisabled == 0) {
            fillWidth = 16776960;
            if (OverheadChat::colors[entityIndex] < 6) {
                fillWidth = OverheadChat::COLORS[OverheadChat::colors[entityIndex]];
            }
            if (OverheadChat::colors[entityIndex] == 6) {
                fillWidth = ScriptRunner::renderCycle % 20 >= 10 ? 16776960 : 16711680;
            }
            if (OverheadChat::colors[entityIndex] == 7) {
                fillWidth = ScriptRunner::renderCycle % 20 < 10 ? 255 : 65535;
            }
            if (OverheadChat::colors[entityIndex] == 8) {
                fillWidth = ScriptRunner::renderCycle % 20 >= 10 ? 8454016 : 45056;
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
                Fonts::b12Full->renderCenter(chatMessage, ScriptRunner::screenX + left, top + ScriptRunner::screenY, fillWidth, 0);
            }
            if (OverheadChat::effects[entityIndex] == 1) {
                Fonts::b12Full->renderWave(chatMessage, left + ScriptRunner::screenX, ScriptRunner::screenY + top, fillWidth, ScriptRunner::renderCycle);
            }
            if (OverheadChat::effects[entityIndex] == 2) {
                Fonts::b12Full->renderWave2(chatMessage, left + ScriptRunner::screenX, top - -ScriptRunner::screenY, fillWidth, ScriptRunner::renderCycle);
            }
            if (OverheadChat::effects[entityIndex] == 3) {
                Fonts::b12Full->renderShake(chatMessage, left + ScriptRunner::screenX, ScriptRunner::screenY + top, fillWidth, ScriptRunner::renderCycle, 150 - OverheadChat::loops[entityIndex]);
            }
            if (OverheadChat::effects[entityIndex] == 4) {
                spriteHeight = (150 - OverheadChat::loops[entityIndex]) * (Fonts::b12Full->getStringWidth(chatMessage) + 100) / 150;
                if (GlRenderer::enabled) {
                    GlRaster::setClipRegion(ScriptRunner::screenX + left - 50, top, ScriptRunner::screenX + left + 50, height + top);
                } else {
                    SoftwareRaster::shrinkClip(left + ScriptRunner::screenX - 50, top, ScriptRunner::screenX + left + 50, height + top);
                }
                Fonts::b12Full->renderLeft(chatMessage, left + ScriptRunner::screenX + 50 - spriteHeight, top + ScriptRunner::screenY, fillWidth, 0);
                if (GlRenderer::enabled) {
                    GlRaster::setClip(left, top, width + left, height + top);
                } else {
                    SoftwareRaster::setClip(left, top, left + width, top + height);
                }
            }
            if (OverheadChat::effects[entityIndex] == 5) {
                jint slideOffset = 0;
                spriteHeight = 150 - OverheadChat::loops[entityIndex];
                if (GlRenderer::enabled) {
                    GlRaster::setClipRegion(left, ScriptRunner::screenY + top - Fonts::b12Full->lineHeight - 1, width + left, top + ScriptRunner::screenY + 5);
                } else {
                    SoftwareRaster::shrinkClip(left, ScriptRunner::screenY + top - Fonts::b12Full->lineHeight - 1, left + width, ScriptRunner::screenY + top + 5);
                }
                if (spriteHeight < 25) {
                    slideOffset = spriteHeight - 25;
                } else if (spriteHeight > 125) {
                    slideOffset = spriteHeight - 125;
                }
                Fonts::b12Full->renderCenter(chatMessage, ScriptRunner::screenX + left, slideOffset + top + ScriptRunner::screenY, fillWidth, 0);
                if (GlRenderer::enabled) {
                    GlRaster::setClip(left, top, left + width, top + height);
                } else {
                    SoftwareRaster::setClip(left, top, left + width, top + height);
                }
            }
        } else {
            Fonts::b12Full->renderCenter(chatMessage, left + ScriptRunner::screenX, top + ScriptRunner::screenY, 16776960, 0);
        }
    }
}

// client!rb.a (I)V
void ScriptRunner::clearTileEntityCounts() {
    for (jint x = 0; x < 104; x++) {
        for (jint y = 0; y < 104; y++) {
            ScriptRunner::tileEntityCounts[x][y] = 0;
        }
    }
}

// client!cn.b (ZI)V
void ScriptRunner::addPlayersToScene(jboolean selfOnly) {
    jint count = PlayerList::size;
    if (LoginManager::mapFlagX == PlayerList::self->xFine >> 7 && PlayerList::self->yFine >> 7 == LoginManager::mapFlagY) {
        LoginManager::mapFlagX = 0;
    }
    if (selfOnly) {
        count = 1;
    }
    jint i = 0;
    jvm::Ref<Player> player;
    jint entitySize = 0;
    jint maxTileX = 0;
    jint maxTileY = 0;
    jint endTileX = 0;
    jint endTileY = 0;
    jint prevCount = 0;
    for (i = 0; i < count; i++) {
        if (selfOnly) {
            player = PlayerList::self;
        } else {
            player = PlayerList::players[PlayerList::ids[i]];
        }
        if (player != nullptr && player->isVisible()) {
            jint size = player->getSize();
            jint tileX = 0;
            if (size == 1) {
                if ((player->xFine & 0x7F) == 64 && (player->yFine & 0x7F) == 64) {
                    tileX = player->xFine >> 7;
                    entitySize = player->yFine >> 7;
                    if (tileX >= 0 && tileX < 104 && entitySize >= 0 && entitySize < 104) {
                        prevCount = ScriptRunner::tileEntityCounts[tileX][entitySize]++;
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
                        prevCount = ScriptRunner::tileEntityCounts[endTileX][endTileY]++;
                    }
                }
            }
        }
    }
    for (i = 0; i < count; i++) {
        {
            jlong sceneKey = 0;
            if (selfOnly) {
                player = PlayerList::self;
                sceneKey = INT64_C(8791798054912);
            } else {
                player = PlayerList::players[PlayerList::ids[i]];
                sceneKey = (jlong)PlayerList::ids[i] << 32;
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
                        if (ScriptRunner::tileEntityCounts[maxTileX][maxTileY] > 1) {
                            prevCount = ScriptRunner::tileEntityCounts[maxTileX][maxTileY]--;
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
                    jboolean allCrowded = true;
                    if (endTileY > 104) {
                        endTileY = 104;
                    }
                    jint tx = 0;
                    jint ty = 0;
                    for (tx = maxTileX; tx < endTileX; tx++) {
                        for (ty = maxTileY; ty < endTileY; ty++) {
                            if (ScriptRunner::tileEntityCounts[tx][ty] <= 1) {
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
                                prevCount = ScriptRunner::tileEntityCounts[tx][ty]--;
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
                    ScriptRunner::addAttachedEntityToScene(Player::plane, player->xFine, player->yFine, player->tileHeight, player, player->currentAngle, sceneKey, player->atachmentX0, player->attachmentY0, player->attachmentX1, player->attachmentY1);
                }
            }
        }
        nextPlayer_continue1:;
    }
}

// client!nk.c (IZ)V
void ScriptRunner::addNpcsToScene(jboolean topRenderPriority) {
    jint i = 0;
    jvm::Ref<Npc> npc;
    jint entitySize = 0;
    jint tileX = 0;
    jint tileY = 0;
    jint maxTileX = 0;
    jint maxTileY = 0;
    jint prevCount = 0;
    for (i = 0; i < NpcList::size; i++) {
        npc = NpcList::npcs[NpcList::ids[i]];
        if (npc != nullptr && npc->isVisible() && npc->type->toprenderpriority == topRenderPriority && npc->type->isMultiNpcValid()) {
            jint size = npc->getSize();
            jint minTileX = 0;
            if (size == 1) {
                if ((npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64) {
                    minTileX = npc->xFine >> 7;
                    entitySize = npc->yFine >> 7;
                    if (minTileX >= 0 && minTileX < 104 && entitySize >= 0 && entitySize < 104) {
                        prevCount = ScriptRunner::tileEntityCounts[minTileX][entitySize]++;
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
                        prevCount = ScriptRunner::tileEntityCounts[maxTileX][maxTileY]++;
                    }
                }
            }
        }
    }
    for (i = 0; i < NpcList::size; i++) {
        {
            npc = NpcList::npcs[NpcList::ids[i]];
            jlong sceneKey = ((jlong)NpcList::ids[i] << 32) | INT64_C(536870912);
            if (npc != nullptr && npc->isVisible() && npc->type->toprenderpriority == topRenderPriority && npc->type->isMultiNpcValid()) {
                entitySize = npc->getSize();
                if (entitySize == 1) {
                    if ((npc->xFine & 0x7F) == 64 && (npc->yFine & 0x7F) == 64) {
                        tileX = npc->xFine >> 7;
                        tileY = npc->yFine >> 7;
                        if ((tileX < 0) || (tileX >= 104) || (tileY < 0) || (tileY >= 104)) {
                            continue;
                        }
                        if (ScriptRunner::tileEntityCounts[tileX][tileY] > 1) {
                            prevCount = ScriptRunner::tileEntityCounts[tileX][tileY]--;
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
                    jboolean allCrowded = true;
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
                    jint tx = 0;
                    jint ty = 0;
                    for (tx = tileX; tx < maxTileX; tx++) {
                        for (ty = tileY; ty < maxTileY; ty++) {
                            if (ScriptRunner::tileEntityCounts[tx][ty] <= 1) {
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
                                prevCount = ScriptRunner::tileEntityCounts[tx][ty]--;
                            }
                            tx++;
                        }
                    }
                }
                if (!npc->type->interactive) {
                    sceneKey |= JLONG_MIN;
                }
                npc->tileHeight = SceneGraph::getTileHeight(Player::plane, npc->xFine, npc->yFine);
                SceneGraph::add(Player::plane, npc->xFine, npc->yFine, npc->tileHeight, entitySize * 64 + 60 - 64, npc, npc->currentAngle, sceneKey, npc->seqStretches);
            }
        }
        nextNpc_continue1:;
    }
}

// client!pk.i (I)V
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
                jint targetIndex = -projAnim->targetIndex - 1;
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

// client!u.a (Z)V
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

// client!wa.o (I)V
void ScriptRunner::updateRoofRemovalMode() {
    jint mode = ScriptRunner::getRoofRemovalMode();
    if (mode == 0) {
        ScriptRunner::roofVisibility = nullptr;
        ScriptRunner::allocateRoofVisibilityGroupArrays(0);
    } else if (mode == 1) {
        ScriptRunner::fillRoofVisibility((jbyte)0);
        ScriptRunner::allocateRoofVisibilityGroupArrays(512);
        ScriptRunner::buildAllRoofVisibilityGroups();
    } else {
        ScriptRunner::fillRoofVisibility((jbyte)((ScriptRunner::renderCycle - 4) & 0xFF));
        ScriptRunner::allocateRoofVisibilityGroupArrays(2);
    }
}

// client!tc.a (B)I
jint ScriptRunner::getRoofRemovalMode() {
    return ScriptRunner::getBaseRoofMode();
}

jint ScriptRunner::getBaseRoofMode() {
    if (ScriptRunner::neverRemoveRoofs) {
        return 0;
    } else if (SceneGraph::allLevelsAreVisible()) {
        return Preferences::removeRoofsSelectively ? 2 : 1;
    } else {
        return 1;
    }
}

jboolean ScriptRunner::canUseSelectiveRoofHiding() {
    return ScriptRunner::getBaseRoofMode() == 2;
}

// client!ok.a (IIB)Lclient!ce;
jvm::Ref<SecondaryLinkedList> ScriptRunner::findMapsAtCoordinate(jint displayX, jint displayY) {
    jvm::Ref<SecondaryLinkedList> result = jvm::jnew<SecondaryLinkedList>();
    for (jvm::Ref<Map> map = jvm::jcast<Map>(MapList::maps->head()); map != nullptr; map = jvm::jcast<Map>(MapList::maps->next())) {
        if (map->valid && map->containsDisplayCoordinate(displayY, displayX)) {
            result->addTail(map);
        }
    }
    return result;
}

// client!cn.a (BB)V
void ScriptRunner::fillRoofVisibility(jbyte value) {
    if (ScriptRunner::roofVisibility == nullptr) {
        ScriptRunner::roofVisibility = jvm::newArray3D<jbyte>(4, 104, 104);
    }
    for (jint plane = 0; plane < 4; plane++) {
        for (jint x = 0; x < 104; x++) {
            for (jint y = 0; y < 104; y++) {
                ScriptRunner::roofVisibility[plane][x][y] = value;
            }
        }
    }
}

// client!sm.a (II)V
void ScriptRunner::allocateRoofVisibilityGroupArrays(jint size) {
    ScriptRunner::roofGroupMinX = jvm::JArray<jint>(size);
    ScriptRunner::roofGroupMaxX = jvm::JArray<jint>(size);
    ScriptRunner::roofGroupMinZ = jvm::JArray<jint>(size);
    ScriptRunner::roofGroupMaxZ = jvm::JArray<jint>(size);
    ScriptRunner::roofGroupMaxHeight = jvm::JArray<jint>(size);
}

// client!ke.f (B)V
void ScriptRunner::buildAllRoofVisibilityGroups() {
    jint groupId = 0;
    for (jint x = 0; x < 104; x++) {
        for (jint y = 0; y < 104; y++) {
            if (ScriptRunner::floodFillRoofVisibilityGroup(true, x, y, SceneGraph::tiles, groupId)) {
                groupId++;
            }
            if (groupId >= 512) {
                return;
            }
        }
    }
}

// client!uj.a (BZII[[[Lclient!bj;I)Z
jboolean ScriptRunner::floodFillRoofVisibilityGroup(jboolean fillAll, jint startX, jint startY, jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, jint groupId) {
    return ScriptRunner::floodFillRoofVisibilityGroup(fillAll, startX, startY, tiles, groupId, Player::plane);
}

jboolean ScriptRunner::hideRoofAt(jint sceneX, jint sceneY, jint group, jint plane) {
    return ScriptRunner::floodFillRoofVisibilityGroup(false, sceneX, sceneY, SceneGraph::tiles, group, plane);
}

jboolean ScriptRunner::floodFillRoofVisibilityGroup(jboolean fillAll, jint startX, jint startY, jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, jint groupId, jint plane) {
    if ((plane < 0) || (plane >= 3)) {
        return false;
    }
    jbyte fillValue = fillAll ? (jbyte)1 : (jbyte)(ScriptRunner::renderCycle & 0xFF);
    if (fillValue == ScriptRunner::roofVisibility[plane][startX][startY]) {
        return false;
    } else if ((SceneGraph::renderFlags[plane][startX][startY] & 4) == 0) {
        return false;
    } else {
        (void)0;
        jint queueHead = 0;
        jbyte queueStart = (jbyte)0;
        PathFinder::queueX[0] = startX;
        jint queueTail = queueStart + 1;
        PathFinder::queueY[0] = startY;
        ScriptRunner::roofVisibility[plane][startX][startY] = fillValue;
        while (queueHead != queueTail) {
            jint wallFlag1 = (PathFinder::queueX[queueHead] >> 16) & 0xFF;
            jint wallFlag2 = (PathFinder::queueX[queueHead] >> 24) & 0xFF;
            jint tileX = PathFinder::queueX[queueHead] & 0xFFFF;
            jint wallFlag3 = (PathFinder::queueY[queueHead] >> 16) & 0xFF;
            jint tileY = PathFinder::queueY[queueHead] & 0xFFFF;
            queueHead = (queueHead + 1) & 0xFFF;
            jboolean isOutdoors = false;
            jboolean hasRoofAbove = false;
            if ((SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0) {
                isOutdoors = true;
            }
            jint upperPlane = 0;
            jint sceneryIndex = 0;
            for (upperPlane = plane + 1; upperPlane <= 3; upperPlane++) {
                {
                    if ((SceneGraph::renderFlags[upperPlane][tileX][tileY] & 0x8) == 0) {
                        jint collisionMask = 0;
                        jint locIdWithRotation = 0;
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
                                    collisionMask = (jint)((tiles[upperPlane][tileX][tileY]->scenery[sceneryIndex]->key >> 14) & INT64_C(63));
                                    if (collisionMask == 21) {
                                        collisionMask = 19;
                                    }
                                    jint locRotation = (jint)((tiles[upperPlane][tileX][tileY]->scenery[sceneryIndex]->key >> 20) & INT64_C(3));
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
                                        for (jint markY = sceneryObj->yMin; markY <= sceneryObj->yMax; markY++) {
                                            ScriptRunner::roofVisibility[upperPlane][locIdWithRotation][markY] = fillValue;
                                        }
                                    }
                                }
                            }
                        }
                        ScriptRunner::roofVisibility[upperPlane][tileX][tileY] = fillValue;
                    }
                }
                nextPlane_continue1:;
            }
            if (hasRoofAbove) {
                if (SceneGraph::tileHeights[plane + 1][tileX][tileY] > ScriptRunner::roofGroupMaxHeight[groupId]) {
                    ScriptRunner::roofGroupMaxHeight[groupId] = SceneGraph::tileHeights[plane + 1][tileX][tileY];
                }
                upperPlane = tileX << 7;
                if (upperPlane < ScriptRunner::roofGroupMinX[groupId]) {
                    ScriptRunner::roofGroupMinX[groupId] = upperPlane;
                } else if (ScriptRunner::roofGroupMaxX[groupId] < upperPlane) {
                    ScriptRunner::roofGroupMaxX[groupId] = upperPlane;
                }
                sceneryIndex = tileY << 7;
                if (ScriptRunner::roofGroupMinZ[groupId] > sceneryIndex) {
                    ScriptRunner::roofGroupMinZ[groupId] = sceneryIndex;
                } else if (ScriptRunner::roofGroupMaxZ[groupId] < sceneryIndex) {
                    ScriptRunner::roofGroupMaxZ[groupId] = sceneryIndex;
                }
                (void)0;
            }
            if (!isOutdoors) {
                if (tileX >= 1 && ScriptRunner::roofVisibility[plane][tileX - 1][tileY] != fillValue) {
                    PathFinder::queueX[queueTail] = (tileX - 1) | 0x120000 | -754974720;
                    PathFinder::queueY[queueTail] = tileY | 0x130000;
                    queueTail = (queueTail + 1) & 0xFFF;
                    ScriptRunner::roofVisibility[plane][tileX - 1][tileY] = fillValue;
                }
                tileY++;
                if (tileY < 104) {
                    if (tileX - 1 >= 0 && fillValue != ScriptRunner::roofVisibility[plane][tileX - 1][tileY] && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX - 1][tileY - 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = 0x52000000 | 0x120000 | (tileX - 1);
                        PathFinder::queueY[queueTail] = tileY | 0x130000;
                        ScriptRunner::roofVisibility[plane][tileX - 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                    if (fillValue != ScriptRunner::roofVisibility[plane][tileX][tileY]) {
                        PathFinder::queueX[queueTail] = tileX | 0x13000000 | 0x520000;
                        PathFinder::queueY[queueTail] = tileY | 0x530000;
                        queueTail = (queueTail + 1) & 0xFFF;
                        ScriptRunner::roofVisibility[plane][tileX][tileY] = fillValue;
                    }
                    if (tileX + 1 < 104 && ScriptRunner::roofVisibility[plane][tileX + 1][tileY] != fillValue && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX + 1][tileY - 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = -1845493760 | 0x520000 | (tileX + 1);
                        PathFinder::queueY[queueTail] = tileY | 0x530000;
                        ScriptRunner::roofVisibility[plane][tileX + 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                }
                tileY--;
                if (tileX + 1 < 104 && fillValue != ScriptRunner::roofVisibility[plane][tileX + 1][tileY]) {
                    PathFinder::queueX[queueTail] = (tileX + 1) | 0x920000 | 0x53000000;
                    PathFinder::queueY[queueTail] = tileY | 0x930000;
                    ScriptRunner::roofVisibility[plane][tileX + 1][tileY] = fillValue;
                    queueTail = (queueTail + 1) & 0xFFF;
                }
                tileY--;
                if (tileY >= 0) {
                    if (tileX - 1 >= 0 && ScriptRunner::roofVisibility[plane][tileX - 1][tileY] != fillValue && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX - 1][tileY + 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = (tileX - 1) | 0xD20000 | 0x12000000;
                        PathFinder::queueY[queueTail] = tileY | 0xD30000;
                        ScriptRunner::roofVisibility[plane][tileX - 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                    if (fillValue != ScriptRunner::roofVisibility[plane][tileX][tileY]) {
                        PathFinder::queueX[queueTail] = tileX | 0xD20000 | -1828716544;
                        PathFinder::queueY[queueTail] = tileY | 0xD30000;
                        queueTail = (queueTail + 1) & 0xFFF;
                        ScriptRunner::roofVisibility[plane][tileX][tileY] = fillValue;
                    }
                    if (tileX + 1 < 104 && ScriptRunner::roofVisibility[plane][tileX + 1][tileY] != fillValue && (SceneGraph::renderFlags[plane][tileX][tileY] & 4) == 0 && (SceneGraph::renderFlags[plane][tileX + 1][tileY + 1] & 4) == 0) {
                        PathFinder::queueX[queueTail] = (tileX + 1) | -771751936 | 0x920000;
                        PathFinder::queueY[queueTail] = tileY | 0x930000;
                        ScriptRunner::roofVisibility[plane][tileX + 1][tileY] = fillValue;
                        queueTail = (queueTail + 1) & 0xFFF;
                    }
                }
            }
        }
        if (ScriptRunner::roofGroupMaxHeight[groupId] != -1000000) {
            ScriptRunner::roofGroupMaxHeight[groupId] += 10;
            ScriptRunner::roofGroupMinX[groupId] -= 50;
            ScriptRunner::roofGroupMaxX[groupId] += 50;
            ScriptRunner::roofGroupMaxZ[groupId] += 50;
            ScriptRunner::roofGroupMinZ[groupId] -= 50;
        }
        return true;
    }
}

// client!nf.a (Lclient!na;BZ)V
void ScriptRunner::openUrl(jvm::Ref<JagString> targetUrl, jboolean newWindow) {
    // Java hands the URL to the page hosting the applet: AppletContext.showDocument (target "_top",
    // or "_blank" for a new window), or with GL and openWindowJavaScript first the page's "openjs"
    // function through BrowserControl. Every attempt catches its exceptions, and the application
    // has neither: GameShell.getAppletContext is null when the client has its own frame, and
    // BrowserControl has no page to call. Nothing happens, as in the Java application; there the
    // URL is opened by the SignLink's openUrl request (Protocol's URL_OPEN, script op 5421).
}

// client!og.a (BIILclient!fe;III)V
void ScriptRunner::setOverheadScreenCoordinateOffsets(jint halfHeight, jint zoomH, jvm::Ref<PathingEntity> entity, jint zoomV, jint overheadHeight, jint halfWidth) {
    ScriptRunner::projectToScreen(halfWidth, zoomH, entity->yFine, overheadHeight, halfHeight, entity->xFine, zoomV);
}

// client!q.a (IIIIIIBI)V
void ScriptRunner::projectToScreen(jint halfWidth, jint zoomH, jint yFine, jint projHeight, jint halfHeight, jint xFine, jint zoomV) {
    if ((xFine < 128) || (yFine < 128) || (xFine > 13056) || (yFine > 13056)) {
        ScriptRunner::screenY = -1;
        ScriptRunner::screenX = -1;
        return;
    }
    jint heightAboveTile = SceneGraph::getTileHeight(Player::plane, xFine, yFine) - projHeight;
    jint dy = yFine - Camera::renderY;
    jint dz = heightAboveTile - Camera::renderZ;
    jint dx = xFine - Camera::renderX;
    jint sinPitch = MathUtils::sin[Camera::cameraPitch];
    jint cosPitch = MathUtils::cos[Camera::cameraPitch];
    jint sinYaw = MathUtils::sin[Camera::cameraYaw];
    jint cosYaw = MathUtils::cos[Camera::cameraYaw];
    jint rotatedX = (dx * cosYaw + sinYaw * dy) >> 16;
    jint rotatedZ = (dy * cosYaw - sinYaw * dx) >> 16;
    jint screenDx = rotatedX;
    jint screenDy = (cosPitch * dz - rotatedZ * sinPitch) >> 16;
    jint depth = (rotatedZ * cosPitch + dz * sinPitch) >> 16;
    if (depth < 50) {
        ScriptRunner::screenY = -1;
        ScriptRunner::screenX = -1;
    } else if (GlRenderer::enabled) {
        jint scaledHalfWidth = (zoomH * 512) >> 8;
        ScriptRunner::screenX = jvm::idiv(scaledHalfWidth * screenDx, depth) + halfWidth;
        jint scaledHalfHeight = (zoomV * 512) >> 8;
        ScriptRunner::screenY = jvm::idiv(scaledHalfHeight * screenDy, depth) + halfHeight;
    } else {
        ScriptRunner::screenX = jvm::idiv((screenDx << 9), depth) + halfWidth;
        ScriptRunner::screenY = jvm::idiv((screenDy << 9), depth) + halfHeight;
    }
}

// client!ed.b (II)Lclient!ba;
jvm::Ref<World> ScriptRunner::getWorld(jint worldId) {
    return WorldList::loaded && worldId >= WorldList::minId && worldId <= WorldList::maxId ? WorldList::worlds[worldId - WorldList::minId] : jvm::Ref<World>();
}

// client!sc.a ()V
void ScriptRunner::clearSceneScenery() {
    for (jint i = 0; i < SceneGraph::sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = SceneGraph::scenery[i];
        SceneGraph::removeScenery(scenery);
        SceneGraph::scenery[i] = nullptr;
    }
    SceneGraph::sceneryLen = 0;
}

// client!be.a (Z)Lclient!na;
jvm::Ref<JagString> ScriptRunner::buildSettingsUrl() {
    jvm::Ref<JagString> domain = ScriptRunner::WWW;
    jvm::Ref<JagString> settingsParam = JagString::EMPTY;
    if (client::modeWhere != 0) {
        domain = ScriptRunner::WWW_QA;
    }
    if (client::settings != nullptr) {
        settingsParam = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{ScriptRunner::PARAM_SETTINGS, client::settings});
    }
    return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{ScriptRunner::HTTP_PREFIX, domain, ScriptRunner::DOMAIN_LANG, JagString::parseInt(client::language), ScriptRunner::PARAM_AFFILIATE, JagString::parseInt(client::affiliate), settingsParam, ScriptRunner::SLASH});
}

// client!ol.a (IIIILclient!th;IJIIII)Z
jboolean ScriptRunner::addAttachedEntityToScene(jint plane, jint xFine, jint yFine, jint tileHeight, jvm::Ref<Entity> entity, jint angle, jlong key, jint x0, jint y0, jint x1, jint y1) {
    return (entity == nullptr) || SceneGraph::addSceneryEntity(plane, x0, y0, x1 + 1 - x0, y1 - y0 + 1, xFine, yFine, tileHeight, entity, angle, true, key);
}

// client!vl.a (I)Z
jboolean ScriptRunner::isShowingVideoAd() {
    // Java: with client.objectTag, !(Boolean) SHOWING_VIDEO_AD.browserControlCall(applet). This
    // fork's BrowserControl.call returns null (it has no page to call), so unboxing it throws a
    // NullPointerException, which is caught: the answer is always true.
    return true;
}

// client!uh.f (I)V
void ScriptRunner::updateRoofVisibilityGroups() {
    (void)0;
    if (ScriptRunner::getRoofRemovalMode() != 2) {
        return;
    }
    (void)0;
    jboolean roofVisibilityActive = false;
    jbyte staleValue = (jbyte)((ScriptRunner::renderCycle - 4) & 0xFF);
    jint column = ScriptRunner::renderCycle % 104;
    jint i = 0;
    jint cameraTileY = 0;
    for (i = 0; i < 4; i++) {
        for (cameraTileY = 0; cameraTileY < 104; cameraTileY++) {
            ScriptRunner::roofVisibility[i][column][cameraTileY] = staleValue;
        }
    }
    if (Player::plane == 3) {
        return;
    }
    for (i = 0; i < ScriptRunner::roofGroupMaxHeight.length(); i++) {
        ScriptRunner::roofGroupMaxHeight[i] = -1000000;
        ScriptRunner::roofGroupMinX[i] = 1000000;
        ScriptRunner::roofGroupMaxX[i] = 0;
        ScriptRunner::roofGroupMinZ[i] = 1000000;
        ScriptRunner::roofGroupMaxZ[i] = 0;
    }
    if (Camera::cameraType != 1) {
        i = SceneGraph::getTileHeight(Player::plane, Camera::renderX, Camera::renderY);
        if (i - Camera::renderZ < 800 && (SceneGraph::renderFlags[Player::plane][Camera::renderX >> 7][Camera::renderY >> 7] & 4) != 0) {
            ScriptRunner::floodFillRoofVisibilityGroup(false, Camera::renderX >> 7, Camera::renderY >> 7, SceneGraph::tiles, 1);
        }
        return;
    }
    if ((SceneGraph::renderFlags[Player::plane][PlayerList::self->xFine >> 7][PlayerList::self->yFine >> 7] & 4) != 0) {
        ScriptRunner::floodFillRoofVisibilityGroup(false, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7, SceneGraph::tiles, 0);
    }
    if (roofVisibilityActive) {
        (void)0;
    }
    if (Camera::cameraPitch >= 310) {
        return;
    }
    jint playerTileY = PlayerList::self->yFine >> 7;
    cameraTileY = Camera::renderY >> 7;
    jint deltaY = 0;
    if (cameraTileY < playerTileY) {
        deltaY = playerTileY - cameraTileY;
    } else {
        deltaY = cameraTileY - playerTileY;
    }
    i = Camera::renderX >> 7;
    jint playerTileX = PlayerList::self->xFine >> 7;
    jint deltaX = 0;
    if (playerTileX > i) {
        deltaX = playerTileX - i;
    } else {
        deltaX = i - playerTileX;
    }
    jint stepFraction = 0;
    jint accumulator = 0;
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
                ScriptRunner::floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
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
                    ScriptRunner::floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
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
            ScriptRunner::floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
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
                ScriptRunner::floodFillRoofVisibilityGroup(false, i, cameraTileY, SceneGraph::tiles, 1);
                break;
            }
        }
    }
}

// client!lf.a (I)V
void ScriptRunner::refreshGameStateAfterSettingsChange() {
    if (client::gameState == 10 && GlRenderer::enabled) {
        client::setGameState(28);
    }
    if (client::gameState == 30) {
        client::setGameState(25);
    }
}

// client!sf.b (B)V
void ScriptRunner::layoutMiniMenu() {
    jint menuWidth = Fonts::b12Full->getStringWidth(LocalizedText::CHOOSE_OPTION);
    jint menuHeight = 0;
    jint menuX = 0;
    for (menuHeight = 0; menuHeight < MiniMenu::size; menuHeight++) {
        menuX = Fonts::b12Full->getStringWidth(MiniMenu::getOp(menuHeight));
        if (menuX > menuWidth) {
            menuWidth = menuX;
        }
    }
    menuHeight = MiniMenu::size * 15 + 21;
    jint menuY = ScriptRunner::interfaceMouseY;
    menuWidth += 8;
    menuX = ScriptRunner::interfaceMouseX - menuWidth / 2;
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
        if (ScriptRunner::interfaceMouseX == Mouse::lastHandledClickX && Mouse::lastHandledClickY == ScriptRunner::interfaceMouseY) {
            InterfaceList::menuHeight = MiniMenu::size * 15 + (InterfaceList::useStyledMenu ? 26 : 22);
            MiniMenu::clickProcessingState = 0;
            InterfaceList::menuY = menuY;
            InterfaceList::menuX = menuX;
            Cs1ScriptRunner::isMenuOpen = true;
            InterfaceList::menuWidth = menuWidth;
        }
    } else if (ScriptRunner::interfaceMouseX == Mouse::clickX && ScriptRunner::interfaceMouseY == Mouse::clickY) {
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

// client!gn.b (Z)V
void ScriptRunner::forceRedrawAllRectangles() {
    for (jint i = 0; i < 100; i++) {
        InterfaceList::rectangleDirty[i] = true;
    }
}

// client!h.a (BILclient!jl;)V
void ScriptRunner::run(jint maxCycles, jvm::Ref<HookRequest> request) {
    jvm::JArray<jvm::Ref<jvm::JObject> > arguments = request->arguments;
    jint sid = jvm::jcast<jvm::JInteger>(arguments[0])->value;
    jvm::Ref<ClientScript> script = ClientScriptList::get(sid);
    if (script == nullptr) {
        return;
    }
    ScriptRunner::fp = 0;
    jint ssp = 0;
    jint isp = 0;
    jint pc = -1;
    jvm::JArray<jint> intOperands = script->intOperands;
    jvm::JArray<jint> opcodes = script->opcodes;
    jbyte op = (jbyte)-1;
    jint cycles = 0;
    try {
        ScriptRunner::intLocals = jvm::JArray<jint>(script->intLocals);
        jint intLocalIndex = 0;
        ScriptRunner::stringLocals = jvm::JArray<jvm::Ref<JagString> >(script->stringLocals);
        jint stringLocalIndex = 0;
        jint id = 0;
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
                ScriptRunner::intLocals[intLocalIndex++] = id;
            } else if (jvm::instanceOf<JagString>(arguments[cycles])) {
                value = jvm::jcast<JagString>(arguments[cycles]);
                if (value->strEquals(ScriptRunner::EVENT_OPBASE)) {
                    value = request->opBase;
                }
                ScriptRunner::stringLocals[stringLocalIndex++] = value;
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
                jint opcode = opcodes[pc];
                jint int3 = 0;
                jint argIndex = 0;
                jint int1 = 0;
                jvm::Ref<JagString> string;
                if (opcode < 100) {
                    if (opcode == 0) {
                        ScriptRunner::intStack[isp++] = intOperands[pc];
                        continue;
                    }
                    if (opcode == 1) {
                        id = intOperands[pc];
                        ScriptRunner::intStack[isp++] = VarpDomain::activeVarps[id];
                        continue;
                    }
                    if (opcode == 2) {
                        id = intOperands[pc];
                        isp--;
                        VarpDomain::setVarp(id, ScriptRunner::intStack[isp]);
                        continue;
                    }
                    if (opcode == 3) {
                        ScriptRunner::stringStack[ssp++] = script->stringOperands[pc];
                        continue;
                    }
                    if (opcode == 6) {
                        pc += intOperands[pc];
                        continue;
                    }
                    if (opcode == 7) {
                        isp -= 2;
                        if (ScriptRunner::intStack[isp] != ScriptRunner::intStack[isp + 1]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 8) {
                        isp -= 2;
                        if (ScriptRunner::intStack[isp + 1] == ScriptRunner::intStack[isp]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 9) {
                        isp -= 2;
                        if (ScriptRunner::intStack[isp] < ScriptRunner::intStack[isp + 1]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 10) {
                        isp -= 2;
                        if (ScriptRunner::intStack[isp + 1] < ScriptRunner::intStack[isp]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 21) {
                        if (ScriptRunner::fp == 0) {
                            return;
                        }
                        jvm::Ref<GoSubFrame> frame = ScriptRunner::callStack[--ScriptRunner::fp];
                        script = frame->script;
                        ScriptRunner::intLocals = frame->intLocals;
                        opcodes = script->opcodes;
                        pc = frame->pc;
                        ScriptRunner::stringLocals = frame->stringLocals;
                        intOperands = script->intOperands;
                        continue;
                    }
                    if (opcode == 25) {
                        id = intOperands[pc];
                        [&]() -> jint { jvm::JArray<jint> seq1 = ScriptRunner::intStack; jint seq2 = isp++; return seq1[seq2] = VarpDomain::getVarbit(id); }();
                        continue;
                    }
                    if (opcode == 27) {
                        id = intOperands[pc];
                        isp--;
                        VarpDomain::setVarbitClient(id, ScriptRunner::intStack[isp]);
                        continue;
                    }
                    if (opcode == 31) {
                        isp -= 2;
                        if (ScriptRunner::intStack[isp + 1] >= ScriptRunner::intStack[isp]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 32) {
                        isp -= 2;
                        if (ScriptRunner::intStack[isp] >= ScriptRunner::intStack[isp + 1]) {
                            pc += intOperands[pc];
                        }
                        continue;
                    }
                    if (opcode == 33) {
                        ScriptRunner::intStack[isp++] = ScriptRunner::intLocals[intOperands[pc]];
                        continue;
                    }
                    jint local = 0;
                    if (opcode == 34) {
                        local = intOperands[pc];
                        isp--;
                        ScriptRunner::intLocals[local] = ScriptRunner::intStack[isp];
                        continue;
                    }
                    if (opcode == 35) {
                        ScriptRunner::stringStack[ssp++] = ScriptRunner::stringLocals[intOperands[pc]];
                        continue;
                    }
                    if (opcode == 36) {
                        local = intOperands[pc];
                        ssp--;
                        ScriptRunner::stringLocals[local] = ScriptRunner::stringStack[ssp];
                        continue;
                    }
                    if (opcode == 37) {
                        id = intOperands[pc];
                        ssp -= id;
                        string = JagString::concatenateRange(ssp, id, ScriptRunner::stringStack);
                        ScriptRunner::stringStack[ssp++] = string;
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
                        jvm::JArray<jint> gosubIntLocals = jvm::JArray<jint>(gosubScript->intLocals);
                        jvm::JArray<jvm::Ref<JagString> > gosubStringLocals = jvm::JArray<jvm::Ref<JagString> >(gosubScript->stringLocals);
                        for (argIndex = 0; argIndex < gosubScript->intArgs; argIndex++) {
                            gosubIntLocals[argIndex] = ScriptRunner::intStack[argIndex + isp - gosubScript->intArgs];
                        }
                        for (argIndex = 0; argIndex < gosubScript->stringArgs; argIndex++) {
                            gosubStringLocals[argIndex] = ScriptRunner::stringStack[argIndex + ssp - gosubScript->stringArgs];
                        }
                        isp -= gosubScript->intArgs;
                        ssp -= gosubScript->stringArgs;
                        jvm::Ref<GoSubFrame> gosubFrame = jvm::jnew<GoSubFrame>();
                        gosubFrame->stringLocals = ScriptRunner::stringLocals;
                        gosubFrame->intLocals = ScriptRunner::intLocals;
                        gosubFrame->pc = pc;
                        gosubFrame->script = script;
                        if (ScriptRunner::fp >= ScriptRunner::callStack.length()) {
                            throw jvm::RuntimeException();
                        }
                        script = gosubScript;
                        pc = -1;
                        ScriptRunner::callStack[ScriptRunner::fp++] = gosubFrame;
                        ScriptRunner::intLocals = gosubIntLocals;
                        intOperands = gosubScript->intOperands;
                        opcodes = gosubScript->opcodes;
                        ScriptRunner::stringLocals = gosubStringLocals;
                        continue;
                    }
                    if (opcode == 42) {
                        ScriptRunner::intStack[isp++] = VarcDomain::varcs[intOperands[pc]];
                        continue;
                    }
                    if (opcode == 43) {
                        id = intOperands[pc];
                        isp--;
                        VarcDomain::varcs[id] = ScriptRunner::intStack[isp];
                        DelayedStateChange::setVarpClient(id);
                        continue;
                    }
                    if (opcode == 44) {
                        id = intOperands[pc] >> 16;
                        isp--;
                        int3 = ScriptRunner::intStack[isp];
                        int1 = intOperands[pc] & 0xFFFF;
                        if (int3 >= 0 && int3 <= 5000) {
                            ScriptRunner::globalArrayLengths[id] = int3;
                            jbyte defaultValue = (jbyte)-1;
                            if (int1 == 105) {
                                defaultValue = (jbyte)0;
                            }
                            argIndex = 0;
                            while (true) {
                                if (int3 <= argIndex) {
                                    goto nextOp_continue1;
                                }
                                ScriptRunner::globalArrays[id][argIndex] = (jint)defaultValue;
                                argIndex++;
                            }
                        }
                        throw jvm::RuntimeException();
                    }
                    if (opcode == 45) {
                        id = intOperands[pc];
                        isp--;
                        int1 = ScriptRunner::intStack[isp];
                        if (int1 >= 0 && int1 < ScriptRunner::globalArrayLengths[id]) {
                            ScriptRunner::intStack[isp++] = ScriptRunner::globalArrays[id][int1];
                            continue;
                        }
                        throw jvm::RuntimeException();
                    }
                    if (opcode == 46) {
                        id = intOperands[pc];
                        isp -= 2;
                        int1 = ScriptRunner::intStack[isp];
                        if (int1 >= 0 && int1 < ScriptRunner::globalArrayLengths[id]) {
                            ScriptRunner::globalArrays[id][int1] = ScriptRunner::intStack[isp + 1];
                            continue;
                        }
                        throw jvm::RuntimeException();
                    }
                    if (opcode == 47) {
                        value = VarcDomain::varcstrs[intOperands[pc]];
                        if (value == nullptr) {
                            value = VarpDomain::NULL_STRING;
                        }
                        ScriptRunner::stringStack[ssp++] = value;
                        continue;
                    }
                    if (opcode == 48) {
                        id = intOperands[pc];
                        ssp--;
                        VarcDomain::varcstrs[id] = ScriptRunner::stringStack[ssp];
                        DelayedStateChange::setVarcStrClient(id);
                        continue;
                    }
                    if (opcode == 51) {
                        jvm::Ref<HashTable> switchTable = script->switchTables[intOperands[pc]];
                        isp--;
                        jvm::Ref<IntNode> switchEntry = jvm::jcast<IntNode>(switchTable->get((jlong)ScriptRunner::intStack[isp]));
                        if (switchEntry != nullptr) {
                            pc += switchEntry->value;
                        }
                        continue;
                    }
                }
                jboolean useActiveComponent1 = false;
                useActiveComponent1 = intOperands[pc] == 1;
                jvm::Ref<Component> component;
                jint int2 = 0;
                jvm::Ref<Component> parentComponent;
                jint j = 0;
                jvm::Ref<Component> targetComponent;
                if (opcode < 300) {
                    if (opcode == 100) {
                        isp -= 3;
                        int1 = ScriptRunner::intStack[isp];
                        int3 = ScriptRunner::intStack[isp + 1];
                        int2 = ScriptRunner::intStack[isp + 2];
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
                                ScriptRunner::staticActiveComponent1 = createdComponent;
                            } else {
                                ScriptRunner::staticActiveComponent2 = createdComponent;
                            }
                            InterfaceList::redraw(parentComponent);
                            continue;
                        }
                        throw jvm::RuntimeException();
                    }
                    jvm::Ref<Component> ownerComponent;
                    if (opcode == 101) {
                        component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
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
                        component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                        component->createdComponents = nullptr;
                        InterfaceList::redraw(component);
                        continue;
                    }
                    if (opcode == ScriptRunner::Cs2Opcodes::setChild) {
                        isp -= 2;
                        int1 = ScriptRunner::intStack[isp];
                        int3 = ScriptRunner::intStack[isp + 1];
                        targetComponent = InterfaceList::getComponent(int1, int3);
                        if (targetComponent != nullptr && int3 != -1) {
                            ScriptRunner::intStack[isp++] = 1;
                            if (useActiveComponent1) {
                                ScriptRunner::staticActiveComponent1 = targetComponent;
                            } else {
                                ScriptRunner::staticActiveComponent2 = targetComponent;
                            }
                            continue;
                        }
                        ScriptRunner::intStack[isp++] = 0;
                        continue;
                    }
                    if (opcode == ScriptRunner::Cs2Opcodes::setChild2) {
                        isp--;
                        int1 = ScriptRunner::intStack[isp];
                        ownerComponent = InterfaceList::getComponent(int1);
                        if (ownerComponent == nullptr) {
                            ScriptRunner::intStack[isp++] = 0;
                        } else {
                            ScriptRunner::intStack[isp++] = 1;
                            if (useActiveComponent1) {
                                ScriptRunner::staticActiveComponent1 = ownerComponent;
                            } else {
                                ScriptRunner::staticActiveComponent2 = ownerComponent;
                            }
                        }
                        continue;
                    }
                } else {
                    jboolean boolResult = false;
                    if (opcode < 500) {
                        if (opcode == ScriptRunner::Cs2Opcodes::setBaseIdkit) {
                            isp -= 2;
                            int3 = ScriptRunner::intStack[isp + 1];
                            int1 = ScriptRunner::intStack[isp];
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
                            int1 = ScriptRunner::intStack[isp];
                            int3 = ScriptRunner::intStack[isp + 1];
                            PlayerList::self->appearance->setColor(int1, int3);
                            continue;
                        }
                        if (opcode == ScriptRunner::Cs2Opcodes::setFemale) {
                            isp--;
                            boolResult = ScriptRunner::intStack[isp] != 0;
                            PlayerList::self->appearance->setGender(boolResult);
                            continue;
                        }
                    } else {
                        jboolean boolValue = false;
                        if (((opcode < 1000) || (opcode >= 1100)) && ((opcode < 2000) || (opcode >= 2100))) {
                            jvm::Ref<JagString> str1;
                            if ((opcode >= 1100 && opcode < 1200) || !((opcode < 2100) || (opcode >= 2200))) {
                                if (opcode < 2000) {
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                } else {
                                    opcode -= 1000;
                                    isp--;
                                    component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setScrollPos) {
                                    isp -= 2;
                                    component->scrollX = ScriptRunner::intStack[isp];
                                    if (component->scrollX > component->scrollMaxH - component->width) {
                                        component->scrollX = component->scrollMaxH - component->width;
                                    }
                                    if (component->scrollX < 0) {
                                        component->scrollX = 0;
                                    }
                                    component->scrollY = ScriptRunner::intStack[isp + 1];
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
                                    component->color = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentColorClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setFilled) {
                                    isp--;
                                    component->filled = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTrans) {
                                    isp--;
                                    component->alpha = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setLineWid) {
                                    isp--;
                                    component->lineWidth = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setSprite) {
                                    isp--;
                                    component->spriteId = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::set2DAngle) {
                                    isp--;
                                    component->angle2d = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setSpriteTiling) {
                                    isp--;
                                    component->spriteTiling = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setModel) {
                                    component->modelType = 1;
                                    isp--;
                                    component->modelId = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::set3DRotation) {
                                    isp -= 6;
                                    component->modelXOffset = ScriptRunner::intStack[isp];
                                    component->modelZOffset = ScriptRunner::intStack[isp + 1];
                                    component->modelXAngle = ScriptRunner::intStack[isp + 2];
                                    component->modelYAngle = ScriptRunner::intStack[isp + 3];
                                    component->modelYOffset = ScriptRunner::intStack[isp + 4];
                                    component->modelZoom = ScriptRunner::intStack[isp + 5];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelAngleClient(component->id);
                                        DelayedStateChange::setComponentModelOffsetClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setAnimation) {
                                    isp--;
                                    int3 = ScriptRunner::intStack[isp];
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
                                    component->modelOrtho = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setText) {
                                    ssp--;
                                    str1 = ScriptRunner::stringStack[ssp];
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
                                    component->font = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTextAlignment) {
                                    isp -= 3;
                                    component->halign = ScriptRunner::intStack[isp];
                                    component->valign = ScriptRunner::intStack[isp + 1];
                                    component->vpadding = ScriptRunner::intStack[isp + 2];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTextAntiMacro) {
                                    isp--;
                                    component->shadowed = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setOutlineThickness) {
                                    isp--;
                                    component->outlineThickness = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setShadowColor) {
                                    isp--;
                                    component->shadowColor = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setVFlip) {
                                    isp--;
                                    component->vFlip = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setHFlip) {
                                    isp--;
                                    component->hFlip = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setScrollMax) {
                                    isp -= 2;
                                    component->scrollMaxH = ScriptRunner::intStack[isp];
                                    component->scrollMaxV = ScriptRunner::intStack[isp + 1];
                                    InterfaceList::redraw(component);
                                    if (component->type == 0) {
                                        InterfaceList::layoutComponent(component, false);
                                    }
                                    continue;
                                }
                                if (opcode == 1121) {
                                    isp -= 2;
                                    component->modelViewAngle = (jshort)ScriptRunner::intStack[isp];
                                    component->modelNearClip = (jshort)ScriptRunner::intStack[isp + 1];
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setAlpha) {
                                    isp--;
                                    component->hasAlpha = ScriptRunner::intStack[isp] == 1;
                                    InterfaceList::redraw(component);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::set3DViewDistance) {
                                    isp--;
                                    component->modelZoom = ScriptRunner::intStack[isp];
                                    InterfaceList::redraw(component);
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelAngleClient(component->id);
                                    }
                                    continue;
                                }
                            } else if ((opcode >= 1200 && opcode < 1300) || !((opcode < 2200) || (opcode >= 2300))) {
                                if (opcode < 2000) {
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                } else {
                                    isp--;
                                    component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                    opcode -= 1000;
                                }
                                InterfaceList::redraw(component);
                                if ((opcode == ScriptRunner::Cs2Opcodes::setItem) || (opcode == ScriptRunner::Cs2Opcodes::setItemNoNum)) {
                                    isp -= 2;
                                    int2 = ScriptRunner::intStack[isp + 1];
                                    int3 = ScriptRunner::intStack[isp];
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
                                    component->modelId = ScriptRunner::intStack[isp];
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
                                    component->modelId = ScriptRunner::intStack[isp];
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setPlayerFull) {
                                    component->modelType = 5;
                                    isp--;
                                    component->modelId = ScriptRunner::intStack[isp];
                                    if (component->createdComponentId == -1) {
                                        DelayedStateChange::setComponentModelClient(component->id);
                                    }
                                    continue;
                                }
                            } else if ((opcode >= 1300 && opcode < 1400) || (opcode >= 2300 && opcode < 2400)) {
                                if (opcode >= 2000) {
                                    isp--;
                                    component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                    opcode -= 1000;
                                } else {
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setContextMenuOption) {
                                    isp--;
                                    int3 = ScriptRunner::intStack[isp] - 1;
                                    if (int3 >= 0 && int3 <= 9) {
                                        ssp--;
                                        component->setOp(ScriptRunner::stringStack[ssp], int3);
                                        continue;
                                    }
                                    ssp--;
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDraggable) {
                                    isp -= 2;
                                    int2 = ScriptRunner::intStack[isp + 1];
                                    int3 = ScriptRunner::intStack[isp];
                                    component->dragParent = InterfaceList::getComponent(int3, int2);
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDragRenderBehaviour) {
                                    isp--;
                                    component->dragRenderBehavior = ScriptRunner::intStack[isp] == 1;
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDragDeadZone) {
                                    isp--;
                                    component->dragDeadzone = ScriptRunner::intStack[isp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setDragDeadTime) {
                                    isp--;
                                    component->dragDeadtime = ScriptRunner::intStack[isp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setOptionBase) {
                                    ssp--;
                                    component->optionBase = ScriptRunner::stringStack[ssp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setTargetVerb) {
                                    ssp--;
                                    component->optionCircumfix = ScriptRunner::stringStack[ssp];
                                    continue;
                                }
                                if (opcode == ScriptRunner::Cs2Opcodes::setNoOptions) {
                                    component->ops = nullptr;
                                    continue;
                                }
                                if (opcode == 1308) {
                                    isp--;
                                    component->defaultTargetCursor = ScriptRunner::intStack[isp];
                                    isp--;
                                    component->targetCursor = ScriptRunner::intStack[isp];
                                    continue;
                                }
                                if (opcode == 1309) {
                                    isp--;
                                    int3 = ScriptRunner::intStack[isp];
                                    isp--;
                                    int2 = ScriptRunner::intStack[isp];
                                    if (int2 >= 1 && int2 <= 10) {
                                        component->setDragTarget(int2 - 1, int3);
                                    }
                                    continue;
                                }
                            } else {
                                jint c = 0;
                                if ((opcode >= 1400 && opcode < 1500) || (opcode >= 2400 && opcode < 2500)) {
                                    if (opcode < 2000) {
                                        component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                    } else {
                                        opcode -= 1000;
                                        isp--;
                                        component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                    }
                                    jvm::JArray<jint> triggers = nullptr;
                                    ssp--;
                                    str1 = ScriptRunner::stringStack[ssp];
                                    if (str1->length() > 0 && str1->charAt(str1->length() - 1) == 89) {
                                        isp--;
                                        argIndex = ScriptRunner::intStack[isp];
                                        if (argIndex > 0) {
                                            triggers = jvm::JArray<jint>(argIndex);
                                            while (argIndex-- > 0) {
                                                isp--;
                                                triggers[argIndex] = ScriptRunner::intStack[isp];
                                            }
                                        }
                                        str1 = str1->substring(str1->length() - 1, 0);
                                    }
                                    jvm::JArray<jvm::Ref<jvm::JObject> > hookArgs = jvm::JArray<jvm::Ref<jvm::JObject> >(str1->length() + 1);
                                    for (c = hookArgs.length() - 1; c >= 1; c--) {
                                        if (str1->charAt(c - 1) == 115) {
                                            ssp--;
                                            hookArgs[c] = ScriptRunner::stringStack[ssp];
                                        } else {
                                            isp--;
                                            hookArgs[c] = jvm::Ref<jvm::JObject>(jvm::boxInt(ScriptRunner::intStack[isp]));
                                        }
                                    }
                                    isp--;
                                    c = ScriptRunner::intStack[isp];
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
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getX) {
                                        ScriptRunner::intStack[isp++] = component->x;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getY) {
                                        ScriptRunner::intStack[isp++] = component->y;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getWidth) {
                                        ScriptRunner::intStack[isp++] = component->width;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getHeight) {
                                        ScriptRunner::intStack[isp++] = component->height;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getHidden) {
                                        ScriptRunner::intStack[isp++] = component->hidden ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLayer) {
                                        ScriptRunner::intStack[isp++] = component->overlayer;
                                        continue;
                                    }
                                } else if (opcode < 1700) {
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollX) {
                                        ScriptRunner::intStack[isp++] = component->scrollX;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollY) {
                                        ScriptRunner::intStack[isp++] = component->scrollY;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getText) {
                                        ScriptRunner::stringStack[ssp++] = component->text;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxH) {
                                        ScriptRunner::intStack[isp++] = component->scrollMaxH;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxV) {
                                        ScriptRunner::intStack[isp++] = component->scrollMaxV;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::get3DDistance) {
                                        ScriptRunner::intStack[isp++] = component->modelZoom;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateX) {
                                        ScriptRunner::intStack[isp++] = component->modelXAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateZ) {
                                        ScriptRunner::intStack[isp++] = component->modelYOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateY) {
                                        ScriptRunner::intStack[isp++] = component->modelYAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getAlpha) {
                                        ScriptRunner::intStack[isp++] = component->alpha;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelXOffset) {
                                        ScriptRunner::intStack[isp++] = component->modelXOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelYOffset) {
                                        ScriptRunner::intStack[isp++] = component->modelZOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSpriteId) {
                                        ScriptRunner::intStack[isp++] = component->spriteId;
                                        continue;
                                    }
                                } else if (opcode < 1800) {
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemId) {
                                        ScriptRunner::intStack[isp++] = component->objId;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmt) {
                                        if (component->objId == -1) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            ScriptRunner::intStack[isp++] = component->objCount;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getChildId) {
                                        ScriptRunner::intStack[isp++] = component->createdComponentId;
                                        continue;
                                    }
                                } else if (opcode < 1900) {
                                    component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                    if (opcode == ScriptRunner::Cs2Opcodes::getTargetMask) {
                                        [&]() -> jint { jvm::JArray<jint> seq3 = ScriptRunner::intStack; jint seq4 = isp++; return seq3[seq4] = InterfaceList::getServerActiveProperties(component)->getTargetMask(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOption) {
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        int3--;
                                        if (component->ops != nullptr && int3 < component->ops.length() && component->ops[int3] != nullptr) {
                                            ScriptRunner::stringStack[ssp++] = component->ops[int3];
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOptionBase) {
                                        if (component->optionBase == nullptr) {
                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        } else {
                                            ScriptRunner::stringStack[ssp++] = component->optionBase;
                                        }
                                        continue;
                                    }
                                } else if (opcode < 2600) {
                                    isp--;
                                    component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                    if (opcode == ScriptRunner::Cs2Opcodes::getX2) {
                                        ScriptRunner::intStack[isp++] = component->x;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getY2) {
                                        ScriptRunner::intStack[isp++] = component->y;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getWidth2) {
                                        ScriptRunner::intStack[isp++] = component->width;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getHeight2) {
                                        ScriptRunner::intStack[isp++] = component->height;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isHidden2) {
                                        ScriptRunner::intStack[isp++] = component->hidden ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLayer2) {
                                        ScriptRunner::intStack[isp++] = component->overlayer;
                                        continue;
                                    }
                                } else if (opcode < 2700) {
                                    isp--;
                                    component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollX2) {
                                        ScriptRunner::intStack[isp++] = component->scrollX;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollY2) {
                                        ScriptRunner::intStack[isp++] = component->scrollY;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getText2) {
                                        ScriptRunner::stringStack[ssp++] = component->text;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxH2) {
                                        ScriptRunner::intStack[isp++] = component->scrollMaxH;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getScrollMaxV2) {
                                        ScriptRunner::intStack[isp++] = component->scrollMaxV;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::get3DDistance2) {
                                        ScriptRunner::intStack[isp++] = component->modelZoom;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateX2) {
                                        ScriptRunner::intStack[isp++] = component->modelXAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateZ2) {
                                        ScriptRunner::intStack[isp++] = component->modelYOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRotateY2) {
                                        ScriptRunner::intStack[isp++] = component->modelYAngle;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getAlpha2) {
                                        ScriptRunner::intStack[isp++] = component->alpha;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelXOffset2) {
                                        ScriptRunner::intStack[isp++] = component->modelXOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getModelYOffset2) {
                                        ScriptRunner::intStack[isp++] = component->modelZOffset;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSpriteId2) {
                                        ScriptRunner::intStack[isp++] = component->spriteId;
                                        continue;
                                    }
                                } else if (opcode < 2800) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemId2) {
                                        isp--;
                                        component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                        ScriptRunner::intStack[isp++] = component->objId;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmt2) {
                                        isp--;
                                        component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                        if (component->objId == -1) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            ScriptRunner::intStack[isp++] = component->objCount;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::hasChild) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        jvm::Ref<ComponentPointer> componentPointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)int1));
                                        if (componentPointer == nullptr) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            ScriptRunner::intStack[isp++] = 1;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::nextChild) {
                                        isp--;
                                        component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                        if (component->createdComponents == nullptr) {
                                            ScriptRunner::intStack[isp++] = 0;
                                            continue;
                                        }
                                        int3 = component->createdComponents.length();
                                        for (int2 = 0; int2 < component->createdComponents.length(); int2++) {
                                            if (component->createdComponents[int2] == nullptr) {
                                                int3 = int2;
                                                break;
                                            }
                                        }
                                        ScriptRunner::intStack[isp++] = int3;
                                        continue;
                                    }
                                    if ((opcode == ScriptRunner::Cs2Opcodes::hasChildModal) || (opcode == ScriptRunner::Cs2Opcodes::hasChildOverlay)) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        jvm::Ref<ComponentPointer> componentPointer2 = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->get((jlong)int1));
                                        if (componentPointer2 != nullptr && componentPointer2->interfaceId == int3) {
                                            ScriptRunner::intStack[isp++] = 1;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                } else if (opcode < 2900) {
                                    isp--;
                                    component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                    if (opcode == ScriptRunner::Cs2Opcodes::getTargetMask2) {
                                        [&]() -> jint { jvm::JArray<jint> seq5 = ScriptRunner::intStack; jint seq6 = isp++; return seq5[seq6] = InterfaceList::getServerActiveProperties(component)->getTargetMask(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOption2) {
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        int3--;
                                        if (component->ops != nullptr && component->ops.length() > int3 && component->ops[int3] != nullptr) {
                                            ScriptRunner::stringStack[ssp++] = component->ops[int3];
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getOptionBase2) {
                                        if (component->optionBase == nullptr) {
                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        } else {
                                            ScriptRunner::stringStack[ssp++] = component->optionBase;
                                        }
                                        continue;
                                    }
                                } else if (opcode < 3200) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::msg) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        Chat::add(ScriptRunner::EMPTY_STRING, 0, string);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::animateSelf) {
                                        isp -= 2;
                                        Player::animate(ScriptRunner::intStack[isp + 1], ScriptRunner::intStack[isp], PlayerList::self);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendCloseWidgetPacket) {
                                        ClientProt::closeWidget();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendIntegerInput) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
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
                                        string = ScriptRunner::stringStack[ssp];
                                        Protocol::outboundBuffer->p1isaac(ClientProt::RESUME_P_NAMEDIALOG);
                                        Protocol::outboundBuffer->p8(string->encode37());
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::sendStringInput) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        Protocol::outboundBuffer->p1isaac(ClientProt::RESUME_P_STRINGDIALOG);
                                        Protocol::outboundBuffer->p1(string->length() + 1);
                                        Protocol::outboundBuffer->pjstr(string);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clickPlayerOption) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ssp--;
                                        str1 = ScriptRunner::stringStack[ssp];
                                        ClientProt::clickPlayerOption(int1, str1);
                                        continue;
                                    }
                                    if (opcode == 3108) {
                                        isp -= 3;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        int2 = ScriptRunner::intStack[isp + 2];
                                        parentComponent = InterfaceList::getComponent(int2);
                                        Cs1ScriptRunner::startComponentDrag(int3, int1, parentComponent);
                                        continue;
                                    }
                                    if (opcode == 3109) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        targetComponent = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        Cs1ScriptRunner::startComponentDrag(int3, int1, targetComponent);
                                        continue;
                                    }
                                    if (opcode == 3110) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        Protocol::outboundBuffer->p1isaac(111);
                                        Protocol::outboundBuffer->p2(int1);
                                        continue;
                                    }
                                } else if (opcode < 3300) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::playSoundEffect) {
                                        isp -= 3;
                                        SoundPlayer::play(ScriptRunner::intStack[isp + 1], ScriptRunner::intStack[isp], ScriptRunner::intStack[isp + 2]);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::playMusic) {
                                        isp--;
                                        MusicPlayer::playSong(ScriptRunner::intStack[isp]);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::playMusicEffect) {
                                        isp -= 2;
                                        MusicPlayer::playJingle(ScriptRunner::intStack[isp + 1], ScriptRunner::intStack[isp]);
                                        continue;
                                    }
                                } else if (opcode < 3400) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getClientCycle) {
                                        ScriptRunner::intStack[isp++] = client::loop;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemIdInSlot) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jint { jvm::JArray<jint> seq7 = ScriptRunner::intStack; jint seq8 = isp++; return seq7[seq8] = Inv::getItemType(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInSlot) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq9 = ScriptRunner::intStack; jint seq10 = isp++; return seq9[seq10] = Inv::getItemCount(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInContainer) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq11 = ScriptRunner::intStack; jint seq12 = isp++; return seq11[seq12] = Inv::getSlotTotal(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemContainerLength) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq13 = ScriptRunner::intStack; jint seq14 = isp++; return seq13[seq14] = InvTypeList::get(int1)->size; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSkillCurrentLvl) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = PlayerSkillXpTable::boostedLevels[int1];
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSkillActualLvl) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = PlayerSkillXpTable::baseLevels[int1];
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSkillXp) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = PlayerSkillXpTable::experience[int1];
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getMyLocation) {
                                        int1 = Player::plane;
                                        int3 = Camera::originX + (PlayerList::self->xFine >> 7);
                                        int2 = (PlayerList::self->yFine >> 7) + Camera::originY;
                                        ScriptRunner::intStack[isp++] = (int1 << 28) - (-(int3 << 14) - int2);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::x) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = (int1 >> 14) & 0x3FFF;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::z) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = int1 >> 28;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::y) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = int1 & 0x3FFF;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isMember) {
                                        ScriptRunner::intStack[isp++] = LoginManager::mapMembers ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemIdInInpsectingSlot) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp] + 32768;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jint { jvm::JArray<jint> seq15 = ScriptRunner::intStack; jint seq16 = isp++; return seq15[seq16] = Inv::getItemType(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInInspectingSlot) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp] + 32768;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jint { jvm::JArray<jint> seq17 = ScriptRunner::intStack; jint seq18 = isp++; return seq17[seq18] = Inv::getItemCount(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getItemAmtInInspectingContainer) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp] + 32768;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jint { jvm::JArray<jint> seq19 = ScriptRunner::intStack; jint seq20 = isp++; return seq19[seq20] = Inv::getSlotTotal(int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getClientRights) {
                                        if (LoginManager::staffModLevel < 2) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            ScriptRunner::intStack[isp++] = LoginManager::staffModLevel;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getSystemUpdateTimer) {
                                        ScriptRunner::intStack[isp++] = Player::rebootTimer;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getWorldId) {
                                        ScriptRunner::intStack[isp++] = Player::worldId;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getRunEnergy) {
                                        ScriptRunner::intStack[isp++] = Player::runEnergy;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getPlayerWeight) {
                                        ScriptRunner::intStack[isp++] = Player::weight;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::hasMoreThen5Blackmarks) {
                                        if (LoginManager::blackmarks >= 5 && LoginManager::blackmarks <= 9) {
                                            ScriptRunner::intStack[isp++] = 1;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getBlackmarks) {
                                        if (LoginManager::blackmarks >= 5 && LoginManager::blackmarks <= 9) {
                                            ScriptRunner::intStack[isp++] = LoginManager::blackmarks;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isSiteSettingsMembers) {
                                        ScriptRunner::intStack[isp++] = LoginManager::playerMember ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getMyCombat) {
                                        ScriptRunner::intStack[isp++] = PlayerList::self->combatLevel;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::IsFemale) {
                                        ScriptRunner::intStack[isp++] = PlayerList::self->appearance->gender ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == 3328) {
                                        ScriptRunner::intStack[isp++] = LoginManager::playerUnderage && !LoginManager::parentalChatConsent ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::mapQuickchat) {
                                        ScriptRunner::intStack[isp++] = LoginManager::mapQuickChat ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getContainerFreeSlots) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq21 = ScriptRunner::intStack; jint seq22 = isp++; return seq21[seq22] = Inv::getFreeSpace(int1); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getContainerIntAttrCountIgnoreStacks) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq23 = ScriptRunner::intStack; jint seq24 = isp++; return seq23[seq24] = Inv::getTotalParam(false, int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getContainerIntAttrCount) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jint { jvm::JArray<jint> seq25 = ScriptRunner::intStack; jint seq26 = isp++; return seq25[seq26] = Inv::getTotalParam(true, int1, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLoginTypeRelatedMethod3333) {
                                        ScriptRunner::intStack[isp++] = LoginManager::loginType;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLanguage) {
                                        ScriptRunner::intStack[isp++] = client::language;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::moveCoord) {
                                        isp -= 4;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        int1 += int3 << 14;
                                        argIndex = ScriptRunner::intStack[isp + 3];
                                        int2 = ScriptRunner::intStack[isp + 2];
                                        int1 += int2 << 28;
                                        int1 += argIndex;
                                        ScriptRunner::intStack[isp++] = int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getAffid) {
                                        ScriptRunner::intStack[isp++] = client::affiliate;
                                        continue;
                                    }
                                } else if (opcode < 3500) {
                                    jvm::Ref<EnumType> enumType;
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamap) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        enumType = EnumTypeList::get(int1);
                                        if (enumType->valueType == 115) {
                                        }
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq27 = ScriptRunner::stringStack; jint seq28 = ssp++; return seq27[seq28] = enumType->getString(int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamap2) {
                                        isp -= 4;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        argIndex = ScriptRunner::intStack[isp + 3];
                                        int2 = ScriptRunner::intStack[isp + 2];
                                        jvm::Ref<EnumType> enumType2 = EnumTypeList::get(int2);
                                        if (enumType2->keyType == int1 && enumType2->valueType == int3) {
                                            if (int3 == 115) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq29 = ScriptRunner::stringStack; jint seq30 = ssp++; return seq29[seq30] = enumType2->getString(argIndex); }();
                                            } else {
                                                [&]() -> jint { jvm::JArray<jint> seq31 = ScriptRunner::intStack; jint seq32 = isp++; return seq31[seq32] = enumType2->getInt(argIndex); }();
                                            }
                                            continue;
                                        }
                                        throw jvm::RuntimeException(jvm::String("C3408-1"));
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamapContainsValue) {
                                        isp -= 3;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int2 = ScriptRunner::intStack[isp + 2];
                                        int1 = ScriptRunner::intStack[isp];
                                        if (int3 == -1) {
                                            throw jvm::RuntimeException(jvm::String("C3409-2"));
                                        }
                                        jvm::Ref<EnumType> enumType3 = EnumTypeList::get(int3);
                                        if (enumType3->valueType != int1) {
                                            throw jvm::RuntimeException(jvm::String("C3409-1"));
                                        }
                                        [&]() -> jint { jvm::JArray<jint> seq33 = ScriptRunner::intStack; jint seq34 = isp++; return seq33[seq34] = enumType3->containsValue(int2) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamapContainsValue2) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ssp--;
                                        str1 = ScriptRunner::stringStack[ssp];
                                        if (int1 == -1) {
                                            throw jvm::RuntimeException(jvm::String("C3410-2"));
                                        }
                                        enumType = EnumTypeList::get(int1);
                                        if (enumType->valueType != 115) {
                                            throw jvm::RuntimeException(jvm::String("C3410-1"));
                                        }
                                        [&]() -> jint { jvm::JArray<jint> seq35 = ScriptRunner::intStack; jint seq36 = isp++; return seq35[seq36] = enumType->containsValue(str1) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::datamapSize) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        jvm::Ref<EnumType> enumType4 = EnumTypeList::get(int1);
                                        [&]() -> jint { jvm::JArray<jint> seq37 = ScriptRunner::intStack; jint seq38 = isp++; return seq37[seq38] = enumType4->table->size(); }();
                                        continue;
                                    }
                                } else if (opcode < 3700) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendCount) {
                                        if (FriendsList::state == 0) {
                                            ScriptRunner::intStack[isp++] = -2;
                                        } else if (FriendsList::state == 1) {
                                            ScriptRunner::intStack[isp++] = -1;
                                        } else {
                                            ScriptRunner::intStack[isp++] = FriendsList::size;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendName) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (FriendsList::state == 2 && int1 < FriendsList::size) {
                                            ScriptRunner::stringStack[ssp++] = FriendsList::usernames[int1];
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendWorld) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (FriendsList::state == 2 && FriendsList::size > int1) {
                                            ScriptRunner::intStack[isp++] = FriendsList::worlds[int1];
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendRank) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (FriendsList::state == 2 && FriendsList::size > int1) {
                                            ScriptRunner::intStack[isp++] = FriendsList::ranks[int1];
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3604) {
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        FriendsList::setRank(string, int3);
                                        continue;
                                    }
                                    if (opcode == 3605) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        FriendsList::add(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3606) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        FriendsList::remove(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3607) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        IgnoreList::add(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3608) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        IgnoreList::remove(string->encode37());
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isFriend) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        if (string->startsWith(ScriptRunner::IMG0) || string->startsWith(ScriptRunner::IMG1)) {
                                            string = string->substring(7);
                                        }
                                        [&]() -> jint { jvm::JArray<jint> seq39 = ScriptRunner::intStack; jint seq40 = isp++; return seq39[seq40] = FriendsList::contains(string) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getFriendWorldName) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (FriendsList::state == 2 && FriendsList::size > int1) {
                                            ScriptRunner::stringStack[ssp++] = FriendsList::worldNames[int1];
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatDisplayName) {
                                        if (ClanChat::name == nullptr) {
                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        } else {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq41 = ScriptRunner::stringStack; jint seq42 = ssp++; return seq41[seq42] = ClanChat::name->toTitleCase(); }();
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanGetChatCount) {
                                        if (ClanChat::name == nullptr) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            ScriptRunner::intStack[isp++] = ClanChat::size;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatUsername) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (ClanChat::name != nullptr && ClanChat::size > int1) {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq43 = ScriptRunner::stringStack; jint seq44 = ssp++; return seq43[seq44] = ClanChat::members[int1]->username->toTitleCase(); }();
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatUserWorld) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (ClanChat::name != nullptr && int1 < ClanChat::size) {
                                            ScriptRunner::intStack[isp++] = ClanChat::members[int1]->world;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::clanChatUserRank) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (ClanChat::name != nullptr && ClanChat::size > int1) {
                                            ScriptRunner::intStack[isp++] = (jint)ClanChat::members[int1]->rank;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3616) {
                                        ScriptRunner::intStack[isp++] = (jint)ClanChat::minKick;
                                        continue;
                                    }
                                    if (opcode == 3617) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        ClanChat::kick(string);
                                        continue;
                                    }
                                    if (opcode == 3618) {
                                        ScriptRunner::intStack[isp++] = (jint)ClanChat::rank;
                                        continue;
                                    }
                                    if (opcode == 3619) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        ClanChat::join(string->encode37());
                                        continue;
                                    }
                                    if (opcode == 3620) {
                                        ClanChat::leave();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getIgnoreCount) {
                                        if (FriendsList::state == 0) {
                                            ScriptRunner::intStack[isp++] = -1;
                                        } else {
                                            ScriptRunner::intStack[isp++] = IgnoreList::size;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getIgnoreName) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (FriendsList::state != 0 && IgnoreList::size > int1) {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq45 = ScriptRunner::stringStack; jint seq46 = ssp++; return seq45[seq46] = Base37::decode37(IgnoreList::encodedUsernames[int1])->toTitleCase(); }();
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == 3623) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        if (string->startsWith(ScriptRunner::IMG0) || string->startsWith(ScriptRunner::IMG1)) {
                                            string = string->substring(7);
                                        }
                                        [&]() -> jint { jvm::JArray<jint> seq47 = ScriptRunner::intStack; jint seq48 = isp++; return seq47[seq48] = IgnoreList::contains(string) ? 1 : 0; }();
                                        continue;
                                    }
                                    if (opcode == 3624) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (ClanChat::members != nullptr && ClanChat::size > int1 && ClanChat::members[int1]->username->equalsIgnoreCase(PlayerList::self->username)) {
                                            ScriptRunner::intStack[isp++] = 1;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3625) {
                                        if (ClanChat::owner == nullptr) {
                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        } else {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq49 = ScriptRunner::stringStack; jint seq50 = ssp++; return seq49[seq50] = ClanChat::owner->toTitleCase(); }();
                                        }
                                        continue;
                                    }
                                    if (opcode == 3626) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (ClanChat::name != nullptr && ClanChat::size > int1) {
                                            ScriptRunner::stringStack[ssp++] = ClanChat::members[int1]->worldName;
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                        continue;
                                    }
                                    if (opcode == 3627) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        if (FriendsList::state == 2 && int1 >= 0 && int1 < FriendsList::size) {
                                            ScriptRunner::intStack[isp++] = FriendsList::sameGame[int1] ? 1 : 0;
                                            continue;
                                        }
                                        ScriptRunner::intStack[isp++] = 0;
                                        continue;
                                    }
                                    if (opcode == 3628) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        if (string->startsWith(ScriptRunner::IMG0) || string->startsWith(ScriptRunner::IMG1)) {
                                            string = string->substring(7);
                                        }
                                        [&]() -> jint { jvm::JArray<jint> seq51 = ScriptRunner::intStack; jint seq52 = isp++; return seq51[seq52] = FriendsList::indexOf(string); }();
                                        continue;
                                    }
                                    if (opcode == 3629) {
                                        ScriptRunner::intStack[isp++] = client::country;
                                        continue;
                                    }
                                } else if (opcode < 4000) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsSelling) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq53 = ScriptRunner::intStack; jint seq54 = isp++; return seq53[seq54] = StockMarketManager::offers[int1]->getType(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItem) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = StockMarketManager::offers[int1]->item;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItemPrice) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = StockMarketManager::offers[int1]->price;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItemAmt) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = StockMarketManager::offers[int1]->count;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEItemAmtTransfered) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = StockMarketManager::offers[int1]->completedCount;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGECashTransfered) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = StockMarketManager::offers[int1]->completedGold;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGENotStarted) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        ScriptRunner::intStack[isp++] = int3 == 0 ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsStatus2) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        ScriptRunner::intStack[isp++] = int3 == 2 ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsDone) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        ScriptRunner::intStack[isp++] = int3 == 5 ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getGEIsStatus1) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = StockMarketManager::offers[int1]->getStatus();
                                        ScriptRunner::intStack[isp++] = int3 == 1 ? 1 : 0;
                                        continue;
                                    }
                                } else if (opcode < 4100) {
                                    if (opcode == ScriptRunner::Cs2Opcodes::add) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = int3 + int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::subtract) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = int1 - int3;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::multiply) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = int3 * int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::divide) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = jvm::idiv(int1, int3);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::rndExcl) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = jvm::d2i(((jdouble)int1 * jvm::mathRandom()));
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::rnd) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = jvm::d2i((jvm::mathRandom() * (jdouble)(int1 + 1)));
                                        continue;
                                    }
                                    if (opcode == 4006) {
                                        isp -= 5;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        argIndex = ScriptRunner::intStack[isp + 3];
                                        int2 = ScriptRunner::intStack[isp + 2];
                                        c = ScriptRunner::intStack[isp + 4];
                                        ScriptRunner::intStack[isp++] = jvm::idiv((int3 - int1) * (c + -int2), (argIndex - int2)) + int1;
                                        continue;
                                    }
                                    jlong longVal2 = 0;
                                    jlong longVal1 = 0;
                                    if (opcode == ScriptRunner::Cs2Opcodes::addPercent) {
                                        isp -= 2;
                                        longVal1 = (jlong)ScriptRunner::intStack[isp];
                                        longVal2 = (jlong)ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = (jint)(longVal1 * longVal2 / INT64_C(100) + longVal1);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::flagBit) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = int1 | (jvm::ishl(0x1, int3));
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::unflagBit) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = (-(jvm::ishl(0x1, int3)) - 1) & int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isBitFlagged) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = (int1 & (jvm::ishl(0x1, int3))) == 0 ? 0 : 1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::mod) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = jvm::irem(int1, int3);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::pow) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        if (int1 == 0) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            ScriptRunner::intStack[isp++] = jvm::d2i(std::pow((jdouble)int1, (jdouble)int3));
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::root) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        if (int1 == 0) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else if (int3 == 0) {
                                            ScriptRunner::intStack[isp++] = 2147483647;
                                        } else {
                                            ScriptRunner::intStack[isp++] = jvm::d2i(std::pow((jdouble)int1, 1.0 / (jdouble)int3));
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::bitAnd) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = int3 & int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::bitOr) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = int1 | int3;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::min_) {
                                        isp -= 2;
                                        int1 = ScriptRunner::intStack[isp];
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        ScriptRunner::intStack[isp++] = int1 < int3 ? int1 : int3;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::max_) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = int3 >= int1 ? int3 : int1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::multiplyDivide) {
                                        isp -= 3;
                                        longVal1 = (jlong)ScriptRunner::intStack[isp];
                                        longVal2 = (jlong)ScriptRunner::intStack[isp + 1];
                                        jlong longVal3 = (jlong)ScriptRunner::intStack[isp + 2];
                                        ScriptRunner::intStack[isp++] = (jint)(jvm::ldiv(longVal1 * longVal3, longVal2));
                                        continue;
                                    }
                                } else if (opcode >= 4200) {
                                    jvm::Ref<ParamType> paramType;
                                    if (opcode < 4300) {
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemName) {
                                            isp--;
                                            int1 = ScriptRunner::intStack[isp];
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq55 = ScriptRunner::stringStack; jint seq56 = ssp++; return seq55[seq56] = ObjTypeList::get(int1)->name; }();
                                            continue;
                                        }
                                        jvm::Ref<ObjType> itemType;
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemGroundOption) {
                                            isp -= 2;
                                            int1 = ScriptRunner::intStack[isp];
                                            int3 = ScriptRunner::intStack[isp + 1];
                                            itemType = ObjTypeList::get(int1);
                                            if (int3 >= 1 && int3 <= 5 && itemType->ops[int3 - 1] != nullptr) {
                                                ScriptRunner::stringStack[ssp++] = itemType->ops[int3 - 1];
                                                continue;
                                            }
                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemOption) {
                                            isp -= 2;
                                            int1 = ScriptRunner::intStack[isp];
                                            int3 = ScriptRunner::intStack[isp + 1];
                                            itemType = ObjTypeList::get(int1);
                                            if (int3 >= 1 && int3 <= 5 && itemType->iops[int3 - 1] != nullptr) {
                                                ScriptRunner::stringStack[ssp++] = itemType->iops[int3 - 1];
                                                continue;
                                            }
                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::getItemValue) {
                                            isp--;
                                            int1 = ScriptRunner::intStack[isp];
                                            [&]() -> jint { jvm::JArray<jint> seq57 = ScriptRunner::intStack; jint seq58 = isp++; return seq57[seq58] = ObjTypeList::get(int1)->cost; }();
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::itemIsStackable) {
                                            isp--;
                                            int1 = ScriptRunner::intStack[isp];
                                            [&]() -> jint { jvm::JArray<jint> seq59 = ScriptRunner::intStack; jint seq60 = isp++; return seq59[seq60] = ObjTypeList::get(int1)->stackable == 1 ? 1 : 0; }();
                                            continue;
                                        }
                                        jvm::Ref<ObjType> certType;
                                        if (opcode == ScriptRunner::Cs2Opcodes::getNotedItem) {
                                            isp--;
                                            int1 = ScriptRunner::intStack[isp];
                                            certType = ObjTypeList::get(int1);
                                            if (certType->certtemplate == -1 && certType->certlink >= 0) {
                                                ScriptRunner::intStack[isp++] = certType->certlink;
                                                continue;
                                            }
                                            ScriptRunner::intStack[isp++] = int1;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::getRealItem) {
                                            isp--;
                                            int1 = ScriptRunner::intStack[isp];
                                            certType = ObjTypeList::get(int1);
                                            if (certType->certtemplate >= 0 && certType->certlink >= 0) {
                                                ScriptRunner::intStack[isp++] = certType->certlink;
                                                continue;
                                            }
                                            ScriptRunner::intStack[isp++] = int1;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::itemIsMembers) {
                                            isp--;
                                            int1 = ScriptRunner::intStack[isp];
                                            [&]() -> jint { jvm::JArray<jint> seq61 = ScriptRunner::intStack; jint seq62 = isp++; return seq61[seq62] = ObjTypeList::get(int1)->members ? 1 : 0; }();
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::itemAttribute) {
                                            isp -= 2;
                                            int1 = ScriptRunner::intStack[isp];
                                            int3 = ScriptRunner::intStack[isp + 1];
                                            paramType = ParamTypeList::get(int3);
                                            if (paramType->isString()) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq63 = ScriptRunner::stringStack; jint seq64 = ssp++; return seq63[seq64] = ObjTypeList::get(int1)->getParam(paramType->defaultString, int3); }();
                                            } else {
                                                [&]() -> jint { jvm::JArray<jint> seq65 = ScriptRunner::intStack; jint seq66 = isp++; return seq65[seq66] = ObjTypeList::get(int1)->getParam(paramType->defaultInt, int3); }();
                                            }
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::searchItem) {
                                            ssp--;
                                            string = ScriptRunner::stringStack[ssp];
                                            isp--;
                                            int3 = ScriptRunner::intStack[isp];
                                            Find::search(int3 == 1, string);
                                            ScriptRunner::intStack[isp++] = Find::index;
                                            continue;
                                        }
                                        if (opcode == ScriptRunner::Cs2Opcodes::nextSearchResult) {
                                            if (Find::results != nullptr && Find::size < Find::index) {
                                                [&]() -> jint { jvm::JArray<jint> seq67 = ScriptRunner::intStack; jint seq68 = isp++; return seq67[seq68] = Find::results[Find::size++] & 0xFFFF; }();
                                                continue;
                                            }
                                            ScriptRunner::intStack[isp++] = -1;
                                            continue;
                                        }
                                        if (opcode == 4212) {
                                            Find::size = 0;
                                            continue;
                                        }
                                    } else if (opcode < 4400) {
                                        if (opcode == ScriptRunner::Cs2Opcodes::getNpcAttribute) {
                                            isp -= 2;
                                            int1 = ScriptRunner::intStack[isp];
                                            int3 = ScriptRunner::intStack[isp + 1];
                                            paramType = ParamTypeList::get(int3);
                                            if (paramType->isString()) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq69 = ScriptRunner::stringStack; jint seq70 = ssp++; return seq69[seq70] = NpcTypeList::get(int1)->getParam(int3, paramType->defaultString); }();
                                            } else {
                                                [&]() -> jint { jvm::JArray<jint> seq71 = ScriptRunner::intStack; jint seq72 = isp++; return seq71[seq72] = NpcTypeList::get(int1)->getParam(int3, paramType->defaultInt); }();
                                            }
                                            continue;
                                        }
                                    } else if (opcode >= 4500) {
                                        if (opcode >= 4600) {
                                            if (opcode < 5100) {
                                                if (opcode == ScriptRunner::Cs2Opcodes::getPublicChatSetting) {
                                                    ScriptRunner::intStack[isp++] = Chat::publicFilter;
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::setChatSettings) {
                                                    isp -= 3;
                                                    Chat::publicFilter = ScriptRunner::intStack[isp];
                                                    Chat::privateFilter = ScriptRunner::intStack[isp + 1];
                                                    Chat::tradeFilter = ScriptRunner::intStack[isp + 2];
                                                    Protocol::outboundBuffer->p1isaac(ClientProt::SET_CHATFILTERSETTINGS);
                                                    Protocol::outboundBuffer->p1(Chat::publicFilter);
                                                    Protocol::outboundBuffer->p1(Chat::privateFilter);
                                                    Protocol::outboundBuffer->p1(Chat::tradeFilter);
                                                    continue;
                                                }
                                                if (opcode == 5002) {
                                                    ssp--;
                                                    string = ScriptRunner::stringStack[ssp];
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp];
                                                    int2 = ScriptRunner::intStack[isp + 1];
                                                    Protocol::outboundBuffer->p1isaac(ClientProt::BUG_REPORT);
                                                    Protocol::outboundBuffer->p8(string->encode37());
                                                    Protocol::outboundBuffer->p1(int3 - 1);
                                                    Protocol::outboundBuffer->p1(int2);
                                                    continue;
                                                }
                                                if (opcode == 5003) {
                                                    str1 = nullptr;
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    if (int1 < 100) {
                                                        str1 = Chat::messages[int1];
                                                    }
                                                    if (str1 == nullptr) {
                                                        str1 = ScriptRunner::EMPTY_STRING;
                                                    }
                                                    ScriptRunner::stringStack[ssp++] = str1;
                                                    continue;
                                                }
                                                if (opcode == 5004) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int3 = -1;
                                                    if (int1 < 100 && Chat::messages[int1] != nullptr) {
                                                        int3 = Chat::types[int1];
                                                    }
                                                    ScriptRunner::intStack[isp++] = int3;
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::getPrivateChatSetting) {
                                                    ScriptRunner::intStack[isp++] = Chat::privateFilter;
                                                    continue;
                                                }
                                                if (opcode == 5008) {
                                                    ssp--;
                                                    string = ScriptRunner::stringStack[ssp];
                                                    if (!string->startsWith(ScriptRunner::DOUBLE_COLON)) {
                                                        if (LoginManager::staffModLevel == 0 && ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat)) {
                                                            continue;
                                                        }
                                                        str1 = string->toLowerCase();
                                                        jbyte chatColor = (jbyte)0;
                                                        if (str1->startsWith(LocalizedText::STABLE_CHATCOL0)) {
                                                            chatColor = (jbyte)0;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL0->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL1)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL1->length());
                                                            chatColor = (jbyte)1;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL2)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL2->length());
                                                            chatColor = (jbyte)2;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL3)) {
                                                            chatColor = (jbyte)3;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL3->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL4)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL4->length());
                                                            chatColor = (jbyte)4;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL5)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL5->length());
                                                            chatColor = (jbyte)5;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL6)) {
                                                            chatColor = (jbyte)6;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL6->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL7)) {
                                                            chatColor = (jbyte)7;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL7->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL8)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL8->length());
                                                            chatColor = (jbyte)8;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL9)) {
                                                            chatColor = (jbyte)9;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL9->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL10)) {
                                                            chatColor = (jbyte)10;
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL10->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATCOL11)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATCOL11->length());
                                                            chatColor = (jbyte)11;
                                                        } else if (client::language != 0) {
                                                            if (str1->startsWith(LocalizedText::CHATCOL0)) {
                                                                chatColor = (jbyte)0;
                                                                string = string->substring(LocalizedText::CHATCOL0->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL1)) {
                                                                string = string->substring(LocalizedText::CHATCOL1->length());
                                                                chatColor = (jbyte)1;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL2)) {
                                                                string = string->substring(LocalizedText::CHATCOL2->length());
                                                                chatColor = (jbyte)2;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL3)) {
                                                                string = string->substring(LocalizedText::CHATCOL3->length());
                                                                chatColor = (jbyte)3;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL4)) {
                                                                string = string->substring(LocalizedText::CHATCOL4->length());
                                                                chatColor = (jbyte)4;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL5)) {
                                                                chatColor = (jbyte)5;
                                                                string = string->substring(LocalizedText::CHATCOL5->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL6)) {
                                                                string = string->substring(LocalizedText::CHATCOL6->length());
                                                                chatColor = (jbyte)6;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL7)) {
                                                                chatColor = (jbyte)7;
                                                                string = string->substring(LocalizedText::CHATCOL7->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL8)) {
                                                                chatColor = (jbyte)8;
                                                                string = string->substring(LocalizedText::CHATCOL8->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL9)) {
                                                                chatColor = (jbyte)9;
                                                                string = string->substring(LocalizedText::CHATCOL9->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL10)) {
                                                                string = string->substring(LocalizedText::CHATCOL10->length());
                                                                chatColor = (jbyte)10;
                                                            } else if (str1->startsWith(LocalizedText::CHATCOL11)) {
                                                                string = string->substring(LocalizedText::CHATCOL11->length());
                                                                chatColor = (jbyte)11;
                                                            }
                                                        }
                                                        jbyte chatEffect = (jbyte)0;
                                                        str1 = string->toLowerCase();
                                                        if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT1)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT1->length());
                                                            chatEffect = (jbyte)1;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT2)) {
                                                            chatEffect = (jbyte)2;
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT2->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT3)) {
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT3->length());
                                                            chatEffect = (jbyte)3;
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECT4)) {
                                                            chatEffect = (jbyte)4;
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECT4->length());
                                                        } else if (str1->startsWith(LocalizedText::STABLE_CHATEFFECTC5)) {
                                                            chatEffect = (jbyte)5;
                                                            string = string->substring(LocalizedText::STABLE_CHATEFFECTC5->length());
                                                        } else if (client::language != 0) {
                                                            if (str1->startsWith(LocalizedText::CHATEFFECT1)) {
                                                                string = string->substring(LocalizedText::CHATEFFECT1->length());
                                                                chatEffect = (jbyte)1;
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT2)) {
                                                                chatEffect = (jbyte)2;
                                                                string = string->substring(LocalizedText::CHATEFFECT2->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT3)) {
                                                                chatEffect = (jbyte)3;
                                                                string = string->substring(LocalizedText::CHATEFFECT3->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT4)) {
                                                                chatEffect = (jbyte)4;
                                                                string = string->substring(LocalizedText::CHATEFFECT4->length());
                                                            } else if (str1->startsWith(LocalizedText::CHATEFFECT5)) {
                                                                string = string->substring(LocalizedText::CHATEFFECT5->length());
                                                                chatEffect = (jbyte)5;
                                                            }
                                                        }
                                                        Protocol::outboundBuffer->p1isaac(237);
                                                        Protocol::outboundBuffer->p1(0);
                                                        c = Protocol::outboundBuffer->offset;
                                                        Protocol::outboundBuffer->p1((jint)chatColor);
                                                        Protocol::outboundBuffer->p1((jint)chatEffect);
                                                        WordPack::encode(Protocol::outboundBuffer, string);
                                                        Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - c);
                                                        continue;
                                                    }
                                                    Cheat::execute(string);
                                                    continue;
                                                }
                                                if (opcode == 5009) {
                                                    ssp -= 2;
                                                    str1 = ScriptRunner::stringStack[ssp + 1];
                                                    string = ScriptRunner::stringStack[ssp];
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
                                                    int1 = ScriptRunner::intStack[isp];
                                                    str1 = nullptr;
                                                    if (int1 < 100) {
                                                        str1 = Chat::names[int1];
                                                    }
                                                    if (str1 == nullptr) {
                                                        str1 = ScriptRunner::EMPTY_STRING;
                                                    }
                                                    ScriptRunner::stringStack[ssp++] = str1;
                                                    continue;
                                                }
                                                if (opcode == 5011) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    str1 = nullptr;
                                                    if (int1 < 100) {
                                                        str1 = Chat::clans[int1];
                                                    }
                                                    if (str1 == nullptr) {
                                                        str1 = ScriptRunner::EMPTY_STRING;
                                                    }
                                                    ScriptRunner::stringStack[ssp++] = str1;
                                                    continue;
                                                }
                                                if (opcode == 5012) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int3 = -1;
                                                    if (int1 < 100) {
                                                        int3 = Chat::phraseIds[int1];
                                                    }
                                                    ScriptRunner::intStack[isp++] = int3;
                                                    continue;
                                                }
                                                if (opcode == 5015) {
                                                    if ((PlayerList::self == nullptr) || (PlayerList::self->username == nullptr)) {
                                                        string = Player::usernameInput;
                                                    } else {
                                                        string = PlayerList::self->getName();
                                                    }
                                                    ScriptRunner::stringStack[ssp++] = string;
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::getTradeSetting) {
                                                    ScriptRunner::intStack[isp++] = Chat::tradeFilter;
                                                    continue;
                                                }
                                                if (opcode == 5017) {
                                                    ScriptRunner::intStack[isp++] = Chat::size;
                                                    continue;
                                                }
                                                if (opcode == 5050) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq73 = ScriptRunner::stringStack; jint seq74 = ssp++; return seq73[seq74] = QuickChatCatTypeList::get(int1)->description; }();
                                                    continue;
                                                }
                                                jvm::Ref<QuickChatCatType> quickChatCat;
                                                if (opcode == 5051) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    quickChatCat = QuickChatCatTypeList::get(int1);
                                                    if (quickChatCat->subcategories == nullptr) {
                                                        ScriptRunner::intStack[isp++] = 0;
                                                    } else {
                                                        ScriptRunner::intStack[isp++] = quickChatCat->subcategories.length();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5052) {
                                                    isp -= 2;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    jvm::Ref<QuickChatCatType> quickChatCat2 = QuickChatCatTypeList::get(int1);
                                                    argIndex = quickChatCat2->subcategories[int3];
                                                    ScriptRunner::intStack[isp++] = argIndex;
                                                    continue;
                                                }
                                                if (opcode == 5053) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    quickChatCat = QuickChatCatTypeList::get(int1);
                                                    if (quickChatCat->phrases == nullptr) {
                                                        ScriptRunner::intStack[isp++] = 0;
                                                    } else {
                                                        ScriptRunner::intStack[isp++] = quickChatCat->phrases.length();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5054) {
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jint { jvm::JArray<jint> seq75 = ScriptRunner::intStack; jint seq76 = isp++; return seq75[seq76] = QuickChatCatTypeList::get(int1)->phrases[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5055) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq77 = ScriptRunner::stringStack; jint seq78 = ssp++; return seq77[seq78] = QuickChatPhraseTypeList::get(int1)->getText(); }();
                                                    continue;
                                                }
                                                if (opcode == 5056) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    jvm::Ref<QuickChatPhraseType> phraseType = QuickChatPhraseTypeList::get(int1);
                                                    if (phraseType->automaticResponses == nullptr) {
                                                        ScriptRunner::intStack[isp++] = 0;
                                                    } else {
                                                        ScriptRunner::intStack[isp++] = phraseType->automaticResponses.length();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5057) {
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jint { jvm::JArray<jint> seq79 = ScriptRunner::intStack; jint seq80 = isp++; return seq79[seq80] = QuickChatPhraseTypeList::get(int1)->automaticResponses[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5058) {
                                                    ScriptRunner::activePhrase = jvm::jnew<QuickChatPhrase>();
                                                    isp--;
                                                    ScriptRunner::activePhrase->id = ScriptRunner::intStack[isp];
                                                    ScriptRunner::activePhrase->type = QuickChatPhraseTypeList::get(ScriptRunner::activePhrase->id);
                                                    ScriptRunner::activePhrase->values = jvm::JArray<jint>(ScriptRunner::activePhrase->type->getDynamicCommandCount());
                                                    continue;
                                                }
                                                if (opcode == 5059) {
                                                    Protocol::outboundBuffer->p1isaac(167);
                                                    Protocol::outboundBuffer->p1(0);
                                                    int1 = Protocol::outboundBuffer->offset;
                                                    Protocol::outboundBuffer->p1(0);
                                                    Protocol::outboundBuffer->p2(ScriptRunner::activePhrase->id);
                                                    ScriptRunner::activePhrase->type->encodeMessage(Protocol::outboundBuffer, ScriptRunner::activePhrase->values);
                                                    Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int1);
                                                    continue;
                                                }
                                                if (opcode == 5060) {
                                                    ssp--;
                                                    string = ScriptRunner::stringStack[ssp];
                                                    Protocol::outboundBuffer->p1isaac(178);
                                                    Protocol::outboundBuffer->p1(0);
                                                    int3 = Protocol::outboundBuffer->offset;
                                                    Protocol::outboundBuffer->p8(string->encode37());
                                                    Protocol::outboundBuffer->p2(ScriptRunner::activePhrase->id);
                                                    ScriptRunner::activePhrase->type->encodeMessage(Protocol::outboundBuffer, ScriptRunner::activePhrase->values);
                                                    Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int3);
                                                    continue;
                                                }
                                                if (opcode == 5061) {
                                                    Protocol::outboundBuffer->p1isaac(167);
                                                    Protocol::outboundBuffer->p1(0);
                                                    int1 = Protocol::outboundBuffer->offset;
                                                    Protocol::outboundBuffer->p1(1);
                                                    Protocol::outboundBuffer->p2(ScriptRunner::activePhrase->id);
                                                    ScriptRunner::activePhrase->type->encodeMessage(Protocol::outboundBuffer, ScriptRunner::activePhrase->values);
                                                    Protocol::outboundBuffer->psize1(Protocol::outboundBuffer->offset - int1);
                                                    continue;
                                                }
                                                if (opcode == 5062) {
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jint { jvm::JArray<jint> seq81 = ScriptRunner::intStack; jint seq82 = isp++; return seq81[seq82] = QuickChatCatTypeList::get(int1)->subcategoryShortcuts[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5063) {
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jint { jvm::JArray<jint> seq83 = ScriptRunner::intStack; jint seq84 = isp++; return seq83[seq84] = QuickChatCatTypeList::get(int1)->phraseShortcuts[int3]; }();
                                                    continue;
                                                }
                                                if (opcode == 5064) {
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    int1 = ScriptRunner::intStack[isp];
                                                    if (int3 == -1) {
                                                        ScriptRunner::intStack[isp++] = -1;
                                                    } else {
                                                        [&]() -> jint { jvm::JArray<jint> seq85 = ScriptRunner::intStack; jint seq86 = isp++; return seq85[seq86] = QuickChatCatTypeList::get(int1)->getSubcategoryByShortcut(int3); }();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5065) {
                                                    isp -= 2;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    if (int3 == -1) {
                                                        ScriptRunner::intStack[isp++] = -1;
                                                    } else {
                                                        [&]() -> jint { jvm::JArray<jint> seq87 = ScriptRunner::intStack; jint seq88 = isp++; return seq87[seq88] = QuickChatCatTypeList::get(int1)->getPhraseByShortcut(int3); }();
                                                    }
                                                    continue;
                                                }
                                                if (opcode == 5066) {
                                                    isp--;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    [&]() -> jint { jvm::JArray<jint> seq89 = ScriptRunner::intStack; jint seq90 = isp++; return seq89[seq90] = QuickChatPhraseTypeList::get(int1)->getDynamicCommandCount(); }();
                                                    continue;
                                                }
                                                if (opcode == 5067) {
                                                    isp -= 2;
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int2 = QuickChatPhraseTypeList::get(int1)->getDynamicCommand(int3);
                                                    ScriptRunner::intStack[isp++] = int2;
                                                    continue;
                                                }
                                                if (opcode == 5068) {
                                                    isp -= 2;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    ScriptRunner::activePhrase->values[int1] = int3;
                                                    continue;
                                                }
                                                if (opcode == 5069) {
                                                    isp -= 2;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    ScriptRunner::activePhrase->values[int1] = int3;
                                                    continue;
                                                }
                                                if (opcode == 5070) {
                                                    isp -= 3;
                                                    int1 = ScriptRunner::intStack[isp];
                                                    int2 = ScriptRunner::intStack[isp + 2];
                                                    int3 = ScriptRunner::intStack[isp + 1];
                                                    jvm::Ref<QuickChatPhraseType> type = QuickChatPhraseTypeList::get(int1);
                                                    if (type->getDynamicCommand(int3) != 0) {
                                                        throw jvm::RuntimeException(jvm::String("bad command"));
                                                    }
                                                    [&]() -> jint { jvm::JArray<jint> seq91 = ScriptRunner::intStack; jint seq92 = isp++; return seq91[seq92] = type->getDynamicCommandParam(int2, int3); }();
                                                    continue;
                                                }
                                                if (opcode == 5071) {
                                                    ssp--;
                                                    string = ScriptRunner::stringStack[ssp];
                                                    isp--;
                                                    boolValue = ScriptRunner::intStack[isp] == 1;
                                                    Find::findQuickChatPhrases(boolValue, string);
                                                    ScriptRunner::intStack[isp++] = Find::index;
                                                    continue;
                                                }
                                                if (opcode == 5072) {
                                                    if (Find::results != nullptr && Find::size < Find::index) {
                                                        [&]() -> jint { jvm::JArray<jint> seq93 = ScriptRunner::intStack; jint seq94 = isp++; return seq93[seq94] = Find::results[Find::size++] & 0xFFFF; }();
                                                        continue;
                                                    }
                                                    ScriptRunner::intStack[isp++] = -1;
                                                    continue;
                                                }
                                                if (opcode == 5073) {
                                                    Find::size = 0;
                                                    continue;
                                                }
                                            } else if (opcode < 5200) {
                                                if (opcode == ScriptRunner::Cs2Opcodes::isHoldingAlt) {
                                                    if (Keyboard::pressedKeys[Keyboard::KEY_ALT]) {
                                                        ScriptRunner::intStack[isp++] = 1;
                                                    } else {
                                                        ScriptRunner::intStack[isp++] = 0;
                                                    }
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::isHoldingCtrl) {
                                                    if (Keyboard::pressedKeys[Keyboard::KEY_CTRL]) {
                                                        ScriptRunner::intStack[isp++] = 1;
                                                    } else {
                                                        ScriptRunner::intStack[isp++] = 0;
                                                    }
                                                    continue;
                                                }
                                                if (opcode == ScriptRunner::Cs2Opcodes::isHoldingShift) {
                                                    if (Keyboard::pressedKeys[Keyboard::KEY_SHIFT]) {
                                                        ScriptRunner::intStack[isp++] = 1;
                                                    } else {
                                                        ScriptRunner::intStack[isp++] = 0;
                                                    }
                                                    continue;
                                                }
                                            } else {
                                                jboolean found = false;
                                                if (opcode < 5300) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setWorldmapZoom) {
                                                        isp--;
                                                        WorldMap::setTargetZoom(ScriptRunner::intStack[isp]);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getWorldmapZoom) {
                                                        [&]() -> jint { jvm::JArray<jint> seq95 = ScriptRunner::intStack; jint seq96 = isp++; return seq95[seq96] = WorldMap::getTargetZoom(); }();
                                                        continue;
                                                    }
                                                    if (opcode == 5202) {
                                                        isp--;
                                                        WorldMap::highlightMapElement(ScriptRunner::intStack[isp]);
                                                        continue;
                                                    }
                                                    if (opcode == 5203) {
                                                        ssp--;
                                                        WorldMap::panToLabelByPrefix(ScriptRunner::stringStack[ssp]);
                                                        continue;
                                                    }
                                                    if (opcode == 5204) {
                                                        ScriptRunner::stringStack[ssp - 1] = WorldMap::getLabelTextByPrefix(ScriptRunner::stringStack[ssp - 1]);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::loadDungeonmap) {
                                                        ssp--;
                                                        WorldMap::switchMap(ScriptRunner::stringStack[ssp]);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDungeonmap) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        jvm::Ref<Map> sourceMap = MapList::getContainingSource((int1 >> 14) & 0x3FFF, int1 & 0x3FFF);
                                                        if (sourceMap == nullptr) {
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                        } else {
                                                            ScriptRunner::stringStack[ssp++] = sourceMap->group;
                                                        }
                                                        continue;
                                                    }
                                                    jvm::Ref<Map> map;
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDungeonMapName) {
                                                        ssp--;
                                                        map = MapList::get(ScriptRunner::stringStack[ssp]);
                                                        if (map != nullptr && map->name != nullptr) {
                                                            ScriptRunner::stringStack[ssp++] = map->name;
                                                            continue;
                                                        }
                                                        ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                        continue;
                                                    }
                                                    if (opcode == 5208) {
                                                        ScriptRunner::intStack[isp++] = WorldMap::viewportWidth;
                                                        ScriptRunner::intStack[isp++] = WorldMap::viewportHeight;
                                                        continue;
                                                    }
                                                    if (opcode == 5209) {
                                                        ScriptRunner::intStack[isp++] = WorldMap::originX + WorldMap::viewX;
                                                        ScriptRunner::intStack[isp++] = WorldMap::originY + WorldMap::length - WorldMap::viewY - 1;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDungeonmapCenter) {
                                                        map = WorldMap::getCurrentMap();
                                                        if (map == nullptr) {
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = map->originX * 64;
                                                            ScriptRunner::intStack[isp++] = map->originY * 64;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5211) {
                                                        map = WorldMap::getCurrentMap();
                                                        if (map == nullptr) {
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = map->displayMaxZ - map->displayMinX;
                                                            ScriptRunner::intStack[isp++] = map->displayMinZ - map->displayMaxX;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5212) {
                                                        int1 = WorldMap::getFirstVisibleLabel();
                                                        int2 = 0;
                                                        if (int1 == -1) {
                                                            str1 = ScriptRunner::EMPTY_STRING;
                                                        } else {
                                                            str1 = WorldMap::labels->names[int1];
                                                            int2 = WorldMap::labels->getLabelSize(int1);
                                                        }
                                                        str1 = str1->replaceAll(ScriptRunner::SPACE, ScriptRunner::BR_TAG);
                                                        ScriptRunner::stringStack[ssp++] = str1;
                                                        ScriptRunner::intStack[isp++] = int2;
                                                        continue;
                                                    }
                                                    if (opcode == 5213) {
                                                        int2 = 0;
                                                        int1 = WorldMap::getNextVisibleLabel();
                                                        if (int1 == -1) {
                                                            str1 = ScriptRunner::EMPTY_STRING;
                                                        } else {
                                                            str1 = WorldMap::labels->names[int1];
                                                            int2 = WorldMap::labels->getLabelSize(int1);
                                                        }
                                                        str1 = str1->replaceAll(ScriptRunner::SPACE, ScriptRunner::BR_TAG);
                                                        ScriptRunner::stringStack[ssp++] = str1;
                                                        ScriptRunner::intStack[isp++] = int2;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setPositionInMap) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        WorldMap::panToCoords((int1 >> 14) & 0x3FFF, int1 & 0x3FFF);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::dungeonmapContains) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        ssp--;
                                                        str1 = ScriptRunner::stringStack[ssp];
                                                        found = false;
                                                        jvm::Ref<SecondaryLinkedList> mapsAtCoord = ScriptRunner::findMapsAtCoordinate((int1 >> 14) & 0x3FFF, int1 & 0x3FFF);
                                                        for (jvm::Ref<Map> mapEntry = jvm::jcast<Map>(mapsAtCoord->head()); mapEntry != nullptr; mapEntry = jvm::jcast<Map>(mapsAtCoord->next())) {
                                                            if (mapEntry->group->equalsIgnoreCase(str1)) {
                                                                found = true;
                                                                break;
                                                            }
                                                        }
                                                        if (found) {
                                                            ScriptRunner::intStack[isp++] = 1;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5216) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        MapList::toggleMapVisibility(int1);
                                                        continue;
                                                    }
                                                    if (opcode == 5217) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        if (MapList::isMapVisible(int1)) {
                                                            ScriptRunner::intStack[isp++] = 1;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getMapDefaultZoom) {
                                                        map = WorldMap::getCurrentMap();
                                                        if (map == nullptr) {
                                                            ScriptRunner::intStack[isp++] = -1;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = map->defaultZoom;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5219) {
                                                        ssp--;
                                                        WorldMap::panToLabelByExactName(ScriptRunner::stringStack[ssp]);
                                                        continue;
                                                    }
                                                    if (opcode == 5220) {
                                                        ScriptRunner::intStack[isp++] = WorldMap::loadPercentage == 100 ? 1 : 0;
                                                        continue;
                                                    }
                                                } else if (opcode < 5400) {
                                                    if (opcode == 5300) {
                                                        isp -= 2;
                                                        int3 = ScriptRunner::intStack[isp + 1];
                                                        int1 = ScriptRunner::intStack[isp];
                                                        DisplayMode::setWindowMode(false, 3, int1, int3);
                                                        ScriptRunner::intStack[isp++] = GameShell::fullScreenFrame == nullptr ? 0 : 1;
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
                                                        ScriptRunner::intStack[isp++] = displayModes.length();
                                                        continue;
                                                    }
                                                    if (opcode == 5303) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        jvm::JArray<jvm::Ref<DisplayMode> > displayModes = DisplayMode::getDisplayModes();
                                                        ScriptRunner::intStack[isp++] = displayModes[int1]->width;
                                                        ScriptRunner::intStack[isp++] = displayModes[int1]->height;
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
                                                        ScriptRunner::intStack[isp++] = int2;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDisplayMode) {
                                                        [&]() -> jint { jvm::JArray<jint> seq97 = ScriptRunner::intStack; jint seq98 = isp++; return seq97[seq98] = DisplayMode::getWindowMode(); }();
                                                        continue;
                                                    }
                                                    if (opcode == 5307) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        DisplayMode::setWindowMode(false, int1, -1, -1);
                                                        continue;
                                                    }
                                                    if (opcode == 5308) {
                                                        ScriptRunner::intStack[isp++] = Preferences::favoriteWorlds;
                                                        continue;
                                                    }
                                                    if (opcode == 5309) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        string = ScriptRunner::stringStack[ssp];
                                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                                        isp--;
                                                        int2 = ScriptRunner::intStack[isp];
                                                        Protocol::outboundBuffer->p1isaac(117);
                                                        Protocol::outboundBuffer->p1([&]() -> jint { jint seq99 = Buffer::gjstrlen(string); return seq99 + Buffer::gjstrlen(str1); }() + 1);
                                                        Protocol::outboundBuffer->pjstr(string);
                                                        Protocol::outboundBuffer->pjstr(str1);
                                                        Protocol::outboundBuffer->p1(int2);
                                                        continue;
                                                    }
                                                    if (opcode == 5401) {
                                                        isp -= 2;
                                                        client::scriptRecolorPalette[ScriptRunner::intStack[isp]] = (jshort)ColorUtils::rgbToHsl(ScriptRunner::intStack[isp + 1]);
                                                        ObjTypeList::clearModels();
                                                        ObjTypeList::clearSprites();
                                                        NpcTypeList::clearModels();
                                                        NpcTypeList::clearHeadModels();
                                                        ScriptRunner::forceRedrawAllRectangles();
                                                        continue;
                                                    }
                                                    if (opcode == 5405) {
                                                        isp -= 2;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        int3 = ScriptRunner::intStack[isp + 1];
                                                        if (int1 >= 0 && int1 < 2) {
                                                            Camera::cameraPathData[int1] = jvm::newArray2D<jint>(int3 << 1, 4);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5406) {
                                                        isp -= 7;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        int3 = ScriptRunner::intStack[isp + 1] << 1;
                                                        argIndex = ScriptRunner::intStack[isp + 3];
                                                        int2 = ScriptRunner::intStack[isp + 2];
                                                        c = ScriptRunner::intStack[isp + 4];
                                                        jint speed = ScriptRunner::intStack[isp + 6];
                                                        j = ScriptRunner::intStack[isp + 5];
                                                        if (int1 >= 0 && int1 < 2 && Camera::cameraPathData[int1] != nullptr && int3 >= 0 && Camera::cameraPathData[int1].length() > int3) {
                                                            Camera::cameraPathData[int1][int3] = jvm::JArray<jint>{((int2 >> 14) & 0x3FFF) * 128, argIndex, (int2 & 0x3FFF) * 128, speed};
                                                            Camera::cameraPathData[int1][int3 + 1] = jvm::JArray<jint>{((c >> 14) & 0x3FFF) * 128, j, (c & 0x3FFF) * 128};
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 5407) {
                                                        isp--;
                                                        int1 = Camera::cameraPathData[ScriptRunner::intStack[isp]].length() >> 1;
                                                        ScriptRunner::intStack[isp++] = int1;
                                                        continue;
                                                    }
                                                    if (opcode == 5411) {
                                                        if (GameShell::fullScreenFrame != nullptr) {
                                                            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
                                                        }
                                                        if (GameShell::frame == nullptr) {
                                                            ScriptRunner::openUrl(ScriptRunner::buildSettingsUrl(), false);
                                                        } else {
                                                            jvm::systemExit(0);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getLastIp5419) {
                                                        string = ScriptRunner::EMPTY_STRING;
                                                        if (Player::lastLogAddress != nullptr) {
                                                            string = JagString::formatIp(Player::lastLogAddress->intArg2);
                                                            if (Player::lastLogAddress->result != nullptr) {
                                                                jvm::JArray<jbyte> ipBytes = jvm::getBytesLatin1((jvm::jcast<jvm::JStringBox>(Player::lastLogAddress->result)->value));
                                                                string = JagString::decodeString(ipBytes, ipBytes.length(), 0);
                                                            }
                                                        }
                                                        ScriptRunner::stringStack[ssp++] = string;
                                                        continue;
                                                    }
                                                    if (opcode == 5420) {
                                                        ScriptRunner::intStack[isp++] = SignLink::clientMode == 3 ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 5421) {
                                                        if (GameShell::fullScreenFrame != nullptr) {
                                                            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
                                                        }
                                                        isp--;
                                                        boolValue = ScriptRunner::intStack[isp] == 1;
                                                        ssp--;
                                                        string = ScriptRunner::stringStack[ssp];
                                                        jvm::Ref<JagString> fullUrl = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{ScriptRunner::buildSettingsUrl(), string});
                                                        if ((GameShell::frame != nullptr) || (boolValue && SignLink::clientMode != 3 && jvm::startsWith(SignLink::osName, jvm::String("win")) && !client::haveIe6)) {
                                                            Protocol::newTab = boolValue;
                                                            ScriptRunner::url = fullUrl;
                                                            Protocol::openUrlRequest = GameShell::signLink->openUrl(jvm::newStringLatin1(fullUrl->toByteArray()));
                                                            continue;
                                                        }
                                                        ScriptRunner::openUrl(fullUrl, boolValue);
                                                        continue;
                                                    }
                                                    if (opcode == 5422) {
                                                        isp--;
                                                        int2 = ScriptRunner::intStack[isp];
                                                        ssp -= 2;
                                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                                        string = ScriptRunner::stringStack[ssp];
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
                                                        ScriptRunner::stringStack[ssp]->print();
                                                        continue;
                                                    }
                                                    if (opcode == 5424) {
                                                        isp -= 11;
                                                        LoginManager::menuFillColor = ScriptRunner::intStack[isp];
                                                        LoginManager::menuFillTransparency = ScriptRunner::intStack[isp + 1];
                                                        LoginManager::menuHighlightColor = ScriptRunner::intStack[isp + 2];
                                                        LoginManager::menuHighlightTransparency = ScriptRunner::intStack[isp + 3];
                                                        LoginManager::menuHeaderFillSpriteId = ScriptRunner::intStack[isp + 4];
                                                        LoginManager::menuHeaderEdgeSpriteId = ScriptRunner::intStack[isp + 5];
                                                        LoginManager::menuBottomFillSpriteId = ScriptRunner::intStack[isp + 6];
                                                        LoginManager::menuSideFillSpriteId = ScriptRunner::intStack[isp + 7];
                                                        LoginManager::menuBottomEdgeSpriteId = ScriptRunner::intStack[isp + 8];
                                                        LoginManager::menuTextColor = ScriptRunner::intStack[isp + 9];
                                                        LoginManager::menuHighlightTextColor = ScriptRunner::intStack[isp + 10];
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
                                                        ScriptRunner::scriptCursorId = ScriptRunner::intStack[isp];
                                                        continue;
                                                    }
                                                    if (opcode == 5427) {
                                                        isp -= 2;
                                                        MiniMap::useCursor = ScriptRunner::intStack[isp];
                                                        MiniMap::examineCursor = ScriptRunner::intStack[isp + 1];
                                                        continue;
                                                    }
                                                } else if (opcode < 5600) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraMoveTo) {
                                                        isp -= 4;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        argIndex = ScriptRunner::intStack[isp + 3];
                                                        int2 = ScriptRunner::intStack[isp + 2];
                                                        int3 = ScriptRunner::intStack[isp + 1];
                                                        Camera::setLockedPosition(false, int2, int3, argIndex, (int1 & 0x3FFF) - Camera::originY, ((int1 >> 14) & 0x3FFF) - Camera::originX);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraPointAt) {
                                                        isp -= 4;
                                                        int3 = ScriptRunner::intStack[isp + 1];
                                                        int1 = ScriptRunner::intStack[isp];
                                                        argIndex = ScriptRunner::intStack[isp + 3];
                                                        int2 = ScriptRunner::intStack[isp + 2];
                                                        Camera::setLockedLookAt(int3, (int1 & 0x3FFF) - Camera::originY, int2, ((int1 >> 14) & 0x3FFF) - Camera::originX, argIndex);
                                                        continue;
                                                    }
                                                    if (opcode == 5502) {
                                                        isp -= 6;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        if (int1 >= 2) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::movePathId = int1;
                                                        int3 = ScriptRunner::intStack[isp + 1];
                                                        if (Camera::cameraPathData[Camera::movePathId].length() >> 1 <= int3 + 1) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::moveSplineIndex = int3;
                                                        Camera::splineProgress = 0;
                                                        Camera::moveSplineSpeedStart = ScriptRunner::intStack[isp + 2];
                                                        Camera::moveSplineSpeedEnd = ScriptRunner::intStack[isp + 3];
                                                        int2 = ScriptRunner::intStack[isp + 4];
                                                        if (int2 >= 2) {
                                                            throw jvm::RuntimeException();
                                                        }
                                                        Camera::lookAtPathId = int2;
                                                        argIndex = ScriptRunner::intStack[isp + 5];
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
                                                        Camera::pitchTarget = (jdouble)ScriptRunner::intStack[isp];
                                                        Camera::yawTarget = (jdouble)ScriptRunner::intStack[isp + 1];
                                                        if (Camera::cameraType == 2) {
                                                            Camera::cameraYaw = jvm::d2i(Camera::yawTarget);
                                                            Camera::cameraPitch = jvm::d2i(Camera::pitchTarget);
                                                        }
                                                        Camera::clampCameraAngle();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraGetVrot) {
                                                        ScriptRunner::intStack[isp++] = jvm::d2i(Camera::pitchTarget);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::cameraGetHrot) {
                                                        ScriptRunner::intStack[isp++] = jvm::d2i(Camera::yawTarget);
                                                        continue;
                                                    }
                                                } else if (opcode < 5700) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::directlogin) {
                                                        ssp -= 2;
                                                        string = ScriptRunner::stringStack[ssp];
                                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                                        isp--;
                                                        int2 = ScriptRunner::intStack[isp];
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
                                                            CreateManager::checkInfo(ScriptRunner::intStack[isp + 2], ScriptRunner::intStack[isp + 3], ScriptRunner::intStack[isp], ScriptRunner::intStack[isp + 1]);
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::sendRequestAccount) {
                                                        ssp--;
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0 && WorldList::step == 0) {
                                                            CreateManager::checkName(ScriptRunner::stringStack[ssp]->encode37());
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::sendCreateAccount) {
                                                        isp -= 4;
                                                        ssp -= 2;
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0 && WorldList::step == 0) {
                                                            CreateManager::createAccount(ScriptRunner::intStack[isp], ScriptRunner::intStack[isp + 3], ScriptRunner::intStack[isp + 1], ScriptRunner::stringStack[ssp + 1], ScriptRunner::stringStack[ssp]->encode37(), ScriptRunner::intStack[isp + 2]);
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
                                                        ScriptRunner::intStack[isp++] = LoginManager::reply;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getWorldswitchTimer) {
                                                        ScriptRunner::intStack[isp++] = LoginManager::hopTime;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getAccountCreateRC) {
                                                        ScriptRunner::intStack[isp++] = CreateManager::reply;
                                                        continue;
                                                    }
                                                    if (opcode == 5610) {
                                                        for (int1 = 0; int1 < 5; int1++) {
                                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq100 = ScriptRunner::stringStack; jint seq101 = ssp++; return seq100[seq101] = CreateManager::suggestedNames.length() > int1 ? CreateManager::suggestedNames[int1]->toTitleCase() : ScriptRunner::EMPTY_STRING; }();
                                                        }
                                                        CreateManager::suggestedNames = nullptr;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDetailedRC) {
                                                        ScriptRunner::intStack[isp++] = LoginManager::disallowResult;
                                                        continue;
                                                    }
                                                } else if (opcode < 6100) {
                                                    if (opcode == 6001) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                                ScriptRunner::refreshGameStateAfterSettingsChange();
                                                            }
                                                        }
                                                        ObjTypeList::clearSprites();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6002) {
                                                        isp--;
                                                        Preferences::setAllVisibleLevels(ScriptRunner::intStack[isp] == 1);
                                                        LocTypeList::clear();
                                                        ScriptRunner::refreshGameStateAfterSettingsChange();
                                                        ScriptRunner::updateRoofRemovalMode();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6003) {
                                                        isp--;
                                                        Preferences::removeRoofsSelectively = ScriptRunner::intStack[isp] == 1;
                                                        ScriptRunner::updateRoofRemovalMode();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6005) {
                                                        isp--;
                                                        Preferences::showGroundDecorations = ScriptRunner::intStack[isp] == 1;
                                                        ScriptRunner::refreshGameStateAfterSettingsChange();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6006) {
                                                        isp--;
                                                        Preferences::highDetailTextures = ScriptRunner::intStack[isp] == 1;
                                                        (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->setLowDetail(!Preferences::highDetailTextures);
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6007) {
                                                        isp--;
                                                        Preferences::manyIdleAnimations = ScriptRunner::intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6008) {
                                                        isp--;
                                                        Preferences::flickeringEffectsOn = ScriptRunner::intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6009) {
                                                        isp--;
                                                        Preferences::manyGroundTextures = ScriptRunner::intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6010) {
                                                        isp--;
                                                        Preferences::characterShadowsOn = ScriptRunner::intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6011) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        Preferences::highDetailLighting = ScriptRunner::intStack[isp] == 1;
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
                                                        ScriptRunner::refreshGameStateAfterSettingsChange();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6014) {
                                                        isp--;
                                                        Preferences::highWaterDetail = ScriptRunner::intStack[isp] == 1;
                                                        if (GlRenderer::enabled) {
                                                            ScriptRunner::refreshGameStateAfterSettingsChange();
                                                        }
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6015) {
                                                        isp--;
                                                        Preferences::fogEnabled = ScriptRunner::intStack[isp] == 1;
                                                        if (GlRenderer::enabled) {
                                                            FogManager::setInstantFade();
                                                        }
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == SmaaMenu::OP_SET) {  // not in Java
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        SmaaMenu::set((int1 < 0) || (int1 > 4) ? platform::Smaa::OFF : (platform::Smaa::Preset)int1);
                                                        continue;
                                                    }
                                                    if (opcode == 6016) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        Preferences::stereo = ScriptRunner::intStack[isp] == 1;
                                                        client::reinitAudio();
                                                        Preferences::write(GameShell::signLink);
                                                        Preferences::sentToServer = false;
                                                        continue;
                                                    }
                                                    if (opcode == 6018) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        ScriptRunner::neverRemoveRoofs = ScriptRunner::intStack[isp] == 1;
                                                        ScriptRunner::updateRoofRemovalMode();
                                                        continue;
                                                    }
                                                    if (opcode == 6023) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        ScriptRunner::intStack[isp++] = boolValue ? 0 : 1;
                                                        continue;
                                                    }
                                                    if (opcode == 6024) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        if ((int1 < 0) || (int1 > 2)) {
                                                            int1 = 0;
                                                        }
                                                        Preferences::windowMode = int1;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                    if (opcode == 6028) {
                                                        isp--;
                                                        Preferences::cursorsEnabled = ScriptRunner::intStack[isp] != 0;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                } else if (opcode < 6200) {
                                                    if (opcode == 6101) {
                                                        ScriptRunner::intStack[isp++] = Preferences::brightness;
                                                        continue;
                                                    }
                                                    if (opcode == 6102) {
                                                        [&]() -> jint { jvm::JArray<jint> seq102 = ScriptRunner::intStack; jint seq103 = isp++; return seq102[seq103] = SceneGraph::allLevelsAreVisible() ? 1 : 0; }();
                                                        continue;
                                                    }
                                                    if (opcode == 6103) {
                                                        ScriptRunner::intStack[isp++] = Preferences::removeRoofsSelectively ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6105) {
                                                        ScriptRunner::intStack[isp++] = Preferences::showGroundDecorations ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6106) {
                                                        ScriptRunner::intStack[isp++] = Preferences::highDetailTextures ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6107) {
                                                        ScriptRunner::intStack[isp++] = Preferences::manyIdleAnimations ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6108) {
                                                        ScriptRunner::intStack[isp++] = Preferences::flickeringEffectsOn ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6109) {
                                                        ScriptRunner::intStack[isp++] = Preferences::manyGroundTextures ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6110) {
                                                        ScriptRunner::intStack[isp++] = Preferences::characterShadowsOn ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6111) {
                                                        ScriptRunner::intStack[isp++] = Preferences::sceneryShadowsType;
                                                        continue;
                                                    }
                                                    if (opcode == 6112) {
                                                        ScriptRunner::intStack[isp++] = Preferences::highDetailLighting ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6114) {
                                                        ScriptRunner::intStack[isp++] = Preferences::highWaterDetail ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6115) {
                                                        ScriptRunner::intStack[isp++] = Preferences::fogEnabled ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == SmaaMenu::OP_GET) {  // not in Java
                                                        ScriptRunner::intStack[isp++] = (jint)platform::Smaa::preset();
                                                        continue;
                                                    }
                                                    if (opcode == SmaaMenu::OP_SUPPORTED) {  // not in Java
                                                        ScriptRunner::intStack[isp++] = SmaaMenu::supported() ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6116) {
                                                        ScriptRunner::intStack[isp++] = Preferences::antiAliasingMode;
                                                        continue;
                                                    }
                                                    if (opcode == 6117) {
                                                        ScriptRunner::intStack[isp++] = Preferences::stereo ? 1 : 0;
                                                        continue;
                                                    }
                                                    if (opcode == 6118) {
                                                        ScriptRunner::intStack[isp++] = Preferences::soundEffectVolume;
                                                        continue;
                                                    }
                                                    if (opcode == 6119) {
                                                        ScriptRunner::intStack[isp++] = Preferences::musicVolume;
                                                        continue;
                                                    }
                                                    if (opcode == 6120) {
                                                        ScriptRunner::intStack[isp++] = Preferences::ambientSoundsVolume;
                                                        continue;
                                                    }
                                                    if (opcode == 6121) {
                                                        if (GlRenderer::enabled) {
                                                            ScriptRunner::intStack[isp++] = GlRenderer::arbMultisampleSupported ? 1 : 0;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6123) {
                                                        [&]() -> jint { jvm::JArray<jint> seq104 = ScriptRunner::intStack; jint seq105 = isp++; return seq104[seq105] = Preferences::getParticleSetting(); }();
                                                        continue;
                                                    }
                                                    if (opcode == 6124) {
                                                        ScriptRunner::intStack[isp++] = Preferences::windowMode;
                                                        continue;
                                                    }
                                                    if (opcode == 6128) {
                                                        ScriptRunner::intStack[isp++] = Preferences::cursorsEnabled ? 1 : 0;
                                                        continue;
                                                    }
                                                } else if (opcode < 6300) {
                                                    if (opcode == 6200) {
                                                        isp -= 2;
                                                        ScriptRunner::nearZoom = (jshort)ScriptRunner::intStack[isp];
                                                        if (ScriptRunner::nearZoom <= 0) {
                                                            ScriptRunner::nearZoom = (jshort)256;
                                                        }
                                                        ScriptRunner::farZoom = (jshort)ScriptRunner::intStack[isp + 1];
                                                        if (ScriptRunner::farZoom <= 0) {
                                                            ScriptRunner::farZoom = (jshort)205;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6201) {
                                                        isp -= 2;
                                                        ScriptRunner::minViewDistance = (jshort)ScriptRunner::intStack[isp];
                                                        if (ScriptRunner::minViewDistance <= 0) {
                                                            ScriptRunner::minViewDistance = (jshort)256;
                                                        }
                                                        ScriptRunner::maxViewDistance = (jshort)ScriptRunner::intStack[isp + 1];
                                                        if (ScriptRunner::maxViewDistance <= 0) {
                                                            ScriptRunner::maxViewDistance = (jshort)320;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6202) {
                                                        isp -= 4;
                                                        ScriptRunner::minZoom = (jshort)ScriptRunner::intStack[isp];
                                                        if (ScriptRunner::minZoom <= 0) {
                                                            ScriptRunner::minZoom = (jshort)1;
                                                        }
                                                        ScriptRunner::maxZoom = (jshort)ScriptRunner::intStack[isp + 1];
                                                        if (ScriptRunner::maxZoom <= 0) {
                                                            ScriptRunner::maxZoom = (jshort)32767;
                                                        } else if (ScriptRunner::minZoom > ScriptRunner::maxZoom) {
                                                            ScriptRunner::maxZoom = ScriptRunner::minZoom;
                                                        }
                                                        ScriptRunner::minFov = (jshort)ScriptRunner::intStack[isp + 2];
                                                        if (ScriptRunner::minFov <= 0) {
                                                            ScriptRunner::minFov = (jshort)1;
                                                        }
                                                        ScriptRunner::maxFov = (jshort)ScriptRunner::intStack[isp + 3];
                                                        if (ScriptRunner::maxFov <= 0) {
                                                            ScriptRunner::maxFov = (jshort)32767;
                                                        } else if (ScriptRunner::maxFov < ScriptRunner::minFov) {
                                                            ScriptRunner::maxFov = ScriptRunner::minFov;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == 6203) {
                                                        ScriptRunner::calculateViewportBounds(InterfaceList::gameViewportComponent->width, 0, InterfaceList::gameViewportComponent->height, 0, false);
                                                        ScriptRunner::intStack[isp++] = ScriptRunner::viewportWidth;
                                                        ScriptRunner::intStack[isp++] = ScriptRunner::viewportHeight;
                                                        continue;
                                                    }
                                                    if (opcode == 6204) {
                                                        ScriptRunner::intStack[isp++] = (jint)ScriptRunner::minViewDistance;
                                                        ScriptRunner::intStack[isp++] = (jint)ScriptRunner::maxViewDistance;
                                                        continue;
                                                    }
                                                    if (opcode == 6205) {
                                                        ScriptRunner::intStack[isp++] = (jint)ScriptRunner::nearZoom;
                                                        ScriptRunner::intStack[isp++] = (jint)ScriptRunner::farZoom;
                                                        continue;
                                                    }
                                                } else if (opcode < 6400) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getMinute) {
                                                        [&]() -> jint { jvm::JArray<jint> seq106 = ScriptRunner::intStack; jint seq107 = isp++; return seq106[seq107] = (jint)(MonotonicClock::currentTimeMillis() / INT64_C(60000)); }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getCurrentDaysSinceLaunch) {
                                                        [&]() -> jint { jvm::JArray<jint> seq108 = ScriptRunner::intStack; jint seq109 = isp++; return seq108[seq109] = (jint)(MonotonicClock::currentTimeMillis() / INT64_C(86400000)) - 11745; }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getDaysSinceLaunch) {
                                                        isp -= 3;
                                                        int2 = ScriptRunner::intStack[isp + 2];
                                                        int3 = ScriptRunner::intStack[isp + 1];
                                                        int1 = ScriptRunner::intStack[isp];
                                                        ScriptRunner::aCalendar2->clear();
                                                        ScriptRunner::aCalendar2->set(jext::java_util_Calendar::HOUR_OF_DAY, 12);
                                                        ScriptRunner::aCalendar2->set(int2, int3, int1);
                                                        [&]() -> jint { jvm::JArray<jint> seq110 = ScriptRunner::intStack; jint seq111 = isp++; return seq110[seq111] = (jint)(ScriptRunner::aCalendar2->getTime()->getTime() / INT64_C(86400000)) - 11745; }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getYear) {
                                                        ScriptRunner::aCalendar2->clear();
                                                        ScriptRunner::aCalendar2->setTime(jvm::jnew<jext::java_util_Date>(MonotonicClock::currentTimeMillis()));
                                                        [&]() -> jint { jvm::JArray<jint> seq112 = ScriptRunner::intStack; jint seq113 = isp++; return seq112[seq113] = ScriptRunner::aCalendar2->get(jext::java_util_Calendar::YEAR); }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::isLeapYear) {
                                                        boolValue = true;
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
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
                                                        ScriptRunner::intStack[isp++] = boolValue ? 1 : 0;
                                                        continue;
                                                    }
                                                } else if (opcode < 6500) {
                                                    if (opcode == ScriptRunner::Cs2Opcodes::canShowVideoAd) {
                                                        [&]() -> jint { jvm::JArray<jint> seq114 = ScriptRunner::intStack; jint seq115 = isp++; return seq114[seq115] = client::showVideoAd() ? 1 : 0; }();
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::isShowingVideoAd) {
                                                        [&]() -> jint { jvm::JArray<jint> seq116 = ScriptRunner::intStack; jint seq117 = isp++; return seq116[seq117] = ScriptRunner::isShowingVideoAd() ? 1 : 0; }();
                                                        continue;
                                                    }
                                                } else if (opcode < 6600) {
                                                    if (opcode == 6500) {
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0) {
                                                            [&]() -> jint { jvm::JArray<jint> seq118 = ScriptRunner::intStack; jint seq119 = isp++; return seq118[seq119] = WorldList::fetch() == -1 ? 0 : 1; }();
                                                            continue;
                                                        }
                                                        ScriptRunner::intStack[isp++] = 1;
                                                        continue;
                                                    }
                                                    jvm::Ref<WorldInfo> worldInfo;
                                                    jvm::Ref<World> world;
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getFirstWorldData) {
                                                        world = WorldList::getFirstWorld();
                                                        if (world == nullptr) {
                                                            ScriptRunner::intStack[isp++] = -1;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = world->id;
                                                            ScriptRunner::intStack[isp++] = world->flags;
                                                            ScriptRunner::stringStack[ssp++] = world->activity;
                                                            worldInfo = world->getWorldInfo();
                                                            ScriptRunner::intStack[isp++] = worldInfo->flag;
                                                            ScriptRunner::stringStack[ssp++] = worldInfo->name;
                                                            ScriptRunner::intStack[isp++] = world->players;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getNextWorldData) {
                                                        world = WorldList::getNextWorld();
                                                        if (world == nullptr) {
                                                            ScriptRunner::intStack[isp++] = -1;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = world->id;
                                                            ScriptRunner::intStack[isp++] = world->flags;
                                                            ScriptRunner::stringStack[ssp++] = world->activity;
                                                            worldInfo = world->getWorldInfo();
                                                            ScriptRunner::intStack[isp++] = worldInfo->flag;
                                                            ScriptRunner::stringStack[ssp++] = worldInfo->name;
                                                            ScriptRunner::intStack[isp++] = world->players;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setWorldHost) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        if (client::gameState == 10 && LoginManager::hopStep == 0 && LoginManager::step == 0 && CreateManager::step == 0) {
                                                            [&]() -> jint { jvm::JArray<jint> seq120 = ScriptRunner::intStack; jint seq121 = isp++; return seq120[seq121] = WorldList::hopWorld(int1) ? 1 : 0; }();
                                                            continue;
                                                        }
                                                        ScriptRunner::intStack[isp++] = 0;
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::setLastWorld) {
                                                        isp--;
                                                        Preferences::lastWorldId = ScriptRunner::intStack[isp];
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::getLastWorld) {
                                                        ScriptRunner::intStack[isp++] = Preferences::lastWorldId;
                                                        continue;
                                                    }
                                                    if (opcode == 6506) {
                                                        isp--;
                                                        int1 = ScriptRunner::intStack[isp];
                                                        jvm::Ref<World> selectedWorld = ScriptRunner::getWorld(int1);
                                                        if (selectedWorld == nullptr) {
                                                            ScriptRunner::intStack[isp++] = -1;
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                            ScriptRunner::stringStack[ssp++] = ScriptRunner::EMPTY_STRING;
                                                            ScriptRunner::intStack[isp++] = 0;
                                                        } else {
                                                            ScriptRunner::intStack[isp++] = selectedWorld->flags;
                                                            ScriptRunner::stringStack[ssp++] = selectedWorld->activity;
                                                            jvm::Ref<WorldInfo> selectedWorldInfo = selectedWorld->getWorldInfo();
                                                            ScriptRunner::intStack[isp++] = selectedWorldInfo->flag;
                                                            ScriptRunner::stringStack[ssp++] = selectedWorldInfo->name;
                                                            ScriptRunner::intStack[isp++] = selectedWorld->players;
                                                        }
                                                        continue;
                                                    }
                                                    if (opcode == ScriptRunner::Cs2Opcodes::sortWorldList) {
                                                        isp -= 4;
                                                        int2 = ScriptRunner::intStack[isp + 2];
                                                        int1 = ScriptRunner::intStack[isp];
                                                        found = ScriptRunner::intStack[isp + 3] == 1;
                                                        boolValue = ScriptRunner::intStack[isp + 1] == 1;
                                                        WorldList::sortWorldList(int2, boolValue, int1, found);
                                                        continue;
                                                    }
                                                } else if (opcode < 6700) {
                                                    if (opcode == 6600) {
                                                        isp--;
                                                        Preferences::keyboardCameraEnabled = ScriptRunner::intStack[isp] == 1;
                                                        Preferences::write(GameShell::signLink);
                                                        continue;
                                                    }
                                                    if (opcode == 6601) {
                                                        ScriptRunner::intStack[isp++] = Preferences::keyboardCameraEnabled ? 1 : 0;
                                                        continue;
                                                    }
                                                }
                                            }
                                        } else if (opcode == ScriptRunner::Cs2Opcodes::getStructParam) {
                                            isp -= 2;
                                            int1 = ScriptRunner::intStack[isp];
                                            int3 = ScriptRunner::intStack[isp + 1];
                                            paramType = ParamTypeList::get(int3);
                                            if (paramType->isString()) {
                                                [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq122 = ScriptRunner::stringStack; jint seq123 = ssp++; return seq122[seq123] = StructTypeList::get(int1)->getParam(paramType->defaultString, int3); }();
                                            } else {
                                                [&]() -> jint { jvm::JArray<jint> seq124 = ScriptRunner::intStack; jint seq125 = isp++; return seq124[seq125] = StructTypeList::get(int1)->getParam(int3, paramType->defaultInt); }();
                                            }
                                            continue;
                                        }
                                    } else if (opcode == ScriptRunner::Cs2Opcodes::getLocParam) {
                                        isp -= 2;
                                        int3 = ScriptRunner::intStack[isp + 1];
                                        int1 = ScriptRunner::intStack[isp];
                                        paramType = ParamTypeList::get(int3);
                                        if (paramType->isString()) {
                                            [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq126 = ScriptRunner::stringStack; jint seq127 = ssp++; return seq126[seq127] = LocTypeList::get(int1)->getParam(paramType->defaultString, int3); }();
                                        } else {
                                            [&]() -> jint { jvm::JArray<jint> seq128 = ScriptRunner::intStack; jint seq129 = isp++; return seq128[seq129] = LocTypeList::get(int1)->getParam(paramType->defaultInt, int3); }();
                                        }
                                        continue;
                                    }
                                } else {
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatInt) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq130 = ScriptRunner::stringStack; jint seq131 = ssp++; return seq130[seq131] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{string, JagString::parseInt(int3)}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatString) {
                                        ssp -= 2;
                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                        string = ScriptRunner::stringStack[ssp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq132 = ScriptRunner::stringStack; jint seq133 = ssp++; return seq132[seq133] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{string, str1}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatSignedInt) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq134 = ScriptRunner::stringStack; jint seq135 = ssp++; return seq134[seq135] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{string, JagString::parseIntTrue(int3)}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::toLowerStr) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq136 = ScriptRunner::stringStack; jint seq137 = ssp++; return seq136[seq137] = string->toLowerCase(); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::timeToStr) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        jlong millis = (jlong)int1 * INT64_C(86400000) + INT64_C(1014768000000);
                                        ScriptRunner::aCalendar2->setTime(jvm::jnew<jext::java_util_Date>(millis));
                                        argIndex = ScriptRunner::aCalendar2->get(jext::java_util_Calendar::DATE);
                                        c = ScriptRunner::aCalendar2->get(jext::java_util_Calendar::MONTH);
                                        j = ScriptRunner::aCalendar2->get(jext::java_util_Calendar::YEAR);
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq138 = ScriptRunner::stringStack; jint seq139 = ssp++; return seq138[seq139] = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{JagString::parseInt(argIndex), ScriptRunner::DASH, DateUtil::SCRIPT_MONTHS[c], ScriptRunner::DASH, JagString::parseInt(j)}); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::strForGender) {
                                        ssp -= 2;
                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                        string = ScriptRunner::stringStack[ssp];
                                        if (PlayerList::self->appearance != nullptr && PlayerList::self->appearance->gender) {
                                            ScriptRunner::stringStack[ssp++] = str1;
                                            continue;
                                        }
                                        ScriptRunner::stringStack[ssp++] = string;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::parseInt) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq140 = ScriptRunner::stringStack; jint seq141 = ssp++; return seq140[seq141] = JagString::parseInt(int1); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::compare) {
                                        ssp -= 2;
                                        [&]() -> jint { jvm::JArray<jint> seq142 = ScriptRunner::intStack; jint seq143 = isp++; return seq142[seq143] = ScriptRunner::stringStack[ssp]->compare(ScriptRunner::stringStack[ssp + 1]); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getLineCount) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        isp -= 2;
                                        int2 = ScriptRunner::intStack[isp + 1];
                                        int3 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq144 = ScriptRunner::intStack; jint seq145 = isp++; return seq144[seq145] = FontMetricsList::get(int2)->getParagraphLineCount(string, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::getMaxLineWidth) {
                                        isp -= 2;
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        int2 = ScriptRunner::intStack[isp + 1];
                                        int3 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq146 = ScriptRunner::intStack; jint seq147 = isp++; return seq146[seq147] = FontMetricsList::get(int2)->getMaxLineWidth(string, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::chooseString) {
                                        ssp -= 2;
                                        string = ScriptRunner::stringStack[ssp];
                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                        isp--;
                                        if (ScriptRunner::intStack[isp] == 1) {
                                            ScriptRunner::stringStack[ssp++] = string;
                                        } else {
                                            ScriptRunner::stringStack[ssp++] = str1;
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::escape) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq148 = ScriptRunner::stringStack; jint seq149 = ssp++; return seq148[seq149] = Font::escape(string); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::concatChar) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        if (int3 == -1) {
                                            throw jvm::RuntimeException(jvm::String("null char"));
                                        }
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq150 = ScriptRunner::stringStack; jint seq151 = ssp++; return seq150[seq151] = string->concatChar(int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isValidChar) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = CharUtils::isValidChar(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isAlphaNumeric) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = CharUtils::isLetterOrDigit(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isLetter) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = CharUtils::isLetter(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::isDigit) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = CharUtils::isDigit(int1) ? 1 : 0;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::length) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        if (string == nullptr) {
                                            ScriptRunner::intStack[isp++] = 0;
                                        } else {
                                            [&]() -> jint { jvm::JArray<jint> seq152 = ScriptRunner::intStack; jint seq153 = isp++; return seq152[seq153] = string->length(); }();
                                        }
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::substr) {
                                        isp -= 2;
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        int3 = ScriptRunner::intStack[isp];
                                        int2 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq154 = ScriptRunner::stringStack; jint seq155 = ssp++; return seq154[seq155] = string->substring(int2, int3); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::removeTags) {
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        str1 = JagString::allocate(string->length());
                                        jboolean inTag = false;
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
                                        ScriptRunner::stringStack[ssp++] = str1;
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::indexOfChar) {
                                        isp -= 2;
                                        ssp--;
                                        string = ScriptRunner::stringStack[ssp];
                                        int3 = ScriptRunner::intStack[isp];
                                        int2 = ScriptRunner::intStack[isp + 1];
                                        [&]() -> jint { jvm::JArray<jint> seq156 = ScriptRunner::intStack; jint seq157 = isp++; return seq156[seq157] = string->indexOf(int3, int2); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::indexOfStr) {
                                        ssp -= 2;
                                        string = ScriptRunner::stringStack[ssp];
                                        str1 = ScriptRunner::stringStack[ssp + 1];
                                        isp--;
                                        int2 = ScriptRunner::intStack[isp];
                                        [&]() -> jint { jvm::JArray<jint> seq158 = ScriptRunner::intStack; jint seq159 = isp++; return seq158[seq159] = string->indexOf(str1, int2); }();
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::toLower) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = CharUtils::toLowerCase(int1);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::toUpper) {
                                        isp--;
                                        int1 = ScriptRunner::intStack[isp];
                                        ScriptRunner::intStack[isp++] = CharUtils::toUpperCase(int1);
                                        continue;
                                    }
                                    if (opcode == ScriptRunner::Cs2Opcodes::formatNumber) {
                                        isp--;
                                        boolResult = ScriptRunner::intStack[isp] != 0;
                                        isp--;
                                        int3 = ScriptRunner::intStack[isp];
                                        [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq160 = ScriptRunner::stringStack; jint seq161 = ssp++; return seq160[seq161] = StringUtils::formatNumber(client::language, boolResult, 0, (jlong)int3); }();
                                        continue;
                                    }
                                }
                            }
                        } else {
                            if (opcode < 2000) {
                                component = useActiveComponent1 ? ScriptRunner::staticActiveComponent1 : ScriptRunner::staticActiveComponent2;
                            } else {
                                isp--;
                                component = InterfaceList::getComponent(ScriptRunner::intStack[isp]);
                                opcode -= 1000;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setPosition) {
                                isp -= 4;
                                component->baseX = ScriptRunner::intStack[isp];
                                component->baseY = ScriptRunner::intStack[isp + 1];
                                int2 = ScriptRunner::intStack[isp + 3];
                                if (int2 < 0) {
                                    int2 = 0;
                                } else if (int2 > 5) {
                                    int2 = 5;
                                }
                                int3 = ScriptRunner::intStack[isp + 2];
                                if (int3 < 0) {
                                    int3 = 0;
                                } else if (int3 > 5) {
                                    int3 = 5;
                                }
                                component->xMode = (jbyte)int2;
                                component->yMode = (jbyte)int3;
                                InterfaceList::redraw(component);
                                InterfaceList::update(component);
                                if (component->createdComponentId == -1) {
                                    DelayedStateChange::setComponentPositionClient(component->id);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setSize) {
                                isp -= 4;
                                component->baseWidth = ScriptRunner::intStack[isp];
                                component->baseHeight = ScriptRunner::intStack[isp + 1];
                                component->modelViewportWidth = 0;
                                component->modelViewportHeight = 0;
                                int3 = ScriptRunner::intStack[isp + 2];
                                int2 = ScriptRunner::intStack[isp + 3];
                                if (int2 < 0) {
                                    int2 = 0;
                                } else if (int2 > 4) {
                                    int2 = 4;
                                }
                                component->dynamicHeightValue = (jbyte)int2;
                                if (int3 < 0) {
                                    int3 = 0;
                                } else if (int3 > 4) {
                                    int3 = 4;
                                }
                                component->dynamicWidthValue = (jbyte)int3;
                                InterfaceList::redraw(component);
                                InterfaceList::update(component);
                                if (component->type == 0) {
                                    InterfaceList::layoutComponent(component, false);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setHidden) {
                                isp--;
                                boolValue = ScriptRunner::intStack[isp] == 1;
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
                                component->aspectWidth = ScriptRunner::intStack[isp];
                                component->aspectHeight = ScriptRunner::intStack[isp + 1];
                                InterfaceList::redraw(component);
                                InterfaceList::update(component);
                                if (component->type == 0) {
                                    InterfaceList::layoutComponent(component, false);
                                }
                                continue;
                            }
                            if (opcode == ScriptRunner::Cs2Opcodes::setNoClickThrough) {
                                isp--;
                                component->noClickThrough = ScriptRunner::intStack[isp] == 1;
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
                Chat::add(ScriptRunner::EMPTY_STRING, 0, ScriptRunner::CS_ERROR);
            }
            TracingException::report(jvm::String("CS2 - scr:") + jvm::str(script->key) + jvm::String(" op:") + jvm::str(op), ex);
        } else {
            jvm::Ref<JagString> str = JagString::allocate(30);
            str->appendString(ScriptRunner::ERROR_IN)->appendString(script->name);
            for (cycles = ScriptRunner::fp - 1; cycles >= 0; cycles--) {
                str->appendString(ScriptRunner::ERROR_VIA)->appendString(ScriptRunner::callStack[cycles]->script->name);
            }
            if (op == 40) {
                cycles = intOperands[pc];
                [&]() -> jvm::Ref<JagString> { jvm::Ref<JagString> seq162 = str->appendString(ScriptRunner::ERROR_NONEXISTENT_GOSUB); return seq162->appendString(JagString::parseInt(cycles)); }();
            }
            if (client::modeWhere != 0) {
                Chat::add(ScriptRunner::EMPTY_STRING, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{ScriptRunner::CLIENTSCRIPT_ERROR, script->name}));
            }
            TracingException::report(jvm::String("CS2 - scr:") + jvm::str(script->key) + jvm::String(" op:") + jvm::str(op) + jvm::newStringLatin1(str->toByteArray()), ex);
        }
    }
}

// client!gi.a (ILclient!jl;)V
void ScriptRunner::run(jvm::Ref<HookRequest> request) {
    ScriptRunner::run(200000, request);
}

// static initializers, in Java's textual order
void ScriptRunner::clinit() {
    stringStack = jvm::JArray<jvm::Ref<JagString> >(1000);
    intStack = jvm::JArray<jint>(1000);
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
    globalArrayLengths = jvm::JArray<jint>(5);
    globalArrays = jvm::newArray2D<jint>(5, 5000);
    ERROR_IN = JagString::parse(jvm::String("(U0a )2 in: "));
    SPACE = JagString::parse(jvm::String(" "));
    SLASH = JagString::parse(jvm::String(")4"));
    WWW = JagString::parse(jvm::String("www"));
    WWW_QA = JagString::parse(jvm::String("www)2wtqa"));
    PARAM_SETTINGS = JagString::parse(jvm::String(")4p="));
    HTTP_PREFIX = JagString::parse(jvm::String("http:)4)4"));
    DOMAIN_LANG = JagString::parse(jvm::String(")3runescape)3com)4l="));
    PARAM_AFFILIATE = JagString::parse(jvm::String(")4a="));
    tileEntityCounts = jvm::newArray2D<jint>(104, 104);
    DASH = JagString::parse(jvm::String(")2"));
    SHOWING_VIDEO_AD = JagString::parse(jvm::String("showingVideoAd"));
    ERROR_NONEXISTENT_GOSUB = JagString::parse(jvm::String("(U0a )2 non)2existant gosub script)2num: "));
    BR_TAG = JagString::parse(jvm::String("<br>"));
    roofGroupMinX = jvm::JArray<jint>(8);
    roofGroupMaxX = jvm::JArray<jint>(8);
    roofGroupMinZ = jvm::JArray<jint>(8);
    roofGroupMaxZ = jvm::JArray<jint>(8);
    roofGroupMaxHeight = jvm::JArray<jint>(8);
}


// ---- ScriptRunner.Cs2Opcodes -----------------------------------------------

constexpr jint ScriptRunner::Cs2Opcodes::setPosition;
constexpr jint ScriptRunner::Cs2Opcodes::setSize;
constexpr jint ScriptRunner::Cs2Opcodes::setHidden;
constexpr jint ScriptRunner::Cs2Opcodes::setAspect;
constexpr jint ScriptRunner::Cs2Opcodes::setNoClickThrough;
constexpr jint ScriptRunner::Cs2Opcodes::setScrollPos;
constexpr jint ScriptRunner::Cs2Opcodes::setTrans;
constexpr jint ScriptRunner::Cs2Opcodes::setLineWid;
constexpr jint ScriptRunner::Cs2Opcodes::setSprite;
constexpr jint ScriptRunner::Cs2Opcodes::set2DAngle;
constexpr jint ScriptRunner::Cs2Opcodes::setSpriteTiling;
constexpr jint ScriptRunner::Cs2Opcodes::setModel;
constexpr jint ScriptRunner::Cs2Opcodes::set3DRotation;
constexpr jint ScriptRunner::Cs2Opcodes::setAnimation;
constexpr jint ScriptRunner::Cs2Opcodes::setModelOrthog;
constexpr jint ScriptRunner::Cs2Opcodes::setText;
constexpr jint ScriptRunner::Cs2Opcodes::setFont;
constexpr jint ScriptRunner::Cs2Opcodes::setTextAlignment;
constexpr jint ScriptRunner::Cs2Opcodes::setTextAntiMacro;
constexpr jint ScriptRunner::Cs2Opcodes::setOutlineThickness;
constexpr jint ScriptRunner::Cs2Opcodes::setShadowColor;
constexpr jint ScriptRunner::Cs2Opcodes::setVFlip;
constexpr jint ScriptRunner::Cs2Opcodes::setHFlip;
constexpr jint ScriptRunner::Cs2Opcodes::setScrollMax;
constexpr jint ScriptRunner::Cs2Opcodes::setAlpha;
constexpr jint ScriptRunner::Cs2Opcodes::set3DViewDistance;
constexpr jint ScriptRunner::Cs2Opcodes::setItem;
constexpr jint ScriptRunner::Cs2Opcodes::setNpcHead;
constexpr jint ScriptRunner::Cs2Opcodes::setPlayerHead;
constexpr jint ScriptRunner::Cs2Opcodes::setPlayerFull;
constexpr jint ScriptRunner::Cs2Opcodes::setItemNoNum;
constexpr jint ScriptRunner::Cs2Opcodes::getX;
constexpr jint ScriptRunner::Cs2Opcodes::getY;
constexpr jint ScriptRunner::Cs2Opcodes::getWidth;
constexpr jint ScriptRunner::Cs2Opcodes::getHeight;
constexpr jint ScriptRunner::Cs2Opcodes::getHidden;
constexpr jint ScriptRunner::Cs2Opcodes::getLayer;
constexpr jint ScriptRunner::Cs2Opcodes::addPercent;
constexpr jint ScriptRunner::Cs2Opcodes::flagBit;
constexpr jint ScriptRunner::Cs2Opcodes::unflagBit;
constexpr jint ScriptRunner::Cs2Opcodes::isBitFlagged;
constexpr jint ScriptRunner::Cs2Opcodes::mod;
constexpr jint ScriptRunner::Cs2Opcodes::pow;
constexpr jint ScriptRunner::Cs2Opcodes::root;
constexpr jint ScriptRunner::Cs2Opcodes::bitAnd;
constexpr jint ScriptRunner::Cs2Opcodes::bitOr;
constexpr jint ScriptRunner::Cs2Opcodes::min_;
constexpr jint ScriptRunner::Cs2Opcodes::max_;
constexpr jint ScriptRunner::Cs2Opcodes::multiplyDivide;
constexpr jint ScriptRunner::Cs2Opcodes::concatInt;
constexpr jint ScriptRunner::Cs2Opcodes::concatString;
constexpr jint ScriptRunner::Cs2Opcodes::concatSignedInt;
constexpr jint ScriptRunner::Cs2Opcodes::toLowerStr;
constexpr jint ScriptRunner::Cs2Opcodes::timeToStr;
constexpr jint ScriptRunner::Cs2Opcodes::strForGender;
constexpr jint ScriptRunner::Cs2Opcodes::parseInt;
constexpr jint ScriptRunner::Cs2Opcodes::compare;
constexpr jint ScriptRunner::Cs2Opcodes::getLineCount;
constexpr jint ScriptRunner::Cs2Opcodes::getMaxLineWidth;
constexpr jint ScriptRunner::Cs2Opcodes::chooseString;
constexpr jint ScriptRunner::Cs2Opcodes::escape;
constexpr jint ScriptRunner::Cs2Opcodes::concatChar;
constexpr jint ScriptRunner::Cs2Opcodes::isValidChar;
constexpr jint ScriptRunner::Cs2Opcodes::isAlphaNumeric;
constexpr jint ScriptRunner::Cs2Opcodes::isLetter;
constexpr jint ScriptRunner::Cs2Opcodes::isDigit;
constexpr jint ScriptRunner::Cs2Opcodes::length;
constexpr jint ScriptRunner::Cs2Opcodes::substr;
constexpr jint ScriptRunner::Cs2Opcodes::removeTags;
constexpr jint ScriptRunner::Cs2Opcodes::indexOfChar;
constexpr jint ScriptRunner::Cs2Opcodes::indexOfStr;
constexpr jint ScriptRunner::Cs2Opcodes::toLower;
constexpr jint ScriptRunner::Cs2Opcodes::toUpper;
constexpr jint ScriptRunner::Cs2Opcodes::formatNumber;
constexpr jint ScriptRunner::Cs2Opcodes::itemIsMembers;
constexpr jint ScriptRunner::Cs2Opcodes::itemAttribute;
constexpr jint ScriptRunner::Cs2Opcodes::searchItem;
constexpr jint ScriptRunner::Cs2Opcodes::getLocParam;
constexpr jint ScriptRunner::Cs2Opcodes::getStructParam;
constexpr jint ScriptRunner::Cs2Opcodes::getPublicChatSetting;
constexpr jint ScriptRunner::Cs2Opcodes::setChatSettings;
constexpr jint ScriptRunner::Cs2Opcodes::getPrivateChatSetting;
constexpr jint ScriptRunner::Cs2Opcodes::canShowVideoAd;
constexpr jint ScriptRunner::Cs2Opcodes::isShowingVideoAd;
constexpr jint ScriptRunner::Cs2Opcodes::getFirstWorldData;
constexpr jint ScriptRunner::Cs2Opcodes::getNextWorldData;
constexpr jint ScriptRunner::Cs2Opcodes::setWorldHost;
constexpr jint ScriptRunner::Cs2Opcodes::setLastWorld;
constexpr jint ScriptRunner::Cs2Opcodes::getLastWorld;
constexpr jint ScriptRunner::Cs2Opcodes::sortWorldList;
constexpr jint ScriptRunner::Cs2Opcodes::setChild;
constexpr jint ScriptRunner::Cs2Opcodes::setChild2;
constexpr jint ScriptRunner::Cs2Opcodes::setBaseIdkit;
constexpr jint ScriptRunner::Cs2Opcodes::setBaseColor;
constexpr jint ScriptRunner::Cs2Opcodes::setFemale;
constexpr jint ScriptRunner::Cs2Opcodes::setRGB;
constexpr jint ScriptRunner::Cs2Opcodes::setFilled;
constexpr jint ScriptRunner::Cs2Opcodes::setContextMenuOption;
constexpr jint ScriptRunner::Cs2Opcodes::setDraggable;
constexpr jint ScriptRunner::Cs2Opcodes::setDragRenderBehaviour;
constexpr jint ScriptRunner::Cs2Opcodes::setDragDeadZone;
constexpr jint ScriptRunner::Cs2Opcodes::setDragDeadTime;
constexpr jint ScriptRunner::Cs2Opcodes::setOptionBase;
constexpr jint ScriptRunner::Cs2Opcodes::setTargetVerb;
constexpr jint ScriptRunner::Cs2Opcodes::hookMousePress;
constexpr jint ScriptRunner::Cs2Opcodes::hookDraggedOver;
constexpr jint ScriptRunner::Cs2Opcodes::hookMouseRelease;
constexpr jint ScriptRunner::Cs2Opcodes::hookMouseEnter;
constexpr jint ScriptRunner::Cs2Opcodes::hookMouseExit;
constexpr jint ScriptRunner::Cs2Opcodes::hookDragStart;
constexpr jint ScriptRunner::Cs2Opcodes::hookUseWith;
constexpr jint ScriptRunner::Cs2Opcodes::hookVARP;
constexpr jint ScriptRunner::Cs2Opcodes::hookFrame;
constexpr jint ScriptRunner::Cs2Opcodes::hookOptionClick;
constexpr jint ScriptRunner::Cs2Opcodes::hookDragRelease;
constexpr jint ScriptRunner::Cs2Opcodes::hookDrag;
constexpr jint ScriptRunner::Cs2Opcodes::hookMouseHover;
constexpr jint ScriptRunner::Cs2Opcodes::hookContainer;
constexpr jint ScriptRunner::Cs2Opcodes::hookSkill;
constexpr jint ScriptRunner::Cs2Opcodes::hookOnUse;
constexpr jint ScriptRunner::Cs2Opcodes::hookScroll;
constexpr jint ScriptRunner::Cs2Opcodes::hookMsg;
constexpr jint ScriptRunner::Cs2Opcodes::hookKey;
constexpr jint ScriptRunner::Cs2Opcodes::hookFriendList;
constexpr jint ScriptRunner::Cs2Opcodes::hookClanList;
constexpr jint ScriptRunner::Cs2Opcodes::hookMiscData;
constexpr jint ScriptRunner::Cs2Opcodes::hookDialogAbort;
constexpr jint ScriptRunner::Cs2Opcodes::hookWidgetsOpenClose;
constexpr jint ScriptRunner::Cs2Opcodes::hookGEUpdate;
constexpr jint ScriptRunner::Cs2Opcodes::hookMinimapUnlock;
constexpr jint ScriptRunner::Cs2Opcodes::hookResize;
constexpr jint ScriptRunner::Cs2Opcodes::hookVARC;
constexpr jint ScriptRunner::Cs2Opcodes::hookSTRING;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollX;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollY;
constexpr jint ScriptRunner::Cs2Opcodes::getText;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollMaxH;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollMaxV;
constexpr jint ScriptRunner::Cs2Opcodes::get3DDistance;
constexpr jint ScriptRunner::Cs2Opcodes::getRotateX;
constexpr jint ScriptRunner::Cs2Opcodes::getRotateZ;
constexpr jint ScriptRunner::Cs2Opcodes::getRotateY;
constexpr jint ScriptRunner::Cs2Opcodes::getAlpha;
constexpr jint ScriptRunner::Cs2Opcodes::getModelXOffset;
constexpr jint ScriptRunner::Cs2Opcodes::getModelYOffset;
constexpr jint ScriptRunner::Cs2Opcodes::getSpriteId;
constexpr jint ScriptRunner::Cs2Opcodes::getItemId;
constexpr jint ScriptRunner::Cs2Opcodes::getItemAmt;
constexpr jint ScriptRunner::Cs2Opcodes::getChildId;
constexpr jint ScriptRunner::Cs2Opcodes::getTargetMask;
constexpr jint ScriptRunner::Cs2Opcodes::getOption;
constexpr jint ScriptRunner::Cs2Opcodes::getOptionBase;
constexpr jint ScriptRunner::Cs2Opcodes::getX2;
constexpr jint ScriptRunner::Cs2Opcodes::getY2;
constexpr jint ScriptRunner::Cs2Opcodes::getWidth2;
constexpr jint ScriptRunner::Cs2Opcodes::getHeight2;
constexpr jint ScriptRunner::Cs2Opcodes::isHidden2;
constexpr jint ScriptRunner::Cs2Opcodes::getLayer2;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollX2;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollY2;
constexpr jint ScriptRunner::Cs2Opcodes::getText2;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollMaxH2;
constexpr jint ScriptRunner::Cs2Opcodes::getScrollMaxV2;
constexpr jint ScriptRunner::Cs2Opcodes::get3DDistance2;
constexpr jint ScriptRunner::Cs2Opcodes::getRotateX2;
constexpr jint ScriptRunner::Cs2Opcodes::getRotateZ2;
constexpr jint ScriptRunner::Cs2Opcodes::getRotateY2;
constexpr jint ScriptRunner::Cs2Opcodes::getAlpha2;
constexpr jint ScriptRunner::Cs2Opcodes::getModelXOffset2;
constexpr jint ScriptRunner::Cs2Opcodes::getModelYOffset2;
constexpr jint ScriptRunner::Cs2Opcodes::getSpriteId2;
constexpr jint ScriptRunner::Cs2Opcodes::getItemId2;
constexpr jint ScriptRunner::Cs2Opcodes::getItemAmt2;
constexpr jint ScriptRunner::Cs2Opcodes::hasChild;
constexpr jint ScriptRunner::Cs2Opcodes::nextChild;
constexpr jint ScriptRunner::Cs2Opcodes::hasChildModal;
constexpr jint ScriptRunner::Cs2Opcodes::hasChildOverlay;
constexpr jint ScriptRunner::Cs2Opcodes::getTargetMask2;
constexpr jint ScriptRunner::Cs2Opcodes::getOption2;
constexpr jint ScriptRunner::Cs2Opcodes::getOptionBase2;
constexpr jint ScriptRunner::Cs2Opcodes::msg;
constexpr jint ScriptRunner::Cs2Opcodes::animateSelf;
constexpr jint ScriptRunner::Cs2Opcodes::sendIntegerInput;
constexpr jint ScriptRunner::Cs2Opcodes::sendNameInput;
constexpr jint ScriptRunner::Cs2Opcodes::sendStringInput;
constexpr jint ScriptRunner::Cs2Opcodes::clickPlayerOption;
constexpr jint ScriptRunner::Cs2Opcodes::playSoundEffect;
constexpr jint ScriptRunner::Cs2Opcodes::playMusic;
constexpr jint ScriptRunner::Cs2Opcodes::playMusicEffect;
constexpr jint ScriptRunner::Cs2Opcodes::getClientCycle;
constexpr jint ScriptRunner::Cs2Opcodes::getItemIdInSlot;
constexpr jint ScriptRunner::Cs2Opcodes::getItemAmtInSlot;
constexpr jint ScriptRunner::Cs2Opcodes::getItemAmtInContainer;
constexpr jint ScriptRunner::Cs2Opcodes::getItemContainerLength;
constexpr jint ScriptRunner::Cs2Opcodes::getSkillCurrentLvl;
constexpr jint ScriptRunner::Cs2Opcodes::getSkillActualLvl;
constexpr jint ScriptRunner::Cs2Opcodes::getSkillXp;
constexpr jint ScriptRunner::Cs2Opcodes::getMyLocation;
constexpr jint ScriptRunner::Cs2Opcodes::x;
constexpr jint ScriptRunner::Cs2Opcodes::z;
constexpr jint ScriptRunner::Cs2Opcodes::y;
constexpr jint ScriptRunner::Cs2Opcodes::isMember;
constexpr jint ScriptRunner::Cs2Opcodes::getItemIdInInpsectingSlot;
constexpr jint ScriptRunner::Cs2Opcodes::getItemAmtInInspectingSlot;
constexpr jint ScriptRunner::Cs2Opcodes::getItemAmtInInspectingContainer;
constexpr jint ScriptRunner::Cs2Opcodes::getClientRights;
constexpr jint ScriptRunner::Cs2Opcodes::getSystemUpdateTimer;
constexpr jint ScriptRunner::Cs2Opcodes::getWorldId;
constexpr jint ScriptRunner::Cs2Opcodes::getRunEnergy;
constexpr jint ScriptRunner::Cs2Opcodes::getPlayerWeight;
constexpr jint ScriptRunner::Cs2Opcodes::hasMoreThen5Blackmarks;
constexpr jint ScriptRunner::Cs2Opcodes::getBlackmarks;
constexpr jint ScriptRunner::Cs2Opcodes::isSiteSettingsMembers;
constexpr jint ScriptRunner::Cs2Opcodes::getMyCombat;
constexpr jint ScriptRunner::Cs2Opcodes::IsFemale;
constexpr jint ScriptRunner::Cs2Opcodes::mapQuickchat;
constexpr jint ScriptRunner::Cs2Opcodes::getContainerFreeSlots;
constexpr jint ScriptRunner::Cs2Opcodes::getContainerIntAttrCountIgnoreStacks;
constexpr jint ScriptRunner::Cs2Opcodes::getContainerIntAttrCount;
constexpr jint ScriptRunner::Cs2Opcodes::getLoginTypeRelatedMethod3333;
constexpr jint ScriptRunner::Cs2Opcodes::getLanguage;
constexpr jint ScriptRunner::Cs2Opcodes::moveCoord;
constexpr jint ScriptRunner::Cs2Opcodes::getAffid;
constexpr jint ScriptRunner::Cs2Opcodes::datamap;
constexpr jint ScriptRunner::Cs2Opcodes::datamap2;
constexpr jint ScriptRunner::Cs2Opcodes::datamapContainsValue;
constexpr jint ScriptRunner::Cs2Opcodes::datamapContainsValue2;
constexpr jint ScriptRunner::Cs2Opcodes::datamapSize;
constexpr jint ScriptRunner::Cs2Opcodes::getFriendCount;
constexpr jint ScriptRunner::Cs2Opcodes::getFriendName;
constexpr jint ScriptRunner::Cs2Opcodes::getFriendWorld;
constexpr jint ScriptRunner::Cs2Opcodes::getFriendRank;
constexpr jint ScriptRunner::Cs2Opcodes::isFriend;
constexpr jint ScriptRunner::Cs2Opcodes::getFriendWorldName;
constexpr jint ScriptRunner::Cs2Opcodes::clanChatDisplayName;
constexpr jint ScriptRunner::Cs2Opcodes::clanGetChatCount;
constexpr jint ScriptRunner::Cs2Opcodes::clanChatUsername;
constexpr jint ScriptRunner::Cs2Opcodes::clanChatUserWorld;
constexpr jint ScriptRunner::Cs2Opcodes::clanChatUserRank;
constexpr jint ScriptRunner::Cs2Opcodes::getIgnoreCount;
constexpr jint ScriptRunner::Cs2Opcodes::getIgnoreName;
constexpr jint ScriptRunner::Cs2Opcodes::getGEIsSelling;
constexpr jint ScriptRunner::Cs2Opcodes::getGEItem;
constexpr jint ScriptRunner::Cs2Opcodes::getGEItemPrice;
constexpr jint ScriptRunner::Cs2Opcodes::getGEItemAmt;
constexpr jint ScriptRunner::Cs2Opcodes::getGEItemAmtTransfered;
constexpr jint ScriptRunner::Cs2Opcodes::getGECashTransfered;
constexpr jint ScriptRunner::Cs2Opcodes::getGENotStarted;
constexpr jint ScriptRunner::Cs2Opcodes::getGEIsStatus2;
constexpr jint ScriptRunner::Cs2Opcodes::getGEIsDone;
constexpr jint ScriptRunner::Cs2Opcodes::getGEIsStatus1;
constexpr jint ScriptRunner::Cs2Opcodes::add;
constexpr jint ScriptRunner::Cs2Opcodes::subtract;
constexpr jint ScriptRunner::Cs2Opcodes::multiply;
constexpr jint ScriptRunner::Cs2Opcodes::divide;
constexpr jint ScriptRunner::Cs2Opcodes::rndExcl;
constexpr jint ScriptRunner::Cs2Opcodes::rnd;
constexpr jint ScriptRunner::Cs2Opcodes::getItemName;
constexpr jint ScriptRunner::Cs2Opcodes::getItemGroundOption;
constexpr jint ScriptRunner::Cs2Opcodes::getItemOption;
constexpr jint ScriptRunner::Cs2Opcodes::getItemValue;
constexpr jint ScriptRunner::Cs2Opcodes::itemIsStackable;
constexpr jint ScriptRunner::Cs2Opcodes::getNotedItem;
constexpr jint ScriptRunner::Cs2Opcodes::getRealItem;
constexpr jint ScriptRunner::Cs2Opcodes::nextSearchResult;
constexpr jint ScriptRunner::Cs2Opcodes::getNpcAttribute;
constexpr jint ScriptRunner::Cs2Opcodes::getTradeSetting;
constexpr jint ScriptRunner::Cs2Opcodes::isHoldingAlt;
constexpr jint ScriptRunner::Cs2Opcodes::isHoldingCtrl;
constexpr jint ScriptRunner::Cs2Opcodes::isHoldingShift;
constexpr jint ScriptRunner::Cs2Opcodes::setWorldmapZoom;
constexpr jint ScriptRunner::Cs2Opcodes::getWorldmapZoom;
constexpr jint ScriptRunner::Cs2Opcodes::loadDungeonmap;
constexpr jint ScriptRunner::Cs2Opcodes::getDungeonmap;
constexpr jint ScriptRunner::Cs2Opcodes::getDungeonMapName;
constexpr jint ScriptRunner::Cs2Opcodes::getDungeonmapCenter;
constexpr jint ScriptRunner::Cs2Opcodes::setPositionInMap;
constexpr jint ScriptRunner::Cs2Opcodes::dungeonmapContains;
constexpr jint ScriptRunner::Cs2Opcodes::getMapDefaultZoom;
constexpr jint ScriptRunner::Cs2Opcodes::getDisplayMode;
constexpr jint ScriptRunner::Cs2Opcodes::getLastIp5419;
constexpr jint ScriptRunner::Cs2Opcodes::cameraMoveTo;
constexpr jint ScriptRunner::Cs2Opcodes::cameraPointAt;
constexpr jint ScriptRunner::Cs2Opcodes::cameraUnlock;
constexpr jint ScriptRunner::Cs2Opcodes::cameraGetVrot;
constexpr jint ScriptRunner::Cs2Opcodes::cameraGetHrot;
constexpr jint ScriptRunner::Cs2Opcodes::directlogin;
constexpr jint ScriptRunner::Cs2Opcodes::sendRequestAccount;
constexpr jint ScriptRunner::Cs2Opcodes::sendCreateAccount;
constexpr jint ScriptRunner::Cs2Opcodes::getGameloginRc;
constexpr jint ScriptRunner::Cs2Opcodes::getWorldswitchTimer;
constexpr jint ScriptRunner::Cs2Opcodes::getAccountCreateRC;
constexpr jint ScriptRunner::Cs2Opcodes::getDetailedRC;
constexpr jint ScriptRunner::Cs2Opcodes::getMinute;
constexpr jint ScriptRunner::Cs2Opcodes::getCurrentDaysSinceLaunch;
constexpr jint ScriptRunner::Cs2Opcodes::getDaysSinceLaunch;
constexpr jint ScriptRunner::Cs2Opcodes::getYear;
constexpr jint ScriptRunner::Cs2Opcodes::isLeapYear;
constexpr jint ScriptRunner::Cs2Opcodes::setNoOptions;
constexpr jint ScriptRunner::Cs2Opcodes::sendCloseWidgetPacket;
constexpr jint ScriptRunner::Cs2Opcodes::skipLoginstage10;
constexpr jint ScriptRunner::Cs2Opcodes::resetRCs;
constexpr jint ScriptRunner::Cs2Opcodes::resetAccountCreateRC;

ScriptRunner::Cs2Opcodes::Cs2Opcodes() {
}

ScriptRunner::Cs2Opcodes::~Cs2Opcodes() {
}


} // namespace rt4
