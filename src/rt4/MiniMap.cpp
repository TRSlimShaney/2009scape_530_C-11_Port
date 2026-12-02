// rt4/MiniMap.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MiniMap ---------------------------------------------------------------

jvm::JArray<jvm::JArray<jint> > MiniMap::tileShapeMasks;
jvm::JArray<jvm::JArray<jint> > MiniMap::tileShapeRotations;
jvm::JArray<jint> MiniMap::locId;
jvm::JArray<jint> MiniMap::locX;
jvm::JArray<jint> MiniMap::locY;
jvm::JArray<jvm::Ref<MapMarker> > MiniMap::hintMapMarkers;
jvm::Ref<JagString> MiniMap::HIDDEN_OPTION_TEXT;
jvm::Ref<SoftwareSprite> MiniMap::softwareSprite;
jvm::Ref<Sprite> MiniMap::sprite;
jint MiniMap::locs = 0;
jint MiniMap::state = 0;
jint MiniMap::zoomOffset = 0;
jint MiniMap::compassAngleOffset = 0;
jint MiniMap::angleJitterStep = 2;
jint MiniMap::zoomJitterStep = 1;
jint MiniMap::jitterTimer = 0;
jint MiniMap::useCursor = -1;
jint MiniMap::examineCursor = -1;
jint MiniMap::selectedComponentId;

MiniMap::MiniMap() {
}

MiniMap::~MiniMap() {
}

// client!ma.a ([IIIIII)V
void MiniMap::renderTile(jvm::JArray<jint> pixels, jint index, jint plane, jint tileX, jint tileY) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[plane][tileX][tileY];
    if (tile == nullptr) {
        return;
    }
    jvm::Ref<PlainTile> plainTile = tile->plainTile;
    jint shape = 0;
    if (plainTile != nullptr) {
        jint flatColor = plainTile->flatColor;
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
    jint rotation = shapedTile->rotation;
    jint textureColor = shapedTile->textureId;
    jint shapeColor = shapedTile->flatColor;
    jvm::JArray<jint> shapeMask = MiniMap::tileShapeMasks[shape];
    jvm::JArray<jint> rotationMap = MiniMap::tileShapeRotations[rotation];
    jint maskIndex = 0;
    jint row = 0;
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

// client!kl.b (II)Z
jboolean MiniMap::renderMap(jint plane) {
    jint pixelCount = 0;
    jint i = 0;
    jint pixelOffset = 0;
    jint j = 0;
    if (MiniMap::softwareSprite == nullptr) {
        if (GlRenderer::enabled || (MiniMap::sprite == nullptr)) {
            MiniMap::softwareSprite = jvm::jnew<SoftwareSprite>(512, 512);
        } else {
            MiniMap::softwareSprite = jvm::jcast<SoftwareSprite>(MiniMap::sprite);
        }
        jvm::JArray<jint> pixelData = MiniMap::softwareSprite->pixels;
        pixelCount = pixelData.length();
        for (i = 0; i < pixelCount; i++) {
            pixelData[i] = 1;
        }
        for (i = 1; i < 103; i++) {
            pixelOffset = 4 * 512 * (103 - i) + 24628;
            for (j = 1; j < 103; j++) {
                if ((SceneGraph::renderFlags[plane][j][i] & 0x18) == 0) {
                    MiniMap::renderTile(pixelData, pixelOffset, plane, j, i);
                }
                if (plane < 3 && (SceneGraph::renderFlags[plane + 1][j][i] & 0x8) != 0) {
                    MiniMap::renderTile(pixelData, pixelOffset, plane + 1, j, i);
                }
                pixelOffset += 4;
            }
        }
        MiniMap::locs = 0;
        for (i = 0; i < 104; i++) {
            for (pixelOffset = 0; pixelOffset < 104; pixelOffset++) {
                jlong groundDecorKey = SceneGraph::getGroundDecorKey(Player::plane, i + 0, pixelOffset);
                if (groundDecorKey != INT64_C(0)) {
                    jvm::Ref<LocType> locType = LocTypeList::get((jint)(jvm::lushr(groundDecorKey, 32)) & 2147483647);
                    jint mapFunction = locType->mapfunction;
                    jint adjustedX = 0;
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
                        jint adjustedY = pixelOffset;
                        adjustedX = i;
                        if (mapFunction != 22 && mapFunction != 29 && mapFunction != 34 && mapFunction != 36 && mapFunction != 46 && mapFunction != 47 && mapFunction != 48) {
                            jvm::JArray<jvm::JArray<jint> > collisionFlags = PathFinder::collisionMaps[Player::plane]->flags;
                            for (jint step = 0; step < 10; step++) {
                                jint direction = jvm::d2i((jvm::mathRandom() * 4.0));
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
                        MiniMap::locId[MiniMap::locs] = locType->id;
                        MiniMap::locX[MiniMap::locs] = adjustedX;
                        MiniMap::locY[MiniMap::locs] = adjustedY;
                        MiniMap::locs++;
                    }
                }
            }
        }
    }
    MiniMap::softwareSprite->makeTarget();
    jint fogColor = ((jvm::d2i((jvm::mathRandom() * 20.0)) + 238 - 10) << 8) + ((jvm::d2i((jvm::mathRandom() * 20.0)) + 238 - 10) << 16) + jvm::d2i((jvm::mathRandom() * 20.0)) + 228;
    pixelCount = (jvm::d2i((jvm::mathRandom() * 20.0)) + 238 - 10) << 16;
    for (i = 1; i < 103; i++) {
        for (pixelOffset = 1; pixelOffset < 103; pixelOffset++) {
            if ((SceneGraph::renderFlags[plane][pixelOffset][i] & 0x18) == 0 && !MiniMap::renderMapTileFeatures(pixelOffset, fogColor, i, pixelCount, plane)) {
                if (GlRenderer::enabled) {
                    SoftwareRaster::pixels = nullptr;
                } else {
                    SoftwareRaster::frameBuffer->makeTarget();
                }
                return false;
            }
            if (plane < 3 && (SceneGraph::renderFlags[plane + 1][pixelOffset][i] & 0x8) != 0 && !MiniMap::renderMapTileFeatures(pixelOffset, fogColor, i, pixelCount, plane + 1)) {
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
        jvm::JArray<jint> glPixels = MiniMap::softwareSprite->pixels;
        pixelOffset = glPixels.length();
        for (j = 0; j < pixelOffset; j++) {
            if (glPixels[j] == 0) {
                glPixels[j] = 1;
            }
        }
        MiniMap::sprite = jvm::jnew<GlSprite>(MiniMap::softwareSprite);
    } else {
        MiniMap::sprite = MiniMap::softwareSprite;
    }
    if (GlRenderer::enabled) {
        SoftwareRaster::pixels = nullptr;
    } else {
        SoftwareRaster::frameBuffer->makeTarget();
    }
    MiniMap::softwareSprite = nullptr;
    return true;
}

// client!ed.a (IBIILclient!be;)V
void MiniMap::render(jint mapAngle, jint y, jint x, jvm::Ref<Component> component) {
    client::audioLoop();
    if (GlRenderer::enabled) {
        GlRaster::setClip(x, y, x + component->width, y + component->height);
    } else {
        SoftwareRaster::setClip(x, y, x + component->width, y + component->height);
    }
    if (MiniMap::state != 2 && MiniMap::state != 5 && MiniMap::sprite != nullptr) {
        jint totalAngle = (MiniMap::compassAngleOffset + jvm::d2i(Camera::yawTarget)) & 0x7FF;
        jint playerMapX = PlayerList::self->xFine / 32 + 48;
        jint playerMapY = 464 - PlayerList::self->yFine / 32;
        if (GlRenderer::enabled) {
            (jvm::jcast<GlSprite>(MiniMap::sprite))->renderRotatedTransparent(x, y, component->width, component->height, playerMapX, playerMapY, totalAngle, MiniMap::zoomOffset + 256, jvm::jcast<GlSprite>(component->getSprite(false)));
        } else {
            (jvm::jcast<SoftwareSprite>(MiniMap::sprite))->renderRotated(x, y, component->width, component->height, playerMapX, playerMapY, totalAngle, MiniMap::zoomOffset + 256, component->clickMaskStart, component->clickMaskWidth);
        }
        jint i = 0;
        jint j = 0;
        jint sinAngle = 0;
        jint cosAngle = 0;
        jint screenDX = 0;
        jint screenDY = 0;
        jint labelWidth = 0;
        jint labelColor = 0;
        if (LoginManager::mapElementList != nullptr) {
            for (jint k = 0; k < LoginManager::mapElementList->count; k++) {
                if (LoginManager::mapElementList->isMinimapLabelVisible(k)) {
                    i = (LoginManager::mapElementList->coordX[k] - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    sinAngle = MathUtils::sin[totalAngle];
                    cosAngle = MathUtils::cos[totalAngle];
                    jvm::Ref<Font> labelFont = Fonts::p11Full;
                    jint scaledSin = jvm::idiv(sinAngle * 256, (MiniMap::zoomOffset + 256));
                    j = (LoginManager::mapElementList->coordY[k] - Camera::originY) * 4 + 2 - PlayerList::self->yFine / 32;
                    jint scaledCos = jvm::idiv(cosAngle * 256, (MiniMap::zoomOffset + 256));
                    screenDY = (j * scaledCos - i * scaledSin) >> 16;
                    if (LoginManager::mapElementList->getLabelSize(k) == 1) {
                        labelFont = Fonts::p12Full;
                    }
                    if (LoginManager::mapElementList->getLabelSize(k) == 2) {
                        labelFont = Fonts::b12Full;
                    }
                    screenDX = (scaledSin * j + scaledCos * i) >> 16;
                    labelWidth = labelFont->getMaxLineWidth(LoginManager::mapElementList->names[k], 100);
                    jint labelX = screenDX - labelWidth / 2;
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
        for (i = 0; i < MiniMap::locs; i++) {
            j = MiniMap::locX[i] * 4 + 2 - PlayerList::self->xFine / 32;
            sinAngle = MiniMap::locY[i] * 4 + 2 - PlayerList::self->yFine / 32;
            jvm::Ref<LocType> locType = LocTypeList::get(MiniMap::locId[i]);
            if (locType->multiLocs != nullptr) {
                locType = locType->getMultiLoc();
                if ((locType == nullptr) || (locType->mapfunction == -1)) {
                    continue;
                }
            }
            MiniMap::renderMapIcon(component, Sprites::mapfuncs[locType->mapfunction], sinAngle, j, y, x);
        }
        for (i = 0; i < 104; i++) {
            for (j = 0; j < 104; j++) {
                jvm::Ref<LinkedList> objStack = SceneGraph::objStacks[Player::plane][i][j];
                if (objStack != nullptr) {
                    cosAngle = i * 4 + 2 - PlayerList::self->xFine / 32;
                    screenDX = j * 4 + 2 - PlayerList::self->yFine / 32;
                    MiniMap::renderMapIcon(component, Sprites::mapdots[0], screenDX, cosAngle, y, x);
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
                        MiniMap::renderMapIcon(component, Sprites::mapdots[1], screenDX, cosAngle, y, x);
                    } else {
                        MiniMap::renderMapIcon(component, Sprites::mapfuncs[npcType->minimapmarkerobjectentry], screenDX, cosAngle, y, x);
                    }
                }
            }
        }
        for (i = 0; i < PlayerList::size; i++) {
            jvm::Ref<Player> player = PlayerList::players[PlayerList::ids[i]];
            if (player != nullptr && player->isVisible()) {
                cosAngle = player->yFine / 32 - PlayerList::self->yFine / 32;
                sinAngle = player->xFine / 32 - PlayerList::self->xFine / 32;
                jlong encodedName = player->username->encode37();
                jboolean isFriend = false;
                for (labelWidth = 0; labelWidth < FriendsList::size; labelWidth++) {
                    if (encodedName == FriendsList::encodedUsernames[labelWidth] && FriendsList::worlds[labelWidth] != 0) {
                        isFriend = true;
                        break;
                    }
                }
                jboolean isClanMember = false;
                for (labelColor = 0; labelColor < ClanChat::size; labelColor++) {
                    if (encodedName == ClanChat::members[labelColor]->key) {
                        isClanMember = true;
                        break;
                    }
                }
                jboolean isTeammate = PlayerList::self->team != 0 && player->team != 0 && player->team == PlayerList::self->team;
                if (isFriend) {
                    MiniMap::renderMapIcon(component, Sprites::mapdots[3], cosAngle, sinAngle, y, x);
                } else if (isClanMember) {
                    MiniMap::renderMapIcon(component, Sprites::mapdots[5], cosAngle, sinAngle, y, x);
                } else if (isTeammate) {
                    MiniMap::renderMapIcon(component, Sprites::mapdots[4], cosAngle, sinAngle, y, x);
                } else {
                    MiniMap::renderMapIcon(component, Sprites::mapdots[2], cosAngle, sinAngle, y, x);
                }
            }
        }
        jvm::JArray<jvm::Ref<MapMarker> > markers = MiniMap::hintMapMarkers;
        for (j = 0; j < markers.length(); j++) {
            jvm::Ref<MapMarker> marker = markers[j];
            if (marker != nullptr && marker->type != 0 && client::loop % 20 < 10) {
                if (marker->type == 1 && marker->actorTargetId >= 0 && marker->actorTargetId < NpcList::npcs.length()) {
                    jvm::Ref<Npc> hintNpc = NpcList::npcs[marker->actorTargetId];
                    if (hintNpc != nullptr) {
                        screenDX = hintNpc->xFine / 32 - PlayerList::self->xFine / 32;
                        screenDY = hintNpc->yFine / 32 - PlayerList::self->yFine / 32;
                        MiniMap::renderHintMarker(marker->arrowSpriteId, y, x, screenDX, screenDY, component);
                    }
                }
                if (marker->type == 2) {
                    cosAngle = (marker->targetX - Camera::originX) * 4 + 2 - PlayerList::self->xFine / 32;
                    screenDX = (-Camera::originY + marker->targetY) * 4 + 2 - PlayerList::self->yFine / 32;
                    MiniMap::renderHintMarker(marker->arrowSpriteId, y, x, cosAngle, screenDX, component);
                }
                if (marker->type == 10 && marker->actorTargetId >= 0 && PlayerList::players.length() > marker->actorTargetId) {
                    jvm::Ref<Player> hintPlayer = PlayerList::players[marker->actorTargetId];
                    if (hintPlayer != nullptr) {
                        screenDY = hintPlayer->yFine / 32 - PlayerList::self->yFine / 32;
                        screenDX = hintPlayer->xFine / 32 - PlayerList::self->xFine / 32;
                        MiniMap::renderHintMarker(marker->arrowSpriteId, y, x, screenDX, screenDY, component);
                    }
                }
            }
        }
        if (LoginManager::mapFlagX != 0) {
            i = LoginManager::mapFlagX * 4 + 2 - PlayerList::self->xFine / 32;
            j = LoginManager::mapFlagY * 4 + 2 - PlayerList::self->yFine / 32;
            MiniMap::renderMapIcon(component, Sprites::mapflags, j, i, y, x);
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

// client!em.a (Lclient!be;Lclient!qf;IIIBI)V
void MiniMap::renderMapIcon(jvm::Ref<Component> component, jvm::Ref<Sprite> icon, jint dx, jint dy, jint offsetY, jint offsetX) {
    if (icon == nullptr) {
        return;
    }
    jint distSq = dy * dy + dx * dx;
    jint mapAngle = (MiniMap::compassAngleOffset + jvm::d2i(Camera::yawTarget)) & 0x7FF;
    jint maxRadius = std::max<jint>(component->width / 2, component->height / 2) + 10;
    if (maxRadius * maxRadius < distSq) {
        return;
    }
    jint sinRaw = MathUtils::sin[mapAngle];
    jint scaledSin = jvm::idiv(sinRaw * 256, (MiniMap::zoomOffset + 256));
    jint cosRaw = MathUtils::cos[mapAngle];
    jint scaledCos = jvm::idiv(cosRaw * 256, (MiniMap::zoomOffset + 256));
    jint screenX = (scaledSin * dx + dy * scaledCos) >> 16;
    jint screenY = (scaledCos * dx - dy * scaledSin) >> 16;
    if (GlRenderer::enabled) {
        (jvm::jcast<GlSprite>(icon))->renderClipped(component->width / 2 + offsetX + screenX - icon->innerWidth / 2, component->height / 2 + offsetY - (screenY + icon->innerHeight / 2), jvm::jcast<GlSprite>(component->getSprite(false)));
    } else {
        (jvm::jcast<SoftwareSprite>(icon))->drawClipped(component->width / 2 + offsetX + screenX - icon->innerWidth / 2, -(icon->innerHeight / 2) + component->height / 2 + offsetY + -screenY, component->clickMaskStart, component->clickMaskWidth);
    }
}

// client!hi.a (IIIIILclient!be;Z)V
void MiniMap::renderHintMarker(jint hintId, jint offsetY, jint offsetX, jint dy, jint dx, jvm::Ref<Component> component) {
    jint distSq = dy * dy + dx * dx;
    if (distSq > 360000) {
        return;
    }
    jint minRadius = std::min<jint>(component->width / 2, component->height / 2);
    if (minRadius * minRadius >= distSq) {
        MiniMap::renderMapIcon(component, Sprites::mapmarkhints[hintId], dx, dy, offsetY, offsetX);
        return;
    }
    minRadius -= 10;
    jint mapAngle = (MiniMap::compassAngleOffset + jvm::d2i(Camera::yawTarget)) & 0x7FF;
    jint cosRaw = MathUtils::cos[mapAngle];
    jint sinRaw = MathUtils::sin[mapAngle];
    jint scaledSin = jvm::idiv(sinRaw * 256, (MiniMap::zoomOffset + 256));
    jint scaledCos = jvm::idiv(cosRaw * 256, (MiniMap::zoomOffset + 256));
    jint screenX = (dx * scaledSin + scaledCos * dy) >> 16;
    jint screenY = (dx * scaledCos - scaledSin * dy) >> 16;
    jdouble angle = std::atan2((jdouble)screenX, (jdouble)screenY);
    jint edgeX = jvm::d2i((std::sin(angle) * (jdouble)minRadius));
    jint edgeY = jvm::d2i((std::cos(angle) * (jdouble)minRadius));
    if (GlRenderer::enabled) {
        (jvm::jcast<GlSprite>(Sprites::hintMapEdge[hintId]))->renderRotatedFixed((component->width / 2 + offsetX + edgeX) * 16, (component->height / 2 + offsetY - edgeY) * 16, jvm::d2i((angle * 10430.378)));
    } else {
        (jvm::jcast<SoftwareSprite>(Sprites::hintMapEdge[hintId]))->drawRotatedFixed(edgeX + component->width / 2 + offsetX - 10, component->height / 2 + -10 + offsetY + -edgeY, angle);
    }
}

// client!hi.a (Lclient!be;B)Lclient!na;
jvm::Ref<JagString> MiniMap::getTargetVerb(jvm::Ref<Component> component) {
    if (InterfaceList::getServerActiveProperties(component)->getTargetMask() == 0) {
        return nullptr;
    } else if ((component->optionCircumfix == nullptr) || (component->optionCircumfix->trim()->length() == 0)) {
        return Cheat::qaOpTest ? MiniMap::HIDDEN_OPTION_TEXT : jvm::Ref<JagString>();
    } else {
        return component->optionCircumfix;
    }
}

// client!cj.a (ILclient!pb;ZIIII)Z
jboolean MiniMap::renderScenery(jint tileX, jvm::Ref<LocType> locType, jint tileY, jint rotation) {
    jvm::Ref<MsiType> msiType = MsiTypeList::get(locType->mapscene);
    if (msiType->spriteId == -1) {
        return true;
    }
    if (locType->mapSceneRotated) {
        jint adjustedRotation = rotation + locType->mapSceneAngleOffset;
        rotation = adjustedRotation & 0x3;
    } else {
        rotation = 0;
    }
    jvm::Ref<SoftwareIndexedSprite> indexedSprite = msiType->getSprite(rotation);
    if (indexedSprite == nullptr) {
        return false;
    }
    jint width = locType->width;
    jint length = locType->length;
    if ((rotation & 0x1) == 1) {
        width = locType->length;
        length = locType->width;
    }
    jint drawWidth = indexedSprite->innerWidth;
    jint drawHeight = indexedSprite->innerHeight;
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

// client!t.a (IIIZIII)V
void MiniMap::renderHeadHints(jint viewWidth, jint viewX, jint viewHeight, jint zoomFactor, jint viewDepth, jint viewY) {
    jint i = 0;
    jvm::JArray<jvm::Ref<MapMarker> > markers = MiniMap::hintMapMarkers;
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

// client!na.a (IIIIIIIZ)Z
jboolean MiniMap::renderMapTileFeatures(jint tileX, jint fogColor, jint tileY, jint waterColor, jint plane) {
    jlong locKey = SceneGraph::getWallKey(plane, tileX + 0, tileY);
    jint locRotation = 0;
    jint locShape = 0;
    jint locId = 0;
    jvm::Ref<LocType> locType;
    jint wallColor = 0;
    jvm::JArray<jint> pixels;
    jint pixelOffset = 0;
    if (locKey != INT64_C(0)) {
        locRotation = ((jint)locKey >> 20) & 0x3;
        locShape = ((jint)locKey >> 14) & 0x1F;
        locId = 2147483647 & (jint)(jvm::lushr(locKey, 32));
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
        } else if (!MiniMap::renderScenery(tileX, locType, tileY, locRotation)) {
            return false;
        }
    }
    locKey = SceneGraph::getSceneryKey(plane, tileX + 0, tileY);
    if (locKey != INT64_C(0)) {
        locRotation = ((jint)locKey >> 20) & 0x3;
        locShape = ((jint)locKey >> 14) & 0x1F;
        locId = (jint)(jvm::lushr(locKey, 32)) & 2147483647;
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
        } else if (!MiniMap::renderScenery(tileX, locType, tileY, locRotation)) {
            return false;
        }
    }
    locKey = SceneGraph::getGroundDecorKey(plane, tileX + 0, tileY);
    if (locKey != INT64_C(0)) {
        locRotation = ((jint)locKey >> 20) & 0x3;
        locShape = (jint)(jvm::lushr(locKey, 32)) & 2147483647;
        jvm::Ref<LocType> decorLocType = LocTypeList::get(locShape);
        return (decorLocType->mapscene == -1) || MiniMap::renderScenery(tileX, decorLocType, tileY, locRotation);
    }
    return true;
}

// static initializers, in Java's textual order
void MiniMap::clinit() {
    tileShapeMasks = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, jvm::JArray<jint>{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        jvm::JArray<jint>{1, 0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1}, jvm::JArray<jint>{1, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0},
        jvm::JArray<jint>{0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1}, jvm::JArray<jint>{0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        jvm::JArray<jint>{1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1}, jvm::JArray<jint>{1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0},
        jvm::JArray<jint>{0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0}, jvm::JArray<jint>{1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 1, 1},
        jvm::JArray<jint>{1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, jvm::JArray<jint>{0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1},
        jvm::JArray<jint>{0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1}};
    tileShapeRotations = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, jvm::JArray<jint>{12, 8, 4, 0, 13, 9, 5, 1, 14, 10, 6, 2, 15, 11, 7, 3},
        jvm::JArray<jint>{15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0}, jvm::JArray<jint>{3, 7, 11, 15, 2, 6, 10, 14, 1, 5, 9, 13, 0, 4, 8, 12}};
    locId = jvm::JArray<jint>(1000);
    locX = jvm::JArray<jint>(1000);
    locY = jvm::JArray<jint>(1000);
    hintMapMarkers = jvm::JArray<jvm::Ref<MapMarker> >(4);
    HIDDEN_OPTION_TEXT = JagString::parse(jvm::String("Hidden)2use"));
}


} // namespace rt4
