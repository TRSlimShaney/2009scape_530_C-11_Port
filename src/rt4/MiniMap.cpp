#include "rt4/MiniMap.h"

#include <algorithm>
#include <cmath>

#include "rt4/Camera.h"
#include "rt4/Cheat.h"
#include "rt4/ClanChat.h"
#include "rt4/ClanMember.h"
#include "rt4/CollisionMap.h"
#include "rt4/Component.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/FrameBuffer.h"
#include "rt4/FriendsList.h"
#include "rt4/GlFont.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/IndexedSprite.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LoginManager.h"
#include "rt4/MapElementList.h"
#include "rt4/MapMarker.h"
#include "rt4/MathUtils.h"
#include "rt4/MsiType.h"
#include "rt4/MsiTypeList.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/PlainTile.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/ShapedTile.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/Sprites.h"
#include "rt4/Tile.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<int> > MiniMap::tileShapeMasks;
jvm::JArray<jvm::JArray<int> > MiniMap::tileShapeRotations;
jvm::JArray<int> MiniMap::locId;
jvm::JArray<int> MiniMap::locX;
jvm::JArray<int> MiniMap::locY;
jvm::JArray<jvm::Ref<MapMarker> > MiniMap::hintMapMarkers;
jvm::Ref<JagString> MiniMap::HIDDEN_OPTION_TEXT;
jvm::Ref<SoftwareSprite> MiniMap::softwareSprite;
jvm::Ref<Sprite> MiniMap::sprite;
int MiniMap::locs = 0;
int MiniMap::state = 0;
int MiniMap::zoomOffset = 0;
int MiniMap::compassAngleOffset = 0;
int MiniMap::angleJitterStep = 2;
int MiniMap::zoomJitterStep = 1;
int MiniMap::jitterTimer = 0;
int MiniMap::useCursor = -1;
int MiniMap::examineCursor = -1;
int MiniMap::selectedComponentId;

MiniMap::MiniMap() {
}

MiniMap::~MiniMap() {
}

void MiniMap::renderTile(jvm::JArray<int> pixels, int index, int plane, int tileX, int tileY) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[plane][tileX][tileY];
    if (tile == nullptr) {
        return;
    }
    jvm::Ref<PlainTile> plainTile = tile->plainTile;
    int shape = 0;
    if (plainTile != nullptr) {
        int flatColor = plainTile->flatColor;
        if (flatColor != 0) {
            for (shape = 0; shape < 4; shape++) {
                pixels[index] = flatColor;
                pixels[index + 1] = flatColor;
                pixels[index + 2] = flatColor;
                pixels[index + 3] = flatColor;
                index += 512;
            }
        }
        return;
    }
    jvm::Ref<ShapedTile> shapedTile = tile->shapedTile;
    if (shapedTile == nullptr) {
        return;
    }
    shape = shapedTile->shape;
    int rotation = shapedTile->rotation;
    int textureColor = shapedTile->textureId;
    int shapeColor = shapedTile->flatColor;
    jvm::JArray<int> shapeMask = tileShapeMasks[shape];
    jvm::JArray<int> rotationMap = tileShapeRotations[rotation];
    int maskIndex = 0;
    int row = 0;
    if (textureColor != 0) {
        for (row = 0; row < 4; row++) {
            pixels[index] = shapeMask[rotationMap[maskIndex++]] == 0 ? textureColor : shapeColor;
            pixels[index + 1] = shapeMask[rotationMap[maskIndex++]] == 0 ? textureColor : shapeColor;
            pixels[index + 2] = shapeMask[rotationMap[maskIndex++]] == 0 ? textureColor : shapeColor;
            pixels[index + 3] = shapeMask[rotationMap[maskIndex++]] == 0 ? textureColor : shapeColor;
            index += 512;
        }
        return;
    }
    for (row = 0; row < 4; row++) {
        if (shapeMask[rotationMap[maskIndex++]] != 0) {
            pixels[index] = shapeColor;
        }
        if (shapeMask[rotationMap[maskIndex++]] != 0) {
            pixels[index + 1] = shapeColor;
        }
        if (shapeMask[rotationMap[maskIndex++]] != 0) {
            pixels[index + 2] = shapeColor;
        }
        if (shapeMask[rotationMap[maskIndex++]] != 0) {
            pixels[index + 3] = shapeColor;
        }
        index += 512;
    }
}

bool MiniMap::renderMap(int plane) {
    int pixelCount = 0;
    int i = 0;
    int pixelOffset = 0;
    int j = 0;
    if (softwareSprite == nullptr) {
        if (GlRenderer::enabled || (sprite == nullptr)) {
            softwareSprite = jvm::jnew<SoftwareSprite>(512, 512);
        } else {
            softwareSprite = jvm::jcast<SoftwareSprite>(sprite);
        }
        jvm::JArray<int> pixelData = softwareSprite->pixels;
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
                int64_t groundDecorKey = SceneGraph::getGroundDecorKey(Player::plane, i + 0, pixelOffset);
                if (groundDecorKey != INT64_C(0)) {
                    jvm::Ref<LocType> locType = LocTypeList::get((int)(jvm::lushr(groundDecorKey, 32)) & 2147483647);
                    int mapFunction = locType->mapfunction;
                    int adjustedX = 0;
                    if (locType->multiLocs != nullptr) {
                        for (adjustedX = 0; adjustedX < locType->multiLocs.length(); adjustedX++) {
                            if (locType->multiLocs[adjustedX] != -1) {
                                jvm::Ref<LocType> multiLocType = LocTypeList::get(locType->multiLocs[adjustedX]);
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
                            jvm::JArray<jvm::JArray<int> > collisionFlags = PathFinder::collisionMaps[Player::plane]->flags;
                            for (int step = 0; step < 10; step++) {
                                int direction = jvm::d2i((jvm::mathRandom() * 4.0));
                                if (direction == 0 && adjustedX > 0 && i - 3 < adjustedX && (collisionFlags[adjustedX - 1][adjustedY] & 0x12C0108) == 0) {
                                    adjustedX--;
                                }
                                if (direction == 1 && adjustedX < 103 && i + 3 > adjustedX && (collisionFlags[adjustedX + 1][adjustedY] & 0x12C0180) == 0) {
                                    adjustedX++;
                                }
                                if (direction == 2 && adjustedY > 0 && pixelOffset - 3 < adjustedY && (collisionFlags[adjustedX][adjustedY - 1] & 0x12C0102) == 0) {
                                    adjustedY--;
                                }
                                if (direction == 3 && adjustedY < 103 && adjustedY < pixelOffset + 3 && (collisionFlags[adjustedX][adjustedY + 1] & 0x12C0120) == 0) {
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
    int fogColor = ((jvm::d2i((jvm::mathRandom() * 20.0)) + 238 - 10) << 8) + ((jvm::d2i((jvm::mathRandom() * 20.0)) + 238 - 10) << 16) + jvm::d2i((jvm::mathRandom() * 20.0)) + 228;
    pixelCount = (jvm::d2i((jvm::mathRandom() * 20.0)) + 238 - 10) << 16;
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
        jvm::JArray<int> glPixels = softwareSprite->pixels;
        pixelOffset = glPixels.length();
        for (j = 0; j < pixelOffset; j++) {
            if (glPixels[j] == 0) {
                glPixels[j] = 1;
            }
        }
        sprite = jvm::jnew<GlSprite>(softwareSprite);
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

void MiniMap::render(int mapAngle, int y, int x, jvm::Ref<Component> component) {
    client::audioLoop();
    if (GlRenderer::enabled) {
        GlRaster::setClip(x, y, x + component->width, y + component->height);
    } else {
        SoftwareRaster::setClip(x, y, x + component->width, y + component->height);
    }
    if (state != 2 && MiniMap::state != 5 && MiniMap::sprite != nullptr) {
        int totalAngle = (compassAngleOffset + jvm::d2i(Camera::yawTarget)) & 0x7FF;
        int playerMapX = PlayerList::self->xFine / 32 + 48;
        int playerMapY = 464 - PlayerList::self->yFine / 32;
        if (GlRenderer::enabled) {
            (jvm::jcast<GlSprite>(sprite))->renderRotatedTransparent(x, y, component->width, component->height, playerMapX, playerMapY, totalAngle, zoomOffset + 256, jvm::jcast<GlSprite>(component->getSprite(false)));
        } else {
            (jvm::jcast<SoftwareSprite>(sprite))->renderRotated(x, y, component->width, component->height, playerMapX, playerMapY, totalAngle, zoomOffset + 256, component->clickMaskStart, component->clickMaskWidth);
        }
        int i = 0;
        int j = 0;
        int sinAngle = 0;
        int cosAngle = 0;
        int screenDX = 0;
        int screenDY = 0;
        int labelWidth = 0;
        int labelColor = 0;
        if (LoginManager::mapElementList != nullptr) {
            for (int k = 0; k < LoginManager::mapElementList->count; k++) {
                if (LoginManager::mapElementList->isMinimapLabelVisible(k)) {
                    i = (LoginManager::mapElementList->coordX[k] - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    sinAngle = MathUtils::sin[totalAngle];
                    cosAngle = MathUtils::cos[totalAngle];
                    jvm::Ref<Font> labelFont = Fonts::p11Full;
                    int scaledSin = jvm::idiv(sinAngle * 256, (zoomOffset + 256));
                    j = (LoginManager::mapElementList->coordY[k] - Camera::originY) * 4 + 2 - PlayerList::self->yFine / 32;
                    int scaledCos = jvm::idiv(cosAngle * 256, (zoomOffset + 256));
                    screenDY = (j * scaledCos - i * scaledSin) >> 16;
                    if (LoginManager::mapElementList->getLabelSize(k) == 1) {
                        labelFont = Fonts::p12Full;
                    }
                    if (LoginManager::mapElementList->getLabelSize(k) == 2) {
                        labelFont = Fonts::b12Full;
                    }
                    screenDX = (scaledSin * j + scaledCos * i) >> 16;
                    labelWidth = labelFont->getMaxLineWidth(LoginManager::mapElementList->names[k], 100);
                    int labelX = screenDX - labelWidth / 2;
                    if (labelX >= -component->width && labelX <= component->width && screenDY >= -component->height && screenDY <= component->height) {
                        labelColor = 16777215;
                        if (LoginManager::mapElementList->colors[k] != -1) {
                            labelColor = LoginManager::mapElementList->colors[k];
                        }
                        if (GlRenderer::enabled) {
                            GlFont::setLineMask(jvm::jcast<GlSprite>(component->getSprite(false)));
                        } else {
                            SoftwareRaster::setLineMasks(component->clickMaskStart, component->clickMaskWidth);
                        }
                        labelFont->renderParagraphAlpha(LoginManager::mapElementList->names[k], x + labelX + component->width / 2, y + component->height / 2 + -screenDY, labelWidth, 50, labelColor, 0, 1, 0, 0);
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
            jvm::Ref<LocType> locType = LocTypeList::get(locId[i]);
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
                jvm::Ref<LinkedList> objStack = SceneGraph::objStacks[Player::plane][i][j];
                if (objStack != nullptr) {
                    cosAngle = i * 4 + 2 - PlayerList::self->xFine / 32;
                    screenDX = j * 4 + 2 - PlayerList::self->yFine / 32;
                    renderMapIcon(component, Sprites::mapdots[0], screenDX, cosAngle, y, x);
                }
            }
        }
        for (i = 0; i < NpcList::size; i++) {
            jvm::Ref<Npc> npc = NpcList::npcs[NpcList::ids[i]];
            if (npc != nullptr && npc->isVisible()) {
                jvm::Ref<NpcType> npcType = npc->type;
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
            jvm::Ref<Player> player = PlayerList::players[PlayerList::ids[i]];
            if (player != nullptr && player->isVisible()) {
                cosAngle = player->yFine / 32 - PlayerList::self->yFine / 32;
                sinAngle = player->xFine / 32 - PlayerList::self->xFine / 32;
                int64_t encodedName = player->username->encode37();
                bool isFriend = false;
                for (labelWidth = 0; labelWidth < FriendsList::size; labelWidth++) {
                    if (encodedName == FriendsList::encodedUsernames[labelWidth] && FriendsList::worlds[labelWidth] != 0) {
                        isFriend = true;
                        break;
                    }
                }
                bool isClanMember = false;
                for (labelColor = 0; labelColor < ClanChat::size; labelColor++) {
                    if (encodedName == ClanChat::members[labelColor]->key) {
                        isClanMember = true;
                        break;
                    }
                }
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
        jvm::JArray<jvm::Ref<MapMarker> > markers = hintMapMarkers;
        for (j = 0; j < markers.length(); j++) {
            jvm::Ref<MapMarker> marker = markers[j];
            if (marker != nullptr && marker->type != 0 && client::loop % 20 < 10) {
                if (marker->type == 1 && marker->actorTargetId >= 0 && marker->actorTargetId < NpcList::npcs.length()) {
                    jvm::Ref<Npc> hintNpc = NpcList::npcs[marker->actorTargetId];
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
                    jvm::Ref<Player> hintPlayer = PlayerList::players[marker->actorTargetId];
                    if (hintPlayer != nullptr) {
                        screenDY = hintPlayer->yFine / 32 - PlayerList::self->yFine / 32;
                        screenDX = hintPlayer->xFine / 32 - PlayerList::self->xFine / 32;
                        renderHintMarker(marker->arrowSpriteId, y, x, screenDX, screenDY, component);
                    }
                }
            }
        }
        if (LoginManager::mapFlagX != 0) {
            i = LoginManager::mapFlagX * 4 + 2 - PlayerList::self->xFine / 32;
            j = LoginManager::mapFlagY * 4 + 2 - PlayerList::self->yFine / 32;
            renderMapIcon(component, Sprites::mapflags, j, i, y, x);
        }
        if (GlRenderer::enabled) {
            GlRaster::fillRect(x + component->width / 2 - 1, y + -1 - -(component->height / 2), 3, 3, 16777215);
        } else {
            SoftwareRaster::fillRect(component->width / 2 + x - 1, component->height / 2 + -1 + y, 3, 3, 16777215);
        }
    } else if (GlRenderer::enabled) {
        jvm::Ref<Sprite> bgSprite = component->getSprite(false);
        if (bgSprite != nullptr) {
            bgSprite->render(x, y);
        }
    } else {
        SoftwareRaster::clearMaskedRegion(x, y, component->clickMaskStart, component->clickMaskWidth);
    }
    InterfaceList::rectangleRedraw[mapAngle] = true;
}

void MiniMap::renderMapIcon(jvm::Ref<Component> component, jvm::Ref<Sprite> icon, int dx, int dy, int offsetY, int offsetX) {
    if (icon == nullptr) {
        return;
    }
    int distSq = dy * dy + dx * dx;
    int mapAngle = (compassAngleOffset + jvm::d2i(Camera::yawTarget)) & 0x7FF;
    int maxRadius = std::max<int>(component->width / 2, component->height / 2) + 10;
    if (maxRadius * maxRadius < distSq) {
        return;
    }
    int sinRaw = MathUtils::sin[mapAngle];
    int scaledSin = jvm::idiv(sinRaw * 256, (zoomOffset + 256));
    int cosRaw = MathUtils::cos[mapAngle];
    int scaledCos = jvm::idiv(cosRaw * 256, (zoomOffset + 256));
    int screenX = (scaledSin * dx + dy * scaledCos) >> 16;
    int screenY = (scaledCos * dx - dy * scaledSin) >> 16;
    if (GlRenderer::enabled) {
        (jvm::jcast<GlSprite>(icon))->renderClipped(component->width / 2 + offsetX + screenX - icon->innerWidth / 2, component->height / 2 + offsetY - (screenY + icon->innerHeight / 2), jvm::jcast<GlSprite>(component->getSprite(false)));
    } else {
        (jvm::jcast<SoftwareSprite>(icon))->drawClipped(component->width / 2 + offsetX + screenX - icon->innerWidth / 2, -(icon->innerHeight / 2) + component->height / 2 + offsetY + -screenY, component->clickMaskStart, component->clickMaskWidth);
    }
}

void MiniMap::renderHintMarker(int hintId, int offsetY, int offsetX, int dy, int dx, jvm::Ref<Component> component) {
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
    int mapAngle = (compassAngleOffset + jvm::d2i(Camera::yawTarget)) & 0x7FF;
    int cosRaw = MathUtils::cos[mapAngle];
    int sinRaw = MathUtils::sin[mapAngle];
    int scaledSin = jvm::idiv(sinRaw * 256, (zoomOffset + 256));
    int scaledCos = jvm::idiv(cosRaw * 256, (zoomOffset + 256));
    int screenX = (dx * scaledSin + scaledCos * dy) >> 16;
    int screenY = (dx * scaledCos - scaledSin * dy) >> 16;
    double angle = std::atan2((double)screenX, (double)screenY);
    int edgeX = jvm::d2i((std::sin(angle) * (double)minRadius));
    int edgeY = jvm::d2i((std::cos(angle) * (double)minRadius));
    if (GlRenderer::enabled) {
        (jvm::jcast<GlSprite>(Sprites::hintMapEdge[hintId]))->renderRotatedFixed((component->width / 2 + offsetX + edgeX) * 16, (component->height / 2 + offsetY - edgeY) * 16, jvm::d2i((angle * 10430.378)));
    } else {
        (jvm::jcast<SoftwareSprite>(Sprites::hintMapEdge[hintId]))->drawRotatedFixed(edgeX + component->width / 2 + offsetX - 10, component->height / 2 + -10 + offsetY + -edgeY, angle);
    }
}

jvm::Ref<JagString> MiniMap::getTargetVerb(jvm::Ref<Component> component) {
    if (InterfaceList::getServerActiveProperties(component)->getTargetMask() == 0) {
        return nullptr;
    } else if ((component->optionCircumfix == nullptr) || (component->optionCircumfix->trim()->length() == 0)) {
        return Cheat::qaOpTest ? HIDDEN_OPTION_TEXT : jvm::Ref<JagString>();
    } else {
        return component->optionCircumfix;
    }
}

bool MiniMap::renderScenery(int tileX, jvm::Ref<LocType> locType, int tileY, int rotation) {
    jvm::Ref<MsiType> msiType = MsiTypeList::get(locType->mapscene);
    if (msiType->spriteId == -1) {
        return true;
    }
    if (locType->mapSceneRotated) {
        int adjustedRotation = rotation + locType->mapSceneAngleOffset;
        rotation = adjustedRotation & 0x3;
    } else {
        rotation = 0;
    }
    jvm::Ref<SoftwareIndexedSprite> indexedSprite = msiType->getSprite(rotation);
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

void MiniMap::renderHeadHints(int viewWidth, int viewX, int viewHeight, int zoomFactor, int viewDepth, int viewY) {
    int i = 0;
    jvm::JArray<jvm::Ref<MapMarker> > markers = hintMapMarkers;
    while (markers.length() > i) {
        jvm::Ref<MapMarker> marker = markers[i];
        if (marker != nullptr && marker->type == 2) {
            ScriptRunner::projectToScreen(viewWidth >> 1, viewDepth, ((marker->targetY - Camera::originY) << 7) + marker->targetYFine, marker->targetHeight * 2, viewHeight >> 1, marker->targetXFine + ((marker->targetX - Camera::originX) << 7), zoomFactor);
            if (ScriptRunner::screenX > -1 && client::loop % 20 < 10) {
                Sprites::headhints[marker->arrowSpriteId]->render(viewX + ScriptRunner::screenX - 12, viewY + -28 - -ScriptRunner::screenY);
            }
        }
        i++;
    }
}

bool MiniMap::renderMapTileFeatures(int tileX, int fogColor, int tileY, int waterColor, int plane) {
    int64_t locKey = SceneGraph::getWallKey(plane, tileX + 0, tileY);
    int locRotation = 0;
    int locShape = 0;
    int locId = 0;
    jvm::Ref<LocType> locType;
    int wallColor = 0;
    jvm::JArray<int> pixels;
    int pixelOffset = 0;
    if (locKey != INT64_C(0)) {
        locRotation = ((int)locKey >> 20) & 0x3;
        locShape = ((int)locKey >> 14) & 0x1F;
        locId = 2147483647 & (int)(jvm::lushr(locKey, 32));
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
    locKey = SceneGraph::getSceneryKey(plane, tileX + 0, tileY);
    if (locKey != INT64_C(0)) {
        locRotation = ((int)locKey >> 20) & 0x3;
        locShape = ((int)locKey >> 14) & 0x1F;
        locId = (int)(jvm::lushr(locKey, 32)) & 2147483647;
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
    locKey = SceneGraph::getGroundDecorKey(plane, tileX + 0, tileY);
    if (locKey != INT64_C(0)) {
        locRotation = ((int)locKey >> 20) & 0x3;
        locShape = (int)(jvm::lushr(locKey, 32)) & 2147483647;
        jvm::Ref<LocType> decorLocType = LocTypeList::get(locShape);
        return (decorLocType->mapscene == -1) || renderScenery(tileX, decorLocType, tileY, locRotation);
    }
    return true;
}

// static initializers, in Java's textual order
void MiniMap::clinit() {
    tileShapeMasks = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, jvm::JArray<int>{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        jvm::JArray<int>{1, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1}, jvm::JArray<int>{1, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0},
        jvm::JArray<int>{0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1}, jvm::JArray<int>{0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        jvm::JArray<int>{1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1}, jvm::JArray<int>{1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0},
        jvm::JArray<int>{0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0}, jvm::JArray<int>{1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 1, 1},
        jvm::JArray<int>{1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, jvm::JArray<int>{0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1},
        jvm::JArray<int>{0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1}};
    tileShapeRotations = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, jvm::JArray<int>{12, 8, 4, 0, 13, 9, 5, 1, 14, 10, 6, 2, 15, 11, 7, 3},
        jvm::JArray<int>{15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0}, jvm::JArray<int>{3, 7, 11, 15, 2, 6, 10, 14, 1, 5, 9, 13, 0, 4, 8, 12}};
    locId = jvm::JArray<int>(1000);
    locX = jvm::JArray<int>(1000);
    locY = jvm::JArray<int>(1000);
    hintMapMarkers = jvm::JArray<jvm::Ref<MapMarker> >(4);
    HIDDEN_OPTION_TEXT = JagString::parse(jvm::String("Hidden)2use"));
}

} // namespace rt4
