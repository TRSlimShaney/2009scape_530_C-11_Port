#include "script/ScriptRunner.h"

#include <cmath>

#include "client/GameLoop.h"
#include "audio/MidiPlayer.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "cache/Js5.h"
#include "cache/Js5NetQueue.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/BasType.h"
#include "net/HostName.h"
#include "net/WebPage.h"
#include "ui/Cross.h"
#include "ui/DelayedStateChange.h"
#include "config/EnumType.h"
#include "config/EnumTypeList.h"
#include "config/HitBarList.h"
#include "config/Inv.h"
#include "config/InvType.h"
#include "config/InvTypeList.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/MapElementList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ParamType.h"
#include "config/ParamTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/QuickChatCatType.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhrase.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/ServerActiveProperties.h"
#include "config/StructType.h"
#include "config/StructTypeList.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/CharUtils.h"
#include "core/ColorUtils.h"
#include "core/DateUtil.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/Text.h"
#include "core/LinkedList.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/MonotonicClock.h"
#include "core/Node.h"
#include "core/Packet.h"
#include "core/SecondaryLinkedList.h"
#include "core/SecondaryNode.h"
#include "core/StringUtils.h"
#include "core/ErrorLog.h"
#include "core/HuffmanCodec.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadSky.h"
#include "gamepad/PadTargets.h"
#include "graphics/Atmosphere.h"
#include "graphics/Font.h"
#include "graphics/FontMetricsList.h"
#include "graphics/Fonts.h"
#include "graphics/GlModel.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/Textures.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/RawModel.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "graphics/Sprites.h"
#include "net/ClientProt.h"
#include "net/CreateManager.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/WorldList.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "script/Cs1ScriptRunner.h"
#include "script/HookRequest.h"
#include "script/ScriptRun.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/DisplayMode.h"
#include "ui/Find.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/Map.h"
#include "ui/MapList.h"
#include "ui/MapMarker.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/OverheadChat.h"
#include "ui/SmaaMenu.h"
#include "ui/StockMarketManager.h"
#include "ui/StockMarketOffer.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/Crowd.h"
#include "world/Effects.h"
#include "world/Entity.h"
#include "world/Lights.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/SceneRenderer.h"
#include "world/Tile.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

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
int16_t ScriptRunner::minViewDistance = (int16_t)256;
bool ScriptRunner::glSceneNeedsRender = false;
int ScriptRunner::screenY = -1;
int16_t ScriptRunner::maxViewDistance = (int16_t)320;
int ScriptRunner::screenX = -1;
int ScriptRunner::interfaceMouseY;
int ScriptRunner::interfaceMouseX;

ScriptRunner::ScriptRunner() = default;
ScriptRunner::~ScriptRunner() = default;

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
        int fov = divide(zoom * height * 512, width * 334);
        int adjustedDim = 0;
        int padding = 0;
        int16_t fovLimit = 0;
        if (fov < minFov) {
            fovLimit = minFov;
            zoom = divide(width * 334 * fovLimit, height * 512);
            if (maxZoom < zoom) {
                zoom = (int)maxZoom;
                adjustedDim = divide(height * 512 * zoom, fovLimit * 334);
                padding = (width - adjustedDim) / 2;
                if (fillBackground) {
                    GlRaster::resetClip();
                    GlRaster::fillRect(left, top, padding, height, 0);
                    GlRaster::fillRect(width + left - padding, top, padding, height, 0);
                }
                left += padding;
                width -= padding * 2;
            }
        } else if (maxFov < fov) {
            fovLimit = maxFov;
            zoom = divide(fovLimit * width * 334, height * 512);
            if (minZoom > zoom) {
                zoom = (int)minZoom;
                adjustedDim = divide(fovLimit * width * 334, zoom * 512);
                padding = (height - adjustedDim) / 2;
                if (fillBackground) {
                    GlRaster::resetClip();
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
    Crowd::begin();
    if (!minimapOnly) {
        Crowd::addSelf();
        Crowd::addNpcs(true);
        Crowd::addPlayers();
    }
    Crowd::addNpcs(false);
    if (!minimapOnly) {
        Effects::addProjectilesToScene(GameLoop::undrawnCycles);
    }
    Effects::addSpotsToScene(GameLoop::undrawnCycles);
    if (GlRenderer::enabled) {
        calculateViewportBounds(width, top, height, left, true);
        left = viewportLeft;
        top = viewportTop;
        width = viewportWidth;
        height = viewportHeight;
    }
    Camera::placeBehindPlayer(height);
    const Camera::View steadyView = Camera::view;
    Camera::shake();
    Roofs::update();
    if (GlRenderer::enabled) {
        GlRaster::setClip(left, top, left + width, top - -height);
        float pitchDegrees, yawDegrees;
        Camera::getDegrees(pitchDegrees, yawDegrees);
        GlRenderer::setupPerspectiveView(left, top, width, height, width / 2 + left, top - -(height / 2), pitchDegrees, yawDegrees, viewportZoom, viewportZoom);
    } else {
        SoftwareRaster::setClip(left, top, width + left, height + top);
        Rasteriser::prepare();
    }
    if (Cs1ScriptRunner::isMenuOpen || (interfaceMouseX < left) || (interfaceMouseX >= width + left) || (top > interfaceMouseY) || (height + top <= interfaceMouseY)) {
        Model::pickEnabled = false;
        Model::picked.clear();
    } else {
        Model::pickEnabled = true;
        Model::picked.clear();
        const int minX = Rasteriser::screenLowerX, maxX = Rasteriser::screenUpperX, minY = Rasteriser::screenLowerY, maxY = Rasteriser::screenUpperY;
        Model::pickX = minX + divide((maxX - minX) * (interfaceMouseX - left), width);
        Model::pickY = minY + divide((maxY - minY) * (interfaceMouseY - top), height);
    }
    const SceneRenderer::Camera camera = {Camera::view.x, Camera::view.y, Camera::view.height, Camera::view.pitch, Camera::view.yaw};
    if (GlRenderer::enabled) {
        GlRenderer::restoreLighting();
        GlRenderer::setDepthTestEnabled(true);
        GlRenderer::setFogEnabled(true);
        const bool isLogin = client::gameState == 10;
        const int zoneX = isLogin ? Camera::view.x >> 10 : PlayerList::self->steps[0].x >> 3, zoneY = isLogin ? Camera::view.y >> 10 : PlayerList::self->steps[0].y >> 3;
        const int fogColor = Atmosphere::update(GameLoop::undrawnCycles, zoneX, zoneY, Preferences::brightness);
        Lights::animate(client::loop, !Preferences::flickeringEffectsOn);
        GlRenderer::clearColorAndDepthBuffers(fogColor);
        Materials::setCamera(Camera::view.pitch, Camera::view.yaw, Camera::view.x, Camera::view.y, Camera::view.height);
        GlRenderer::animationClock = client::loop;
        SceneRenderer::draw(camera, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
        glSceneNeedsRender = true;
        Lights::turnOff();
        Materials::setCamera(0, 0, 0, 0, 0);
        // This port's own (off by default): the scene is done, what follows is drawn over it.
        GlRenderer::antiAliasViewport();
        SceneGraph::removeMoving();
        drawOverheads(top, width, left, viewportZoom, height, viewportZoom);
        MiniMap::renderHeadHints(width, left, height, viewportZoom, viewportZoom, top);
    } else {
        SoftwareRaster::fillRect(left, top, width, height, 0);
        SceneRenderer::draw(camera, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
        SceneGraph::removeMoving();
        drawOverheads(top, width, left, 256, height, 256);
        MiniMap::renderHeadHints(width, left, height, 256, 256, top);
    }
    Rasteriser::textures->scroll(GameLoop::undrawnCycles);
    Cross::draw();
    Player::setTutorialIsland();
    Camera::view = steadyView;
    if (loadingScene && client::js5NetQueue->getUrgentRequestCount() == 0) {
        loadingScene = false;
    }
    if (loadingScene) {
        Raster::fillRect(left, top, width, height, 0);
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
        Ref<PathingEntity> entity;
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
            } else {
            }
            Ref<NpcType> npcType;
            if (instanceOf<Npc>(entity)) {
                npcType = (castRef<Npc>(entity))->type;
                if (npcType->multiNpcs != nullptr) {
                    npcType = npcType->getMultiNpc();
                }
                if (npcType == nullptr) {
                    continue;
                }
            }
            int markerIndex = 0;
            if (entityIndex >= PlayerList::size) {
                npcType = (castRef<Npc>(entity))->type;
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
                Array<Ref<MapMarker>> npcHintMarkers = MiniMap::hintMapMarkers;
                for (baseHeight = 0; baseHeight < npcHintMarkers.length(); baseHeight++) {
                    Ref<MapMarker> npcMarker = npcHintMarkers[baseHeight];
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
                Ref<Player> player = castRef<Player>(entity);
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
                    Array<Ref<MapMarker>> playerHintMarkers = MiniMap::hintMapMarkers;
                    for (markerIndex = 0; markerIndex < playerHintMarkers.length(); markerIndex++) {
                        Ref<MapMarker> playerMarker = playerHintMarkers[markerIndex];
                        if (playerMarker != nullptr && playerMarker->type == 10 && PlayerList::ids[entityIndex] == playerMarker->actorTargetId) {
                            setOverheadScreenCoordinateOffsets(height >> 1, zoomH, entity, zoomV, entity->getModelHeight() + 15, width >> 1);
                            if (screenX > -1) {
                                Sprites::headhints[playerMarker->arrowSpriteId]->render(left + screenX - 12, top + (screenY - yOffset));
                            }
                        }
                    }
                }
            }
            if (entity->chatMessage != nullptr && ((entityIndex >= PlayerList::size) || (Chat::publicFilter == 0) || (Chat::publicFilter == 3) || (Chat::publicFilter == 1 && FriendsList::contains((castRef<Player>(entity))->username)))) {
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
                Ref<Sprite> emptyBarSprite = Sprites::hitbars[0];
                Ref<Sprite> filledBarSprite = Sprites::hitbars[1];
                if (instanceOf<Npc>(entity)) {
                    Ref<Npc> npc = castRef<Npc>(entity);
                    Array<Ref<Sprite>> customBarSprites = HitBarList::hitBars.get((int64_t)npc->type->hitBarId);
                    if (customBarSprites == nullptr) {
                        customBarSprites = SpriteFile(client::js5Archive8, npc->type->hitBarId).alphaSprites();
                        if (customBarSprites != nullptr) {
                            HitBarList::hitBars.put(customBarSprites, (int64_t)npc->type->hitBarId);
                        }
                    }
                    if (customBarSprites != nullptr && customBarSprites.length() == 2) {
                        filledBarSprite = customBarSprites[1];
                        emptyBarSprite = customBarSprites[0];
                    }
                    Ref<NpcType> hitBarNpcType = npc->type;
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
                    Raster::shrinkClip(markerIndex, posY, markerIndex + fillWidth, spriteHeight + posY);
                    filledBarSprite->render(markerIndex, posY);
                    Raster::setClip(left, top, width + left, height + top);
                }
            }
            for (yOffset = 0; yOffset < 4; yOffset++) {
                if (entity->hits[yOffset].end > client::loop) {
                    if (instanceOf<Npc>(entity)) {
                        Ref<Npc> hitNpc = castRef<Npc>(entity);
                        Ref<NpcType> hitNpcType = hitNpc->type;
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
                        Sprites::hitmarks[entity->hits[yOffset].type]->render(left + screenX - 12, top + screenY - 12);
                        Fonts::p11Full->renderCenter(Text::number(entity->hits[yOffset].damage), screenX + left - 1, screenY + 3 + top, 16777215, 0);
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
        Text chatMessage = OverheadChat::messages[entityIndex];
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
                Raster::shrinkClip(left + screenX - 50, top, screenX + left + 50, height + top);
                Fonts::b12Full->renderLeft(chatMessage, left + screenX + 50 - spriteHeight, top + screenY, fillWidth, 0);
                Raster::setClip(left, top, left + width, top + height);
            }
            if (OverheadChat::effects[entityIndex] == 5) {
                int slideOffset = 0;
                spriteHeight = 150 - OverheadChat::loops[entityIndex];
                Raster::shrinkClip(left, screenY + top - Fonts::b12Full->lineHeight - 1, left + width, screenY + top + 5);
                if (spriteHeight < 25) {
                    slideOffset = spriteHeight - 25;
                } else if (spriteHeight > 125) {
                    slideOffset = spriteHeight - 125;
                }
                Fonts::b12Full->renderCenter(chatMessage, screenX + left, slideOffset + top + screenY, fillWidth, 0);
                Raster::setClip(left, top, left + width, top + height);
            }
        } else {
            Fonts::b12Full->renderCenter(chatMessage, left + screenX, top + screenY, 16776960, 0);
        }
    }
}

void ScriptRunner::setOverheadScreenCoordinateOffsets(int halfHeight, int zoomH, Ref<PathingEntity> entity, int zoomV, int overheadHeight, int halfWidth) {
    projectToScreen(halfWidth, zoomH, entity->yFine, overheadHeight, halfHeight, entity->xFine, zoomV);
}

void ScriptRunner::projectToScreen(int halfWidth, int zoomH, int yFine, int projHeight, int halfHeight, int xFine, int zoomV) {
    if ((xFine < 128) || (yFine < 128) || (xFine > 13056) || (yFine > 13056)) {
        screenY = -1;
        screenX = -1;
        return;
    }
    int heightAboveTile = SceneGraph::getTileHeight(Player::plane, xFine, yFine) - projHeight;
    int dy = yFine - Camera::view.y;
    int dz = heightAboveTile - Camera::view.height;
    int dx = xFine - Camera::view.x;
    int sinPitch = MathUtils::sin[Camera::view.pitch];
    int cosPitch = MathUtils::cos[Camera::view.pitch];
    int sinYaw = MathUtils::sin[Camera::view.yaw];
    int cosYaw = MathUtils::cos[Camera::view.yaw];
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
        screenX = divide(scaledHalfWidth * screenDx, depth) + halfWidth;
        int scaledHalfHeight = (zoomV * 512) >> 8;
        screenY = divide(scaledHalfHeight * screenDy, depth) + halfHeight;
    } else {
        screenX = divide(screenDx << 9, depth) + halfWidth;
        screenY = divide(screenDy << 9, depth) + halfHeight;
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

void ScriptRunner::run(const Ref<HookRequest>& request, int mostInstructions) {
    const ScriptCall arguments = request->arguments;
    if (!arguments[0].isNumber()) throw jvm::IllegalArgumentException("a script call without a script");
    const Ref<ClientScript> script = ClientScriptList::get(arguments[0].number);
    if (script == nullptr) return;
    ScriptRun run(script);
    try {
        run.run(*request, mostInstructions);
    } catch (const jvm::Exception& ex) {
        const ClientScript& at = run.script();
        const bool hasName = at.name != nullptr;
        if (client::modeWhere != 0) Chat::add("", 0, hasName ? "Clientscript error in: " + at.name : Text("Clientscript error - check log for details"));
        reportError("CS2 - scr:" + std::to_string(at.key) + " op:" + std::to_string(run.opcode()) + (hasName ? run.whereabouts().toUtf8() : std::string()), ex);
    }
}

} // namespace rt4
