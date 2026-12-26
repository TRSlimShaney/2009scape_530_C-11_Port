#include "ui/MiniMap.h"

#include <algorithm>
#include <cmath>

#include "client/client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/MapElementList.h"
#include "config/MsiType.h"
#include "config/MsiTypeList.h"
#include "config/NpcType.h"
#include "config/ServerActiveProperties.h"
#include "core/Text.h"
#include "core/LinkedList.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/Random.h"
#include "core/Node.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlFont.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/GlSprite.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "graphics/Sprites.h"
#include "script/ScriptRunner.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/FriendsList.h"
#include "ui/InterfaceList.h"
#include "ui/MapMarker.h"
#include "ui/MiniMenu.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/GroundItems.h"
#include "world/MapLoader.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

int MiniMap::flagX = 0;
int MiniMap::flagY = 0;
Array<Array<int>> MiniMap::tileShapeMasks = Array<Array<int>>{Array<int>{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, Array<int>{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    Array<int>{1, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1}, Array<int>{1, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0},
    Array<int>{0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1}, Array<int>{0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    Array<int>{1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1}, Array<int>{1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0},
    Array<int>{0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0}, Array<int>{1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 1, 1},
    Array<int>{1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, Array<int>{0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1},
    Array<int>{0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1}};
Array<Array<int>> MiniMap::tileShapeRotations = Array<Array<int>>{Array<int>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, Array<int>{12, 8, 4, 0, 13, 9, 5, 1, 14, 10, 6, 2, 15, 11, 7, 3},
    Array<int>{15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0}, Array<int>{3, 7, 11, 15, 2, 6, 10, 14, 1, 5, 9, 13, 0, 4, 8, 12}};
Array<int> MiniMap::locId = Array<int>(1000);
Array<int> MiniMap::locX = Array<int>(1000);
Array<int> MiniMap::locY = Array<int>(1000);
Array<Ref<MapMarker>> MiniMap::hintMapMarkers = Array<Ref<MapMarker>>(4);
Ref<SoftwareSprite> MiniMap::softwareSprite;
Ref<Sprite> MiniMap::sprite;
int MiniMap::renderedLevel = -1;
int MiniMap::locs = 0;
int MiniMap::state = 0;
int MiniMap::zoomOffset = 0;
int MiniMap::compassAngleOffset = 0;
int MiniMap::angleJitterStep = 2;
int MiniMap::zoomJitterStep = 1;
int MiniMap::useCursor = -1;
int MiniMap::examineCursor = -1;
int MiniMap::selectedComponentId;

void MiniMap::reset() {
    renderedLevel = -1;
    state = 0;
    flagX = flagY = 0;
    zoomOffset = truncToInt(randomDouble() * 30.0) - 20;
    compassAngleOffset = truncToInt(randomDouble() * 120.0) - 60;
}

void MiniMap::renderTile(const Array<int>& pixels, int index, int plane, int tileX, int tileY) {
    const Ref<Tile>& tile = SceneGraph::tiles[plane][tileX][tileY];
    if (tile == nullptr || tile->ground == nullptr) return;
    const GroundTile& ground = *tile->ground;
    const bool isPlain = ground.shape == GroundTile::PLAIN;
    if (isPlain && ground.overlayRgb == 0) return;
    const Array<int>& mask = tileShapeMasks[ground.shape];
    const Array<int>& places = tileShapeRotations[ground.rotation];
    for (int i = 0; i < 16; i++) {
        const bool isOverlay = isPlain || mask[places[i]] != 0;
        if (isOverlay || ground.underlayRgb != 0) pixels[index + i / 4 * 512 + i % 4] = isOverlay ? ground.overlayRgb : ground.underlayRgb;
    }
}

bool MiniMap::renderMap(int plane) {
    int pixelCount = 0;
    int i = 0;
    int pixelOffset = 0;
    int j = 0;
    if (softwareSprite == nullptr) {
        if (GlRenderer::enabled || (sprite == nullptr)) {
            softwareSprite = makeRef<SoftwareSprite>(512, 512);
        } else {
            softwareSprite = castRef<SoftwareSprite>(sprite);
        }
        Array<int> pixelData = softwareSprite->pixels;
        pixelCount = pixelData.length();
        for (i = 0; i < pixelCount; i++) {
            pixelData[i] = 1;
        }
        for (i = 1; i < 103; i++) {
            pixelOffset = 4 * 512 * (103 - i) + 24628;
            for (j = 1; j < 103; j++) {
                if ((SceneGraph::renderFlags[plane][j][i] & 0x18) == 0) {
                    renderTile(pixelData, pixelOffset, plane, j, i);
                }
                if (plane < 3 && (SceneGraph::renderFlags[plane + 1][j][i] & 0x8) != 0) {
                    renderTile(pixelData, pixelOffset, plane + 1, j, i);
                }
                pixelOffset += 4;
            }
        }
        locs = 0;
        for (i = 0; i < 104; i++) {
            for (pixelOffset = 0; pixelOffset < 104; pixelOffset++) {
                int64_t groundDecorKey = SceneGraph::getKey(Player::plane, MapLocs::GROUND_DECOR, i, pixelOffset);
                if (groundDecorKey != INT64_C(0)) {
                    Ref<LocType> locType = LocTypeList::get((int)ushr64(groundDecorKey, 32) & 2147483647);
                    int mapFunction = locType->mapfunction;
                    int adjustedX = 0;
                    if (locType->multiLocs != nullptr) {
                        for (adjustedX = 0; adjustedX < locType->multiLocs.length(); adjustedX++) {
                            if (locType->multiLocs[adjustedX] != -1) {
                                Ref<LocType> multiLocType = LocTypeList::get(locType->multiLocs[adjustedX]);
                                if (multiLocType->mapfunction >= 0) {
                                    mapFunction = multiLocType->mapfunction;
                                    break;
                                }
                            }
                        }
                    }
                    if (mapFunction >= 0) {
                        int adjustedY = pixelOffset;
                        adjustedX = i;
                        if (mapFunction != 22 && mapFunction != 29 && mapFunction != 34 && mapFunction != 36 && mapFunction != 46 && mapFunction != 47 && mapFunction != 48) {
                            Array<Array<int>> collisionFlags = PathFinder::collisionMaps[Player::plane]->flags;
                            for (int step = 0; step < 10; step++) {
                                int direction = truncToInt(randomDouble() * 4.0);
                                if (direction == 0 && adjustedX > 0 && i - 3 < adjustedX && (collisionFlags[adjustedX - 1][adjustedY] & CollisionMap::FROM_EAST) == 0) {
                                    adjustedX--;
                                }
                                if (direction == 1 && adjustedX < 103 && i + 3 > adjustedX && (collisionFlags[adjustedX + 1][adjustedY] & CollisionMap::FROM_WEST) == 0) {
                                    adjustedX++;
                                }
                                if (direction == 2 && adjustedY > 0 && pixelOffset - 3 < adjustedY && (collisionFlags[adjustedX][adjustedY - 1] & CollisionMap::FROM_NORTH) == 0) {
                                    adjustedY--;
                                }
                                if (direction == 3 && adjustedY < 103 && adjustedY < pixelOffset + 3 && (collisionFlags[adjustedX][adjustedY + 1] & CollisionMap::FROM_SOUTH) == 0) {
                                    adjustedY++;
                                }
                            }
                        }
                        locId[locs] = locType->id;
                        locX[locs] = adjustedX;
                        locY[locs] = adjustedY;
                        locs++;
                    }
                }
            }
        }
    }
    softwareSprite->makeTarget();
    int fogColor = ((truncToInt(randomDouble() * 20.0) + 238 - 10) << 8) + ((truncToInt(randomDouble() * 20.0) + 238 - 10) << 16) + truncToInt(randomDouble() * 20.0) + 228;
    pixelCount = (truncToInt(randomDouble() * 20.0) + 238 - 10) << 16;
    for (i = 1; i < 103; i++) {
        for (pixelOffset = 1; pixelOffset < 103; pixelOffset++) {
            if ((SceneGraph::renderFlags[plane][pixelOffset][i] & 0x18) == 0 && !renderMapTileFeatures(pixelOffset, fogColor, i, pixelCount, plane)) {
                if (GlRenderer::enabled) {
                    SoftwareRaster::pixels = nullptr;
                } else {
                    SoftwareRaster::frameBuffer->makeTarget();
                }
                return false;
            }
            if (plane < 3 && (SceneGraph::renderFlags[plane + 1][pixelOffset][i] & 0x8) != 0 && !renderMapTileFeatures(pixelOffset, fogColor, i, pixelCount, plane + 1)) {
                if (GlRenderer::enabled) {
                    SoftwareRaster::pixels = nullptr;
                } else {
                    SoftwareRaster::frameBuffer->makeTarget();
                }
                return false;
            }
        }
    }
    if (GlRenderer::enabled) {
        Array<int> glPixels = softwareSprite->pixels;
        pixelOffset = glPixels.length();
        for (j = 0; j < pixelOffset; j++) {
            if (glPixels[j] == 0) {
                glPixels[j] = 1;
            }
        }
        sprite = makeRef<GlSprite>(*softwareSprite);
    } else {
        sprite = softwareSprite;
    }
    if (GlRenderer::enabled) {
        SoftwareRaster::pixels = nullptr;
    } else {
        SoftwareRaster::frameBuffer->makeTarget();
    }
    softwareSprite = nullptr;
    return true;
}

void MiniMap::render(int mapAngle, int y, int x, Ref<Component> component) {
    Raster::setClip(x, y, x + component->width, y + component->height);
    if (state != 2 && MiniMap::state != 5 && MiniMap::sprite != nullptr) {
        int totalAngle = (compassAngleOffset + truncToInt(Camera::yaw)) & 0x7FF;
        int playerMapX = PlayerList::self->xFine / 32 + 48;
        int playerMapY = 464 - PlayerList::self->yFine / 32;
        if (GlRenderer::enabled) {
            (castRef<GlSprite>(sprite))->renderRotated(x, y, component->width, component->height, playerMapX, playerMapY, totalAngle, zoomOffset + 256, castRef<GlSprite>(component->getSprite(false)));
        } else {
            (castRef<SoftwareSprite>(sprite))->renderRotated(x, y, component->width, component->height, playerMapX, playerMapY, totalAngle, zoomOffset + 256, component->clickMaskStart, component->clickMaskWidth);
        }
        int i = 0;
        int j = 0;
        int sinAngle = 0;
        int cosAngle = 0;
        int screenDX = 0;
        int screenDY = 0;
        int labelWidth = 0;
        int labelColor = 0;
        if (MapLoader::labels != nullptr) {
            for (int k = 0; k < MapLoader::labels->count; k++) {
                if (MapLoader::labels->isMinimapLabelVisible(k)) {
                    i = (MapLoader::labels->coordX[k] - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    sinAngle = MathUtils::sin[totalAngle];
                    cosAngle = MathUtils::cos[totalAngle];
                    Ref<Font> labelFont = Fonts::p11Full;
                    int scaledSin = divide(sinAngle * 256, zoomOffset + 256);
                    j = (MapLoader::labels->coordY[k] - Camera::originY) * 4 + 2 - PlayerList::self->yFine / 32;
                    int scaledCos = divide(cosAngle * 256, zoomOffset + 256);
                    screenDY = (j * scaledCos - i * scaledSin) >> 16;
                    if (MapLoader::labels->getLabelSize(k) == 1) {
                        labelFont = Fonts::p12Full;
                    }
                    if (MapLoader::labels->getLabelSize(k) == 2) {
                        labelFont = Fonts::b12Full;
                    }
                    screenDX = (scaledSin * j + scaledCos * i) >> 16;
                    labelWidth = labelFont->getMaxLineWidth(MapLoader::labels->names[k], 100);
                    int labelX = screenDX - labelWidth / 2;
                    if (labelX >= -component->width && labelX <= component->width && screenDY >= -component->height && screenDY <= component->height) {
                        labelColor = 16777215;
                        if (MapLoader::labels->colors[k] != -1) {
                            labelColor = MapLoader::labels->colors[k];
                        }
                        if (GlRenderer::enabled) {
                            GlFont::setLineMask(castRef<GlSprite>(component->getSprite(false)));
                        } else {
                            SoftwareRaster::setLineMasks(component->clickMaskStart, component->clickMaskWidth);
                        }
                        labelFont->renderParagraph(MapLoader::labels->names[k], x + labelX + component->width / 2, y + component->height / 2 + -screenDY, labelWidth, 50, labelColor, 0, 1, 0, 0);
                        if (GlRenderer::enabled) {
                            GlFont::clearLineMask();
                        } else {
                            SoftwareRaster::clearLineMasks();
                        }
                    }
                }
            }
        }
        for (i = 0; i < locs; i++) {
            j = locX[i] * 4 + 2 - PlayerList::self->xFine / 32;
            sinAngle = locY[i] * 4 + 2 - PlayerList::self->yFine / 32;
            Ref<LocType> locType = LocTypeList::get(locId[i]);
            if (locType->multiLocs != nullptr) {
                locType = locType->getMultiLoc();
                if ((locType == nullptr) || (locType->mapfunction == -1)) {
                    continue;
                }
            }
            renderMapIcon(component, Sprites::mapfuncs[locType->mapfunction], sinAngle, j, y, x);
        }
        for (i = 0; i < 104; i++) {
            for (j = 0; j < 104; j++) {
                if (!GroundItems::at(Player::plane, i, j).empty()) {
                    cosAngle = i * 4 + 2 - PlayerList::self->xFine / 32;
                    screenDX = j * 4 + 2 - PlayerList::self->yFine / 32;
                    renderMapIcon(component, Sprites::mapdots[0], screenDX, cosAngle, y, x);
                }
            }
        }
        for (i = 0; i < NpcList::size; i++) {
            Ref<Npc> npc = NpcList::npcs[NpcList::ids[i]];
            if (npc != nullptr && npc->isVisible()) {
                Ref<NpcType> npcType = npc->type;
                if (npcType != nullptr && npcType->multiNpcs != nullptr) {
                    npcType = npcType->getMultiNpc();
                }
                if (npcType != nullptr && npcType->minimapdisplay && npcType->interactive) {
                    cosAngle = npc->xFine / 32 - PlayerList::self->xFine / 32;
                    screenDX = npc->yFine / 32 - PlayerList::self->yFine / 32;
                    if (npcType->minimapmarkerobjectentry == -1) {
                        renderMapIcon(component, Sprites::mapdots[1], screenDX, cosAngle, y, x);
                    } else {
                        renderMapIcon(component, Sprites::mapfuncs[npcType->minimapmarkerobjectentry], screenDX, cosAngle, y, x);
                    }
                }
            }
        }
        for (i = 0; i < PlayerList::size; i++) {
            Ref<Player> player = PlayerList::players[PlayerList::ids[i]];
            if (player != nullptr && player->isVisible()) {
                cosAngle = player->yFine / 32 - PlayerList::self->yFine / 32;
                sinAngle = player->xFine / 32 - PlayerList::self->xFine / 32;
                int64_t encodedName = player->username.toBase37();
                const FriendsList::Friend* const asFriend = FriendsList::find(encodedName);
                const bool isFriend = asFriend != nullptr && asFriend->world != 0;
                const bool isClanMember = ClanChat::find(encodedName) != nullptr;
                bool isTeammate = PlayerList::self->team != 0 && player->team != 0 && player->team == PlayerList::self->team;
                if (isFriend) {
                    renderMapIcon(component, Sprites::mapdots[3], cosAngle, sinAngle, y, x);
                } else if (isClanMember) {
                    renderMapIcon(component, Sprites::mapdots[5], cosAngle, sinAngle, y, x);
                } else if (isTeammate) {
                    renderMapIcon(component, Sprites::mapdots[4], cosAngle, sinAngle, y, x);
                } else {
                    renderMapIcon(component, Sprites::mapdots[2], cosAngle, sinAngle, y, x);
                }
            }
        }
        Array<Ref<MapMarker>> markers = hintMapMarkers;
        for (j = 0; j < markers.length(); j++) {
            Ref<MapMarker> marker = markers[j];
            if (marker != nullptr && marker->type != 0 && client::loop % 20 < 10) {
                if (marker->type == 1 && marker->actorTargetId >= 0 && marker->actorTargetId < NpcList::npcs.length()) {
                    Ref<Npc> hintNpc = NpcList::npcs[marker->actorTargetId];
                    if (hintNpc != nullptr) {
                        screenDX = hintNpc->xFine / 32 - PlayerList::self->xFine / 32;
                        screenDY = hintNpc->yFine / 32 - PlayerList::self->yFine / 32;
                        renderHintMarker(marker->arrowSpriteId, y, x, screenDX, screenDY, component);
                    }
                }
                if (marker->type == 2) {
                    cosAngle = (marker->targetX - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    screenDX = (-Camera::originY + marker->targetY) * 4 + 2 - PlayerList::self->yFine / 32;
                    renderHintMarker(marker->arrowSpriteId, y, x, cosAngle, screenDX, component);
                }
                if (marker->type == 10 && marker->actorTargetId >= 0 && PlayerList::players.length() > marker->actorTargetId) {
                    Ref<Player> hintPlayer = PlayerList::players[marker->actorTargetId];
                    if (hintPlayer != nullptr) {
                        screenDY = hintPlayer->yFine / 32 - PlayerList::self->yFine / 32;
                        screenDX = hintPlayer->xFine / 32 - PlayerList::self->xFine / 32;
                        renderHintMarker(marker->arrowSpriteId, y, x, screenDX, screenDY, component);
                    }
                }
            }
        }
        if (MiniMap::flagX != 0) {
            i = MiniMap::flagX * 4 + 2 - PlayerList::self->xFine / 32;
            j = MiniMap::flagY * 4 + 2 - PlayerList::self->yFine / 32;
            renderMapIcon(component, Sprites::mapflags, j, i, y, x);
        }
        Raster::fillRect(component->width / 2 + x - 1, component->height / 2 + -1 + y, 3, 3, 16777215);
    } else if (GlRenderer::enabled) {
        Ref<Sprite> bgSprite = component->getSprite(false);
        if (bgSprite != nullptr) {
            bgSprite->render(x, y);
        }
    } else {
        SoftwareRaster::clearMasked(x, y, component->clickMaskStart, component->clickMaskWidth);
    }
    InterfaceList::rectangleRedraw[mapAngle] = true;
}

void MiniMap::renderMapIcon(Ref<Component> component, Ref<Sprite> icon, int dx, int dy, int offsetY, int offsetX) {
    if (icon == nullptr) {
        return;
    }
    int distSq = dy * dy + dx * dx;
    int mapAngle = (compassAngleOffset + truncToInt(Camera::yaw)) & 0x7FF;
    int maxRadius = std::max<int>(component->width / 2, component->height / 2) + 10;
    if (maxRadius * maxRadius < distSq) {
        return;
    }
    int sinRaw = MathUtils::sin[mapAngle];
    int scaledSin = divide(sinRaw * 256, zoomOffset + 256);
    int cosRaw = MathUtils::cos[mapAngle];
    int scaledCos = divide(cosRaw * 256, zoomOffset + 256);
    int screenX = (scaledSin * dx + dy * scaledCos) >> 16;
    int screenY = (scaledCos * dx - dy * scaledSin) >> 16;
    if (GlRenderer::enabled) {
        (castRef<GlSprite>(icon))->renderClipped(component->width / 2 + offsetX + screenX - icon->innerWidth / 2, component->height / 2 + offsetY - (screenY + icon->innerHeight / 2), castRef<GlSprite>(component->getSprite(false)));
    } else {
        (castRef<SoftwareSprite>(icon))->drawClipped(component->width / 2 + offsetX + screenX - icon->innerWidth / 2, -(icon->innerHeight / 2) + component->height / 2 + offsetY + -screenY, component->clickMaskStart, component->clickMaskWidth);
    }
}

void MiniMap::renderHintMarker(int hintId, int offsetY, int offsetX, int dy, int dx, Ref<Component> component) {
    int distSq = dy * dy + dx * dx;
    if (distSq > 360000) {
        return;
    }
    int minRadius = std::min<int>(component->width / 2, component->height / 2);
    if (minRadius * minRadius >= distSq) {
        renderMapIcon(component, Sprites::mapmarkhints[hintId], dx, dy, offsetY, offsetX);
        return;
    }
    minRadius -= 10;
    int mapAngle = (compassAngleOffset + truncToInt(Camera::yaw)) & 0x7FF;
    int cosRaw = MathUtils::cos[mapAngle];
    int sinRaw = MathUtils::sin[mapAngle];
    int scaledSin = divide(sinRaw * 256, zoomOffset + 256);
    int scaledCos = divide(cosRaw * 256, zoomOffset + 256);
    int screenX = (dx * scaledSin + scaledCos * dy) >> 16;
    int screenY = (dx * scaledCos - scaledSin * dy) >> 16;
    double angle = std::atan2((double)screenX, (double)screenY);
    int edgeX = truncToInt(std::sin(angle) * (double)minRadius);
    int edgeY = truncToInt(std::cos(angle) * (double)minRadius);
    if (GlRenderer::enabled) {
        (castRef<GlSprite>(Sprites::hintMapEdge[hintId]))->renderRotatedFixed((component->width / 2 + offsetX + edgeX) * 16, (component->height / 2 + offsetY - edgeY) * 16, truncToInt(angle * 10430.378));
    } else {
        (castRef<SoftwareSprite>(Sprites::hintMapEdge[hintId]))->drawRotatedFixed(edgeX + component->width / 2 + offsetX - 10, component->height / 2 + -10 + offsetY + -edgeY, angle);
    }
}

Text MiniMap::getTargetVerb(Ref<Component> component) {
    if (InterfaceList::getServerActiveProperties(component)->getTargetMask() == 0) {
        return nullptr;
    } else if ((component->optionCircumfix == nullptr) || (component->optionCircumfix.trim().length() == 0)) {
        return Cheat::qaOpTest ? "Hidden-use" : Text();
    } else {
        return component->optionCircumfix;
    }
}

bool MiniMap::renderScenery(int tileX, Ref<LocType> locType, int tileY, int rotation) {
    Ref<MsiType> msiType = MsiTypeList::get(locType->mapscene);
    if (msiType->spriteId == -1) {
        return true;
    }
    if (locType->mapSceneRotated) {
        int adjustedRotation = rotation + locType->mapSceneAngleOffset;
        rotation = adjustedRotation & 0x3;
    } else {
        rotation = 0;
    }
    Ref<SoftwareIndexedSprite> indexedSprite = msiType->getSprite(rotation);
    if (indexedSprite == nullptr) {
        return false;
    }
    int width = locType->width;
    int length = locType->length;
    if ((rotation & 0x1) == 1) {
        width = locType->length;
        length = locType->width;
    }
    int drawWidth = indexedSprite->innerWidth;
    int drawHeight = indexedSprite->innerHeight;
    if (msiType->stretchToTile) {
        drawHeight = length * 4;
        drawWidth = width * 4;
    }
    if (msiType->tintColor == 0) {
        indexedSprite->renderScaled(tileX * 4 + 48, (-length + -tileY + 104) * 4 + 48, drawWidth, drawHeight);
    } else {
        indexedSprite->renderScaledTinted(tileX * 4 + 48, (-length + -tileY + 104) * 4 + 48, drawWidth, drawHeight, msiType->tintColor);
    }
    return true;
}

bool MiniMap::renderMapTileFeatures(int tileX, int fogColor, int tileY, int waterColor, int plane) {
    int64_t locKey = SceneGraph::getKey(plane, MapLocs::WALL, tileX, tileY);
    int locRotation = 0;
    int locShape = 0;
    int locId = 0;
    Ref<LocType> locType;
    int wallColor = 0;
    Array<int> pixels;
    int pixelOffset = 0;
    if (locKey != INT64_C(0)) {
        locRotation = ((int)locKey >> 20) & 0x3;
        locShape = ((int)locKey >> 14) & 0x1F;
        locId = 2147483647 & (int)ushr64(locKey, 32);
        locType = LocTypeList::get(locId);
        if (locType->mapscene == -1) {
            wallColor = fogColor;
            if (locKey > INT64_C(0)) {
                wallColor = waterColor;
            }
            pixels = SoftwareRaster::pixels;
            pixelOffset = (52736 - tileY * 512) * 4 + tileX * 4 + 24624;
            if ((locShape == 0) || (locShape == 2)) {
                if (locRotation == 0) {
                    pixels[pixelOffset] = wallColor;
                    pixels[pixelOffset + 512] = wallColor;
                    pixels[pixelOffset + 1024] = wallColor;
                    pixels[pixelOffset + 1536] = wallColor;
                } else if (locRotation == 1) {
                    pixels[pixelOffset] = wallColor;
                    pixels[pixelOffset + 1] = wallColor;
                    pixels[pixelOffset + 2] = wallColor;
                    pixels[pixelOffset + 3] = wallColor;
                } else if (locRotation == 2) {
                    pixels[pixelOffset + 3] = wallColor;
                    pixels[pixelOffset + 3 + 512] = wallColor;
                    pixels[pixelOffset + 3 + 1024] = wallColor;
                    pixels[pixelOffset + 3 + 1536] = wallColor;
                } else if (locRotation == 3) {
                    pixels[pixelOffset + 1536] = wallColor;
                    pixels[pixelOffset + 1536 + 1] = wallColor;
                    pixels[pixelOffset + 1538] = wallColor;
                    pixels[pixelOffset + 3 + 1536] = wallColor;
                }
            }
            if (locShape == 3) {
                if (locRotation == 0) {
                    pixels[pixelOffset] = wallColor;
                } else if (locRotation == 1) {
                    pixels[pixelOffset + 3] = wallColor;
                } else if (locRotation == 2) {
                    pixels[pixelOffset + 3 + 1536] = wallColor;
                } else if (locRotation == 3) {
                    pixels[pixelOffset + 1536] = wallColor;
                }
            }
            if (locShape == 2) {
                if (locRotation == 3) {
                    pixels[pixelOffset] = wallColor;
                    pixels[pixelOffset + 512] = wallColor;
                    pixels[pixelOffset + 1024] = wallColor;
                    pixels[pixelOffset + 1536] = wallColor;
                } else if (locRotation == 0) {
                    pixels[pixelOffset] = wallColor;
                    pixels[pixelOffset + 1] = wallColor;
                    pixels[pixelOffset + 2] = wallColor;
                    pixels[pixelOffset + 3] = wallColor;
                } else if (locRotation == 1) {
                    pixels[pixelOffset + 3] = wallColor;
                    pixels[pixelOffset + 512 + 3] = wallColor;
                    pixels[pixelOffset + 1024 + 3] = wallColor;
                    pixels[pixelOffset + 1536 + 3] = wallColor;
                } else if (locRotation == 2) {
                    pixels[pixelOffset + 1536] = wallColor;
                    pixels[pixelOffset + 1536 + 1] = wallColor;
                    pixels[pixelOffset + 1536 + 2] = wallColor;
                    pixels[pixelOffset + 1539] = wallColor;
                }
            }
        } else if (!renderScenery(tileX, locType, tileY, locRotation)) {
            return false;
        }
    }
    locKey = SceneGraph::getKey(plane, MapLocs::SCENERY, tileX, tileY);
    if (locKey != INT64_C(0)) {
        locRotation = ((int)locKey >> 20) & 0x3;
        locShape = ((int)locKey >> 14) & 0x1F;
        locId = (int)ushr64(locKey, 32) & 2147483647;
        locType = LocTypeList::get(locId);
        if (locType->mapscene == -1) {
            if (locShape == 9) {
                wallColor = 15658734;
                if (locKey > INT64_C(0)) {
                    wallColor = 15597568;
                }
                pixelOffset = tileX * 4 + (103 - tileY) * 2048 + 24624;
                pixels = SoftwareRaster::pixels;
                if ((locRotation == 0) || (locRotation == 2)) {
                    pixels[pixelOffset + 1536] = wallColor;
                    pixels[pixelOffset + 1025] = wallColor;
                    pixels[pixelOffset + 512 + 2] = wallColor;
                    pixels[pixelOffset + 3] = wallColor;
                } else {
                    pixels[pixelOffset] = wallColor;
                    pixels[pixelOffset + 512 + 1] = wallColor;
                    pixels[pixelOffset + 1024 + 2] = wallColor;
                    pixels[pixelOffset + 1536 + 3] = wallColor;
                }
            }
        } else if (!renderScenery(tileX, locType, tileY, locRotation)) {
            return false;
        }
    }
    locKey = SceneGraph::getKey(plane, MapLocs::GROUND_DECOR, tileX, tileY);
    if (locKey != INT64_C(0)) {
        locRotation = ((int)locKey >> 20) & 0x3;
        locShape = (int)ushr64(locKey, 32) & 2147483647;
        Ref<LocType> decorLocType = LocTypeList::get(locShape);
        return (decorLocType->mapscene == -1) || renderScenery(tileX, decorLocType, tileY, locRotation);
    }
    return true;
}

void MiniMap::drift() {
    static int s_cycles = 0;
    if (++s_cycles > 500) {
        s_cycles = 0;
        const int which = (int)(randomDouble() * 8.0);
        if (which & 1) compassAngleOffset += angleJitterStep;
        if (which & 2) zoomOffset += zoomJitterStep;
    }
    if (compassAngleOffset < -60) angleJitterStep = 2;
    if (compassAngleOffset > 60) angleJitterStep = -2;
    if (zoomOffset < -20) zoomJitterStep = 1;
    if (zoomOffset > 10) zoomJitterStep = -1;
}

void MiniMap::addMenuEntries(const Component& component, int mouseX, int mouseY) {
    if (state != 0 && state != 3) return;
    const int start = component.clickMaskStart[mouseY];
    if (mouseX < start || mouseX > start + component.clickMaskWidth[mouseY]) return;

    const int angle = (truncToInt(Camera::yaw) + compassAngleOffset) & 0x7FF;
    const int sin = ((zoomOffset + 256) * MathUtils::sin[angle]) >> 8, cos = ((zoomOffset + 256) * MathUtils::cos[angle]) >> 8;
    const int dx = mouseX - component.width / 2, dy = mouseY - component.height / 2;
    const int x = (PlayerList::self->xFine + ((dy * sin + dx * cos) >> 11)) >> 7;
    const int y = (PlayerList::self->yFine - ((dy * cos - dx * sin) >> 11)) >> 7;

    if (MiniMenu::isTargeting && (MiniMenu::targetMask & 0x40) != 0) {
        if (InterfaceList::getComponent(MiniMenu::targetInterfaceId, MiniMenu::targetChildId) == nullptr) MiniMenu::cancelTargeting();
        else MiniMenu::add(MiniMenu::targetCursorId, 1, " ->", x, MiniMenu::UNKNOWN_11, MiniMenu::targetVerb, y);
        return;
    }
    if (client::game == 1) MiniMenu::add(-1, 1, "", x, MiniMenu::UNKNOWN_36, LocalizedText::FACEHERE, y);
    MiniMenu::add(-1, 1, "", x, MiniMenu::WALK_HERE, MiniMenu::walkText, y);
}

void MiniMap::drawCompass(Component& component, int x, int y) {
    const int width = component.width, height = component.height;
    const int anchorX = Sprites::compass->width / 2, anchorY = Sprites::compass->height / 2;
    if (GlRenderer::enabled) {
        GlRaster::setClip(x, y, x + width, y + height);
        const Ref<Sprite> mask = component.getSprite(false);
        if (state < 3) castRef<GlSprite>(Sprites::compass)->renderRotated(x, y, width, height, anchorX, anchorY, truncToInt(Camera::yaw), 256, castRef<GlSprite>(mask));
        else if (mask != nullptr) mask->render(x, y);
    } else if (state < 3) {
        castRef<SoftwareSprite>(Sprites::compass)->renderRotated(x, y, width, height, anchorX, anchorY, truncToInt(Camera::yaw), component.clickMaskStart, component.clickMaskWidth);
    } else {
        SoftwareRaster::clearMasked(x, y, component.clickMaskStart, component.clickMaskWidth);
    }
}

} // namespace rt4
