// rt4/WorldMap.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/WorldMap.h"

#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/Cheat.h"
#include "rt4/ClientProt.h"
#include "rt4/ColorUtils.h"
#include "rt4/Component.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/FloType.h"
#include "rt4/FloTypeList.h"
#include "rt4/FluType.h"
#include "rt4/FluTypeList.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/GameShell.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/Map.h"
#include "rt4/MapElement.h"
#include "rt4/MapElementList.h"
#include "rt4/MapList.h"
#include "rt4/MsiType.h"
#include "rt4/MsiTypeList.h"
#include "rt4/Node.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Rasteriser.h"
#include "rt4/SceneGraph.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/TextureProvider.h"
#include "rt4/WorldMapFont.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- WorldMap --------------------------------------------------------------

jvm::Ref<JagString> WorldMap::UNDERLAY;
jvm::Ref<JagString> WorldMap::LABELS;
jvm::Ref<JagString> WorldMap::OVERLAY;
jvm::Ref<JagString> WorldMap::OVERLAY2;
jvm::Ref<JagString> WorldMap::LOC;
jint WorldMap::randomLightOffset;
jint WorldMap::randomHueOffset;
jvm::Ref<LinkedList> WorldMap::mapElements;
jvm::Ref<JagString> WorldMap::EMPTY_STRING;
jvm::Ref<JagString> WorldMap::SPACE;
jvm::Ref<JagString> WorldMap::LINE_BREAK;
jvm::Ref<LinkedList> WorldMap::highlightedElements;
jvm::JArray<jvm::Ref<JagString> > WorldMap::labelLines;
jvm::Ref<Map> WorldMap::currentMap;
jint WorldMap::loadPercentage = 0;
jfloat WorldMap::zoom;
jfloat WorldMap::targetZoom;
jint WorldMap::originX;
jint WorldMap::originY;
jint WorldMap::length;
jint WorldMap::width;
jvm::JArray<jint> WorldMap::overlayColors;
jvm::Ref<WorldMapFont> WorldMap::font26;
jvm::Ref<WorldMapFont> WorldMap::font30;
jvm::Ref<WorldMapFont> WorldMap::font22;
jvm::Ref<WorldMapFont> WorldMap::font19;
jvm::Ref<WorldMapFont> WorldMap::font17;
jvm::Ref<WorldMapFont> WorldMap::font14;
jvm::Ref<WorldMapFont> WorldMap::font12;
jvm::Ref<WorldMapFont> WorldMap::font11;
jint WorldMap::viewX;
jint WorldMap::panTargetY = -1;
jint WorldMap::panTargetX = -1;
jint WorldMap::viewY;
jvm::Ref<MapElementList> WorldMap::labels;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > WorldMap::overlayIds;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > WorldMap::wallData;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > WorldMap::overlayShapes;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > WorldMap::secondaryOverlayIds;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > WorldMap::secondaryOverlayShapes;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > WorldMap::scenery;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > WorldMap::underlayColors;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > WorldMap::blendedUnderlayColors;
jvm::Ref<Component> WorldMap::component;
jvm::Ref<JagString> WorldMap::previousMapName;
jvm::Ref<Sprite> WorldMap::overviewSprite;
jvm::Ref<SoftwareSprite> WorldMap::renderBuffer;
jint WorldMap::viewportWidth;
jint WorldMap::viewportHeight;
jint WorldMap::labelIterIndex;
jint WorldMap::highlightPulseCount;
jint WorldMap::highlightedMapFunction;

WorldMap::WorldMap() {
}

WorldMap::~WorldMap() {
}

// client!pa.d (I)V
void WorldMap::load() {
    if (WorldMap::currentMap == nullptr) {
        return;
    }
    if (WorldMap::loadPercentage < 10) {
        if (!MapList::archive->isGroupReady(WorldMap::currentMap->group)) {
            WorldMap::loadPercentage = client::js5Archive23->getPercentageComplete(WorldMap::currentMap->group) / 10;
            return;
        }
        client::clearScene();
        WorldMap::loadPercentage = 10;
    }
    if (WorldMap::loadPercentage == 10) {
        WorldMap::originX = (WorldMap::currentMap->displayMinX >> 6) << 6;
        WorldMap::originY = (WorldMap::currentMap->displayMaxX >> 6) << 6;
        WorldMap::length = ((WorldMap::currentMap->displayMinZ >> 6) << 6) + 64 - WorldMap::originY;
        WorldMap::width = ((WorldMap::currentMap->displayMaxZ >> 6) << 6) + 64 - WorldMap::originX;
        if (WorldMap::currentMap->defaultZoom == 37) {
            WorldMap::zoom = 3.0f;
            WorldMap::targetZoom = 3.0f;
        } else if (WorldMap::currentMap->defaultZoom == 50) {
            WorldMap::zoom = 4.0f;
            WorldMap::targetZoom = 4.0f;
        } else if (WorldMap::currentMap->defaultZoom == 75) {
            WorldMap::zoom = 6.0f;
            WorldMap::targetZoom = 6.0f;
        } else if (WorldMap::currentMap->defaultZoom == 100) {
            WorldMap::zoom = 8.0f;
            WorldMap::targetZoom = 8.0f;
        } else if (WorldMap::currentMap->defaultZoom == 200) {
            WorldMap::zoom = 16.0f;
            WorldMap::targetZoom = 16.0f;
        } else {
            WorldMap::zoom = 8.0f;
            WorldMap::targetZoom = 8.0f;
        }
        jint playerX = (PlayerList::self->xFine >> 7) + Camera::originX - WorldMap::originX;
        jint viewXInit = playerX + jvm::d2i((jvm::mathRandom() * 10.0)) - 5;
        jint playerY = WorldMap::originY + WorldMap::length - Camera::originY - (PlayerList::self->yFine >> 7) - 1;
        jint viewYInit = playerY + jvm::d2i((jvm::mathRandom() * 10.0)) - 5;
        if (viewXInit >= 0 && WorldMap::width > viewXInit && viewYInit >= 0 && viewYInit < WorldMap::length) {
            WorldMap::viewX = viewXInit;
            WorldMap::viewY = viewYInit;
        } else {
            WorldMap::viewY = WorldMap::originY + WorldMap::length - WorldMap::currentMap->originY * 64 - 1;
            WorldMap::viewX = WorldMap::currentMap->originX * 64 - WorldMap::originX;
        }
        WorldMap::clampViewPosition();
        WorldMap::overlayColors = jvm::JArray<jint>(FloTypeList::capacity + 1);
        jint length = WorldMap::length >> 6;
        jint width = WorldMap::width >> 6;
        WorldMap::overlayShapes = jvm::newArray2D<jvm::JArray<jbyte>>(width, length);
        jint lightJitter = (SceneGraph::lightnessJitter >> 2) << 10;
        WorldMap::wallData = jvm::newArray2D<jvm::JArray<jbyte>>(width, length);
        WorldMap::underlayColors = jvm::newArray2D<jvm::JArray<jint>>(width, length);
        WorldMap::overlayIds = jvm::newArray2D<jvm::JArray<jbyte>>(width, length);
        WorldMap::blendedUnderlayColors = jvm::newArray2D<jvm::JArray<jint>>(width, length);
        WorldMap::secondaryOverlayIds = jvm::newArray2D<jvm::JArray<jbyte>>(width, length);
        jint hueJitter = SceneGraph::hueJitter >> 1;
        WorldMap::secondaryOverlayShapes = jvm::newArray2D<jvm::JArray<jbyte>>(width, length);
        WorldMap::scenery = jvm::newArray2D<jvm::JArray<jint>>(width, length);
        WorldMap::loadOverlayColors(hueJitter, lightJitter);
        WorldMap::loadPercentage = 20;
    } else if (WorldMap::loadPercentage == 20) {
        WorldMap::readUnderlay(jvm::jnew<Buffer>(MapList::archive->fetchFile(WorldMap::UNDERLAY, WorldMap::currentMap->group)));
        WorldMap::loadPercentage = 30;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 30) {
        WorldMap::readOverlay(jvm::jnew<Buffer>(MapList::archive->fetchFile(WorldMap::OVERLAY, WorldMap::currentMap->group)));
        WorldMap::loadPercentage = 40;
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 40) {
        WorldMap::readOverlay2(jvm::jnew<Buffer>(MapList::archive->fetchFile(WorldMap::OVERLAY2, WorldMap::currentMap->group)));
        WorldMap::loadPercentage = 50;
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 50) {
        WorldMap::readLocs(jvm::jnew<Buffer>(MapList::archive->fetchFile(WorldMap::LOC, WorldMap::currentMap->group)));
        WorldMap::loadPercentage = 60;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 60) {
        if (MapList::archive->isGroupNameValid(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{WorldMap::currentMap->group, WorldMap::LABELS}))) {
            if (!MapList::archive->isGroupReady(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{WorldMap::currentMap->group, WorldMap::LABELS}))) {
                return;
            }
            WorldMap::labels = MapElementList::create(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{WorldMap::currentMap->group, WorldMap::LABELS}), MapList::archive);
        } else {
            WorldMap::labels = jvm::jnew<MapElementList>(0);
        }
        WorldMap::loadPercentage = 70;
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 70) {
        WorldMap::font11 = jvm::jnew<WorldMapFont>(11, true, GameShell::canvas);
        WorldMap::loadPercentage = 73;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 73) {
        WorldMap::font12 = jvm::jnew<WorldMapFont>(12, true, GameShell::canvas);
        WorldMap::loadPercentage = 76;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 76) {
        WorldMap::font14 = jvm::jnew<WorldMapFont>(14, true, GameShell::canvas);
        WorldMap::loadPercentage = 79;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 79) {
        WorldMap::font17 = jvm::jnew<WorldMapFont>(17, true, GameShell::canvas);
        WorldMap::loadPercentage = 82;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 82) {
        WorldMap::font19 = jvm::jnew<WorldMapFont>(19, true, GameShell::canvas);
        WorldMap::loadPercentage = 85;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 85) {
        WorldMap::font22 = jvm::jnew<WorldMapFont>(22, true, GameShell::canvas);
        WorldMap::loadPercentage = 88;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (WorldMap::loadPercentage == 88) {
        WorldMap::font26 = jvm::jnew<WorldMapFont>(26, true, GameShell::canvas);
        WorldMap::loadPercentage = 91;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else {
        WorldMap::font30 = jvm::jnew<WorldMapFont>(30, true, GameShell::canvas);
        WorldMap::loadPercentage = 100;
        ClientProt::ping(true);
        GameShell::resetTimer();
        (void)0;
    }
}

// client!cn.e (B)V
void WorldMap::clampViewPosition() {
    if (WorldMap::viewX < 0) {
        WorldMap::panTargetY = -1;
        WorldMap::viewX = 0;
        WorldMap::panTargetX = -1;
    }
    if (WorldMap::viewX > WorldMap::width) {
        WorldMap::panTargetY = -1;
        WorldMap::viewX = WorldMap::width;
        WorldMap::panTargetX = -1;
    }
    if (WorldMap::viewY < 0) {
        WorldMap::panTargetX = -1;
        WorldMap::panTargetY = -1;
        WorldMap::viewY = 0;
    }
    if (WorldMap::length < WorldMap::viewY) {
        WorldMap::viewY = WorldMap::length;
        WorldMap::panTargetY = -1;
        WorldMap::panTargetX = -1;
    }
}

// client!cj.a (BLclient!wa;)V
void WorldMap::readUnderlay(jvm::Ref<Buffer> data) {
    jint lightOffset = WorldMap::randomLightOffset >> 1;
    jint hueOffset = (WorldMap::randomHueOffset >> 2) << 10;
    jvm::JArray<jvm::JArray<jbyte> > underlays = jvm::newArray2D<jbyte>(WorldMap::width, WorldMap::length);
    jint chunkY = 0;
    jint x = 0;
    jint y = 0;
    while (data->offset < data->data.length()) {
        jint subChunkX = 0;
        chunkY = 0;
        jboolean hasSubChunk = false;
        if (data->g1() == 1) {
            chunkY = data->g1();
            subChunkX = data->g1();
            hasSubChunk = true;
        }
        jint chunkIdX = data->g1();
        jint chunkIdY = data->g1();
        jint baseX = chunkIdX * 64 - WorldMap::originX;
        jint baseY = WorldMap::length + WorldMap::originY - chunkIdY * 64 - 1;
        if (baseX >= 0 && baseY - 63 >= 0 && WorldMap::width > baseX + 63 && WorldMap::length > baseY) {
            for (x = 0; x < 64; x++) {
                jvm::JArray<jbyte> underlay = underlays[baseX + x];
                for (y = 0; y < 64; y++) {
                    if (!hasSubChunk || (x >= chunkY * 8 && chunkY * 8 + 8 > x && y >= subChunkX * 8 && y < subChunkX * 8 + 8)) {
                        underlay[baseY - y] = data->g1b();
                    }
                }
            }
        } else if (hasSubChunk) {
            data->offset += 64;
        } else {
            data->offset += 4096;
        }
    }
    jint mapWidth = WorldMap::width;
    chunkY = WorldMap::length;
    jvm::JArray<jint> satAccum = jvm::JArray<jint>(chunkY);
    jvm::JArray<jint> hueAccum = jvm::JArray<jint>(chunkY);
    jvm::JArray<jint> lightAccum = jvm::JArray<jint>(chunkY);
    jvm::JArray<jint> chromaAccum = jvm::JArray<jint>(chunkY);
    jvm::JArray<jint> countAccum = jvm::JArray<jint>(chunkY);
    for (x = -5; x < mapWidth; x++) {
        jint right = 0;
        jint left = 0;
        for (jint row = 0; row < chunkY; row++) {
            y = x + 5;
            jint unused = 0;
            if (mapWidth > y) {
                right = underlays[y][row] & 0xFF;
                if (right > 0) {
                    jvm::Ref<FluType> fluType = FluTypeList::get(right - 1);
                    hueAccum[row] += fluType->weightedHue;
                    satAccum[row] += fluType->saturation;
                    lightAccum[row] += fluType->lightness;
                    chromaAccum[row] += fluType->chroma;
                    unused = countAccum[row]++;
                }
            }
            right = x - 5;
            if (right >= 0) {
                left = underlays[right][row] & 0xFF;
                if (left > 0) {
                    jvm::Ref<FluType> fluType2 = FluTypeList::get(left - 1);
                    hueAccum[row] -= fluType2->weightedHue;
                    satAccum[row] -= fluType2->saturation;
                    lightAccum[row] -= fluType2->lightness;
                    chromaAccum[row] -= fluType2->chroma;
                    unused = countAccum[row]--;
                }
            }
        }
        if (x >= 0) {
            jvm::JArray<jvm::JArray<jint> > colorChunks = WorldMap::blendedUnderlayColors[x >> 6];
            y = 0;
            right = 0;
            jint sumChroma = 0;
            jint sumCount = 0;
            left = 0;
            for (jint col = -5; col < chunkY; col++) {
                jint addIdx = col + 5;
                if (chunkY > addIdx) {
                    sumCount += countAccum[addIdx];
                    right += satAccum[addIdx];
                    left += lightAccum[addIdx];
                    y += hueAccum[addIdx];
                    sumChroma += chromaAccum[addIdx];
                }
                jint subIdx = col - 5;
                if (subIdx >= 0) {
                    left -= lightAccum[subIdx];
                    sumChroma -= chromaAccum[subIdx];
                    y -= hueAccum[subIdx];
                    sumCount -= countAccum[subIdx];
                    right -= satAccum[subIdx];
                }
                if (col >= 0 && sumCount > 0) {
                    jvm::JArray<jint> colorChunk = colorChunks[col >> 6];
                    jint hsl = sumChroma == 0 ? 0 : ColorUtils::packHsl(jvm::idiv(left, sumCount), jvm::idiv(right, sumCount), jvm::idiv(y * 256, sumChroma));
                    if (underlays[x][col] != 0) {
                        if (colorChunk == nullptr) {
                            colorChunk = colorChunks[col >> 6] = jvm::JArray<jint>(4096);
                        }
                        jint adjustedLight = lightOffset + (hsl & 0x7F);
                        if (adjustedLight < 0) {
                            adjustedLight = 0;
                        } else if (adjustedLight > 127) {
                            adjustedLight = 127;
                        }
                        jint finalHsl = adjustedLight + (hsl & 0x380) + ((hsl + hueOffset) & 0xFC00);
                        colorChunk[((col & 0x3F) << 6) + (x & 0x3F)] = Rasteriser::palette[ColorUtils::multiplyLightnessSafe(96, finalHsl)];
                    } else if (colorChunk != nullptr) {
                        colorChunk[((col & 0x3F) << 6) + (x & 0x3F)] = 0;
                    }
                }
            }
        }
    }
}

// client!dk.a (Lclient!wa;Z)V
void WorldMap::readOverlay(jvm::Ref<Buffer> data) {
    while (true) {
        {
            if (data->offset < data->data.length()) {
                jint subChunkX = 0;
                jboolean hasSubChunk = false;
                jint subChunkY = 0;
                if (data->g1() == 1) {
                    hasSubChunk = true;
                    subChunkX = data->g1();
                    subChunkY = data->g1();
                }
                jint chunkIdX = data->g1();
                jint chunkIdY = data->g1();
                jint baseY = WorldMap::originY + WorldMap::length - chunkIdY * 64 - 1;
                jint baseX = chunkIdX * 64 - WorldMap::originX;
                jbyte overlayId = 0;
                jint x = 0;
                if (baseX >= 0 && baseY - 63 >= 0 && baseX + 63 < WorldMap::width && baseY < WorldMap::length) {
                    x = baseX >> 6;
                    jint chunkX = baseY >> 6;
                    jint col = 0;
                    while (true) {
                        if (col >= 64) {
                            goto nextChunk_continue1;
                        }
                        for (jint row = 0; row < 64; row++) {
                            if (!hasSubChunk || (col >= subChunkX * 8 && col < subChunkX * 8 + 8 && row >= subChunkY * 8 && row < subChunkY * 8 + 8)) {
                                overlayId = data->g1b();
                                if (overlayId != 0) {
                                    if (WorldMap::overlayIds[x][chunkX] == nullptr) {
                                        WorldMap::overlayIds[x][chunkX] = jvm::JArray<jbyte>(4096);
                                    }
                                    WorldMap::overlayIds[x][chunkX][col + ((63 - row) << 6)] = overlayId;
                                    jbyte shape = data->g1b();
                                    if (WorldMap::overlayShapes[x][chunkX] == nullptr) {
                                        WorldMap::overlayShapes[x][chunkX] = jvm::JArray<jbyte>(4096);
                                    }
                                    WorldMap::overlayShapes[x][chunkX][col + ((63 - row) << 6)] = shape;
                                }
                            }
                        }
                        col++;
                    }
                }
                x = 0;
                while (true) {
                    if ((hasSubChunk ? 64 : 4096) <= x) {
                        goto nextChunk_continue1;
                    }
                    overlayId = data->g1b();
                    if (overlayId != 0) {
                        data->offset++;
                    }
                    x++;
                }
            }
            return;
        }
        nextChunk_continue1:;
    }
}

// client!sk.a (ILclient!wa;)V
void WorldMap::readOverlay2(jvm::Ref<Buffer> data) {
    while (true) {
        {
            if (data->offset < data->data.length()) {
                jint subChunkX = 0;
                jboolean hasSubChunk = false;
                jint subChunkY = 0;
                if (data->g1() == 1) {
                    hasSubChunk = true;
                    subChunkX = data->g1();
                    subChunkY = data->g1();
                }
                jint chunkIdX = data->g1();
                jint chunkIdY = data->g1();
                jint baseX = chunkIdX * 64 - WorldMap::originX;
                jint baseY = WorldMap::length + WorldMap::originY - chunkIdY * 64 - 1;
                jbyte overlayId = 0;
                jint x = 0;
                if (baseX >= 0 && baseY - 63 >= 0 && WorldMap::width > baseX + 63 && baseY < WorldMap::length) {
                    x = baseX >> 6;
                    jint chunkY = baseY >> 6;
                    jint col = 0;
                    while (true) {
                        if (col >= 64) {
                            goto nextChunk_continue1;
                        }
                        for (jint row = 0; row < 64; row++) {
                            if (!hasSubChunk || (subChunkX * 8 <= col && subChunkX * 8 + 8 > col && row >= subChunkY * 8 && subChunkY * 8 + 8 > row)) {
                                overlayId = data->g1b();
                                if (overlayId != 0) {
                                    if (WorldMap::secondaryOverlayIds[x][chunkY] == nullptr) {
                                        WorldMap::secondaryOverlayIds[x][chunkY] = jvm::JArray<jbyte>(4096);
                                    }
                                    WorldMap::secondaryOverlayIds[x][chunkY][((63 - row) << 6) + col] = overlayId;
                                    jbyte shape = data->g1b();
                                    if (WorldMap::secondaryOverlayShapes[x][chunkY] == nullptr) {
                                        WorldMap::secondaryOverlayShapes[x][chunkY] = jvm::JArray<jbyte>(4096);
                                    }
                                    WorldMap::secondaryOverlayShapes[x][chunkY][col + ((63 - row) << 6)] = shape;
                                }
                            }
                        }
                        col++;
                    }
                }
                x = 0;
                while (true) {
                    if (x >= (hasSubChunk ? 64 : 4096)) {
                        goto nextChunk_continue1;
                    }
                    overlayId = data->g1b();
                    if (overlayId != 0) {
                        data->offset++;
                    }
                    x++;
                }
            }
            return;
        }
        nextChunk_continue1:;
    }
}

// client!nc.a (BLclient!wa;)V
void WorldMap::readLocs(jvm::Ref<Buffer> data) {
    while (true) {
        {
            if (data->data.length() > data->offset) {
                jboolean hasSubChunk = false;
                jint subChunkX = 0;
                jint subChunkY = 0;
                if (data->g1() == 1) {
                    subChunkX = data->g1();
                    hasSubChunk = true;
                    subChunkY = data->g1();
                }
                jint chunkIdX = data->g1();
                jint chunkIdY = data->g1();
                jint baseX = chunkIdX * 64 - WorldMap::originX;
                jint baseY = WorldMap::originY + WorldMap::length - chunkIdY * 64 - 1;
                jint chunkX = 0;
                jint chunkY = 0;
                if (baseX >= 0 && baseY - 63 >= 0 && WorldMap::width > baseX + 63 && baseY < WorldMap::length) {
                    chunkX = baseX >> 6;
                    chunkY = baseY >> 6;
                    jint col = 0;
                    while (true) {
                        if (col >= 64) {
                            goto nextChunk_continue1;
                        }
                        for (jint row = 0; row < 64; row++) {
                            if (!hasSubChunk || (subChunkX * 8 <= col && col < subChunkX * 8 + 8 && row >= subChunkY * 8 && row < subChunkY * 8 + 8)) {
                                jint flags = data->g1();
                                if (flags != 0) {
                                    jint id = 0;
                                    if ((flags & 0x1) == 1) {
                                        id = data->g1();
                                        if (WorldMap::wallData[chunkX][chunkY] == nullptr) {
                                            WorldMap::wallData[chunkX][chunkY] = jvm::JArray<jbyte>(4096);
                                        }
                                        WorldMap::wallData[chunkX][chunkY][col + ((63 - row) << 6)] = (jbyte)id;
                                    }
                                    if ((flags & 0x2) == 2) {
                                        id = data->g3();
                                        if (WorldMap::scenery[chunkX][chunkY] == nullptr) {
                                            WorldMap::scenery[chunkX][chunkY] = jvm::JArray<jint>(4096);
                                        }
                                        WorldMap::scenery[chunkX][chunkY][((63 - row) << 6) + col] = id;
                                    }
                                    if ((flags & 0x4) == 4) {
                                        id = data->g3();
                                        if (WorldMap::underlayColors[chunkX][chunkY] == nullptr) {
                                            WorldMap::underlayColors[chunkX][chunkY] = jvm::JArray<jint>(4096);
                                        }
                                        id--;
                                        jvm::Ref<LocType> locType = LocTypeList::get(id);
                                        if (locType->multiLocs != nullptr) {
                                            locType = locType->getMultiLoc();
                                            if ((locType == nullptr) || (locType->mapfunction == -1)) {
                                                continue;
                                            }
                                        }
                                        WorldMap::underlayColors[chunkX][chunkY][((63 - row) << 6) + col] = locType->id + 1;
                                        jvm::Ref<MapElement> element = jvm::jnew<MapElement>();
                                        element->id = locType->mapfunction;
                                        element->mapX = baseX;
                                        element->mapY = baseY;
                                        WorldMap::mapElements->addTail(element);
                                    }
                                }
                            }
                        }
                        col++;
                    }
                }
                chunkX = 0;
                while (true) {
                    if (chunkX >= (hasSubChunk ? 64 : 4096)) {
                        goto nextChunk_continue1;
                    }
                    chunkY = data->g1();
                    if (chunkY != 0) {
                        if ((chunkY & 0x1) == 1) {
                            data->offset++;
                        }
                        if ((chunkY & 0x2) == 2) {
                            data->offset += 2;
                        }
                        if ((chunkY & 0x4) == 4) {
                            data->offset += 3;
                        }
                    }
                    chunkX++;
                }
            }
            return;
        }
        nextChunk_continue1:;
    }
}

// client!le.a (IIIIIIIIIII)V
void WorldMap::renderMapTiles(jint dstY, jint srcBottom, jint srcTop, jint srcRight, jint dstX, jint srcLeft, jint scaleY, jint scaleX) {
    jint tilesX = srcRight - srcLeft;
    jint tilesY = srcBottom - srcTop;
    if (WorldMap::width > srcRight) {
        tilesX++;
    }
    if (WorldMap::length > srcBottom) {
        tilesY++;
    }
    jint tx = 0;
    jint pixelLeft = 0;
    jint pixelRight = 0;
    jint tileW = 0;
    jint chunkX = 0;
    jint bgColor = 0;
    jint pixelTop = 0;
    jint pixelBottom = 0;
    jint tileH = 0;
    jint ty = 0;
    jint mapScene = 0;
    jint mapSceneId = 0;
    jint angle = 0;
    jint localX = 0;
    jint tileIdx = 0;
    jint color = 0;
    jint ovlColor = 0;
    jvm::JArray<jvm::JArray<jint> > chunk2d;
    for (tx = 0; tx < tilesX; tx++) {
        pixelLeft = (tx * scaleX) >> 16;
        pixelRight = ((tx + 1) * scaleX) >> 16;
        tileW = pixelRight - pixelLeft;
        if (tileW > 0) {
            chunkX = (tx + srcLeft) >> 6;
            if (chunkX >= 0 && WorldMap::blendedUnderlayColors.length() - 1 >= chunkX) {
                pixelLeft += dstX;
                chunk2d = WorldMap::blendedUnderlayColors[chunkX];
                jvm::JArray<jvm::JArray<jbyte> > ovlIds = WorldMap::overlayIds[chunkX];
                jvm::JArray<jvm::JArray<jbyte> > ovlShapes = WorldMap::overlayShapes[chunkX];
                jvm::JArray<jvm::JArray<jbyte> > walls = WorldMap::wallData[chunkX];
                jvm::JArray<jvm::JArray<jbyte> > secOvlShapes = WorldMap::secondaryOverlayShapes[chunkX];
                pixelRight += dstX;
                jvm::JArray<jvm::JArray<jbyte> > secOvlIds = WorldMap::secondaryOverlayIds[chunkX];
                for (ty = 0; ty < tilesY; ty++) {
                    mapScene = (scaleY * ty) >> 16;
                    mapSceneId = ((ty + 1) * scaleY) >> 16;
                    jint subTileH = mapSceneId - mapScene;
                    if (subTileH > 0) {
                        mapSceneId += dstY;
                        angle = (srcTop + ty) >> 6;
                        jint localY = (srcTop + ty) & 0x3F;
                        mapScene += dstY;
                        localX = (tx + srcLeft) & 0x3F;
                        tileIdx = (localY << 6) + localX;
                        if ((angle < 0) || (chunk2d.length() - 1 < angle) || (chunk2d[angle] == nullptr)) {
                            if (WorldMap::currentMap->backgroundColor != -1) {
                                color = WorldMap::currentMap->backgroundColor;
                            } else if (((ty + srcTop) & 0x4) == ((srcLeft + tx) & 0x4)) {
                                color = WorldMap::overlayColors[FloType::waterOverlayId + 1];
                            } else {
                                color = 4936552;
                            }
                            if ((angle < 0) || (angle > chunk2d.length() - 1)) {
                                if (color == 0) {
                                    color = 1;
                                }
                                SoftwareRaster::fillRect(pixelLeft, mapScene, tileW, subTileH, color);
                                continue;
                            }
                        } else {
                            color = chunk2d[angle][tileIdx];
                        }
                        ovlColor = ovlIds[angle] == nullptr ? 0 : WorldMap::overlayColors[ovlIds[angle][tileIdx] & 0xFF];
                        if (color == 0) {
                            color = 1;
                        }
                        jint secOvlColor = secOvlIds[angle] == nullptr ? 0 : WorldMap::overlayColors[secOvlIds[angle][tileIdx] & 0xFF];
                        jint shapeType = 0;
                        if (ovlColor == 0 && secOvlColor == 0) {
                            SoftwareRaster::fillRect(pixelLeft, mapScene, tileW, subTileH, color);
                        } else {
                            jbyte shapeData = 0;
                            if (ovlColor != 0) {
                                if (ovlColor == -1) {
                                    ovlColor = 1;
                                }
                                shapeData = ovlShapes[angle] == nullptr ? (jbyte)0 : ovlShapes[angle][tileIdx];
                                shapeType = shapeData & 0xFC;
                                if ((shapeType == 0) || (tileW <= 1) || (subTileH <= 1)) {
                                    SoftwareRaster::fillRect(pixelLeft, mapScene, tileW, subTileH, ovlColor);
                                } else {
                                    WorldMap::fillOverlayShape(SoftwareRaster::pixels, ovlColor, pixelLeft, shapeData & 0x3, color, shapeType >> 2, subTileH, tileW, mapScene, true);
                                }
                            }
                            if (secOvlColor != 0) {
                                if (secOvlColor == -1) {
                                    secOvlColor = color;
                                }
                                shapeData = secOvlShapes[angle][tileIdx];
                                shapeType = shapeData & 0xFC;
                                if ((shapeType == 0) || (tileW <= 1) || (subTileH <= 1)) {
                                    SoftwareRaster::fillRect(pixelLeft, mapScene, tileW, subTileH, secOvlColor);
                                }
                                WorldMap::fillOverlayShape(SoftwareRaster::pixels, secOvlColor, pixelLeft, shapeData & 0x3, 0, shapeType >> 2, subTileH, tileW, mapScene, ovlColor == 0);
                            }
                        }
                        if (walls[angle] != nullptr) {
                            jint wallType = walls[angle][tileIdx] & 0xFF;
                            if (wallType != 0) {
                                if (tileW == 1) {
                                    shapeType = pixelLeft;
                                } else {
                                    shapeType = pixelRight - 1;
                                }
                                jint wallBottom = 0;
                                if (subTileH == 1) {
                                    wallBottom = mapScene;
                                } else {
                                    wallBottom = mapSceneId - 1;
                                }
                                jint wallColor = 13421772;
                                if ((wallType >= 5 && wallType <= 8) || (wallType >= 13 && wallType <= 16) || (wallType >= 21 && wallType <= 24) || (wallType == 27) || (wallType == 28)) {
                                    wallColor = 13369344;
                                    wallType -= 4;
                                }
                                if (wallType == 1) {
                                    SoftwareRaster::drawVerticalLine(pixelLeft, mapScene, subTileH, wallColor);
                                } else if (wallType == 2) {
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, mapScene, tileW, wallColor);
                                } else if (wallType == 3) {
                                    SoftwareRaster::drawVerticalLine(shapeType, mapScene, subTileH, wallColor);
                                } else if (wallType == 4) {
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, wallBottom, tileW, wallColor);
                                } else if (wallType == 9) {
                                    SoftwareRaster::drawVerticalLine(pixelLeft, mapScene, subTileH, 16777215);
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, mapScene, tileW, wallColor);
                                } else if (wallType == 10) {
                                    SoftwareRaster::drawVerticalLine(shapeType, mapScene, subTileH, 16777215);
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, mapScene, tileW, wallColor);
                                } else if (wallType == 11) {
                                    SoftwareRaster::drawVerticalLine(shapeType, mapScene, subTileH, 16777215);
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, wallBottom, tileW, wallColor);
                                } else if (wallType == 12) {
                                    SoftwareRaster::drawVerticalLine(pixelLeft, mapScene, subTileH, 16777215);
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, wallBottom, tileW, wallColor);
                                } else if (wallType == 17) {
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, mapScene, 1, wallColor);
                                } else if (wallType == 18) {
                                    SoftwareRaster::drawHorizontalLine(shapeType, mapScene, 1, wallColor);
                                } else if (wallType == 19) {
                                    SoftwareRaster::drawHorizontalLine(shapeType, wallBottom, 1, wallColor);
                                } else if (wallType == 20) {
                                    SoftwareRaster::drawHorizontalLine(pixelLeft, wallBottom, 1, wallColor);
                                } else {
                                    jint dy = 0;
                                    if (wallType == 25) {
                                        for (dy = 0; dy < subTileH; dy++) {
                                            SoftwareRaster::drawHorizontalLine(dy + pixelLeft, -dy + wallBottom, 1, wallColor);
                                        }
                                    } else if (wallType == 26) {
                                        for (dy = 0; dy < subTileH; dy++) {
                                            SoftwareRaster::drawHorizontalLine(dy + pixelLeft, mapScene + dy, 1, wallColor);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                pixelLeft += dstX;
                for (jint fy = 0; fy < tilesY; fy++) {
                    if (WorldMap::currentMap->backgroundColor != -1) {
                        bgColor = WorldMap::currentMap->backgroundColor;
                    } else if (((tx + srcLeft) & 0x4) == ((fy + srcTop) & 0x4)) {
                        bgColor = WorldMap::overlayColors[FloType::waterOverlayId + 1];
                    } else {
                        bgColor = 0x4b5368;
                    }
                    if (bgColor == 0) {
                        bgColor = 1;
                    }
                    pixelTop = ((scaleY * fy) >> 16) + dstY;
                    pixelBottom = dstY + (((fy + 1) * scaleY) >> 16);
                    tileH = pixelBottom - pixelTop;
                    SoftwareRaster::fillRect(pixelLeft, pixelTop, tileW, tileH, bgColor);
                }
            }
        }
    }
    for (tx = -2; tx < tilesX + 2; tx++) {
        pixelLeft = (tx * scaleX) >> 16;
        pixelRight = (scaleX * (tx + 1)) >> 16;
        tileW = pixelRight - pixelLeft;
        if (tileW > 0) {
            pixelLeft += dstX;
            chunkX = (srcLeft + tx) >> 6;
            if (chunkX >= 0 && WorldMap::scenery.length() - 1 >= chunkX) {
                chunk2d = WorldMap::scenery[chunkX];
                for (bgColor = -2; bgColor < tilesY + 2; bgColor++) {
                    pixelTop = (bgColor * scaleY) >> 16;
                    pixelBottom = ((bgColor + 1) * scaleY) >> 16;
                    tileH = pixelBottom - pixelTop;
                    if (tileH > 0) {
                        pixelTop += dstY;
                        jint chunkY = (bgColor + srcTop) >> 6;
                        if (chunkY >= 0 && chunkY <= chunk2d.length() - 1) {
                            ty = (((srcTop + bgColor) & 0x3F) << 6) + ((tx + srcLeft) & 0x3F);
                            if (chunk2d[chunkY] != nullptr) {
                                mapScene = chunk2d[chunkY][ty];
                                mapSceneId = mapScene & 0x3FFF;
                                if (mapSceneId != 0) {
                                    angle = (mapScene >> 14) & 0x3;
                                    jvm::Ref<MsiType> type = MsiTypeList::get(mapSceneId - 1);
                                    jvm::Ref<SoftwareIndexedSprite> sprite = type->getSprite(angle);
                                    if (sprite != nullptr) {
                                        tileIdx = tileH * sprite->height / 4;
                                        localX = tileW * sprite->width / 4;
                                        if (type->stretchToTile) {
                                            color = (mapScene >> 16) & 0xF;
                                            ovlColor = (mapScene >> 20) & 0xF;
                                            if ((angle & 0x1) == 1) {
                                                angle = color;
                                                color = ovlColor;
                                                ovlColor = angle;
                                            }
                                            localX = tileW * color;
                                            tileIdx = tileH * ovlColor;
                                        }
                                        if (localX != 0 && tileIdx != 0) {
                                            if (type->tintColor == 0) {
                                                sprite->renderScaled(pixelLeft, pixelTop + tileH - tileIdx, localX, tileIdx);
                                            } else {
                                                sprite->renderScaledTinted(pixelLeft, pixelTop + tileH - tileIdx, localX, tileIdx, type->tintColor);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// client!jb.a (IZ)V
void WorldMap::clear(jboolean saveName) {
    WorldMap::overlayShapes = nullptr;
    WorldMap::underlayColors = nullptr;
    WorldMap::component = nullptr;
    WorldMap::overlayIds = nullptr;
    WorldMap::overlayColors = nullptr;
    WorldMap::secondaryOverlayShapes = nullptr;
    if (saveName && WorldMap::currentMap != nullptr) {
        WorldMap::previousMapName = WorldMap::currentMap->group;
    } else {
        WorldMap::previousMapName = nullptr;
    }
    WorldMap::wallData = nullptr;
    WorldMap::secondaryOverlayIds = nullptr;
    WorldMap::scenery = nullptr;
    WorldMap::blendedUnderlayColors = nullptr;
    WorldMap::loadPercentage = 0;
    WorldMap::currentMap = nullptr;
    WorldMap::mapElements->clear();
    WorldMap::labels = nullptr;
    WorldMap::panTargetY = -1;
    WorldMap::font22 = nullptr;
    WorldMap::font30 = nullptr;
    WorldMap::font12 = nullptr;
    WorldMap::font26 = nullptr;
    WorldMap::font11 = nullptr;
    WorldMap::font14 = nullptr;
    WorldMap::font17 = nullptr;
    WorldMap::font19 = nullptr;
    WorldMap::overviewSprite = nullptr;
    WorldMap::panTargetX = -1;
    WorldMap::renderBuffer = nullptr;
}

// client!je.a (IIIII)V
void WorldMap::setViewFromMousePosition(jint compW, jint mouseY, jint mouseX, jint compH) {
    WorldMap::viewX = jvm::idiv(WorldMap::width * mouseX, compW);
    WorldMap::viewY = jvm::idiv(WorldMap::length * mouseY, compH);
    WorldMap::panTargetX = -1;
    WorldMap::panTargetY = -1;
    WorldMap::clampViewPosition();
}

// client!wi.d (II)V
void WorldMap::setViewY(jint y) {
    WorldMap::panTargetY = -1;
    WorldMap::panTargetY = -1;
    WorldMap::viewY = y;
    WorldMap::clampViewPosition();
}

// client!hj.a (II)V
void WorldMap::setViewX(jint x) {
    WorldMap::panTargetY = -1;
    WorldMap::panTargetX = -1;
    WorldMap::viewX = x;
    WorldMap::clampViewPosition();
}

// client!hc.d (I)I
jint WorldMap::getTargetZoom() {
    if ((jdouble)WorldMap::targetZoom == 3.0) {
        return 37;
    } else if ((jdouble)WorldMap::targetZoom == 4.0) {
        return 50;
    } else if ((jdouble)WorldMap::targetZoom == 6.0) {
        return 75;
    } else if ((jdouble)WorldMap::targetZoom == 8.0) {
        return 100;
    } else {
        return 200;
    }
}

// client!hb.b (Lclient!na;I)V
void WorldMap::switchMap(jvm::Ref<JagString> name) {
    WorldMap::clear(false);
    WorldMap::setMapByName(name);
}

// client!kf.a (Lclient!na;I)V
void WorldMap::setMapByName(jvm::Ref<JagString> name) {
    for (jvm::Ref<Map> map = jvm::jcast<Map>(MapList::maps->head()); map != nullptr; map = jvm::jcast<Map>(MapList::maps->next())) {
        if (map->group->strEquals(name)) {
            WorldMap::currentMap = map;
            return;
        }
    }
}

// client!me.a (IB)V
void WorldMap::setTargetZoom(jint zoomLevel) {
    WorldMap::panTargetY = -1;
    if (zoomLevel == 37) {
        WorldMap::targetZoom = 3.0f;
    } else if (zoomLevel == 50) {
        WorldMap::targetZoom = 4.0f;
    } else if (zoomLevel == 75) {
        WorldMap::targetZoom = 6.0f;
    } else if (zoomLevel == 100) {
        WorldMap::targetZoom = 8.0f;
    } else if (zoomLevel == 200) {
        WorldMap::targetZoom = 16.0f;
    }
    WorldMap::panTargetY = -1;
}

// client!af.b (B)V
void WorldMap::reset() {
    WorldMap::clear(false);
    (void)0;
    client::setGameState(25);
}

// client!bb.a (I)V
void WorldMap::updateZoomAndScroll() {
    if (WorldMap::zoom < WorldMap::targetZoom) {
        WorldMap::zoom = (jfloat)((jdouble)WorldMap::zoom + (jdouble)WorldMap::zoom / 30.0);
        if (WorldMap::targetZoom < WorldMap::zoom) {
            WorldMap::zoom = WorldMap::targetZoom;
        }
        WorldMap::clampViewPosition();
    } else if (WorldMap::targetZoom < WorldMap::zoom) {
        WorldMap::zoom = (jfloat)((jdouble)WorldMap::zoom - (jdouble)WorldMap::zoom / 30.0);
        if (WorldMap::targetZoom > WorldMap::zoom) {
            WorldMap::zoom = WorldMap::targetZoom;
        }
        WorldMap::clampViewPosition();
    }
    if ((WorldMap::panTargetX == -1) || (WorldMap::panTargetY == -1)) {
        return;
    }
    jint dx = WorldMap::panTargetX - WorldMap::viewX;
    if ((dx < 2) || (dx > 2)) {
        dx >>= 4;
    }
    jint dy = WorldMap::panTargetY - WorldMap::viewY;
    if ((dy < 2) || (dy > 2)) {
        dy >>= 4;
    }
    WorldMap::viewY -= -dy;
    WorldMap::viewX += dx;
    if (dx == 0 && dy == 0) {
        WorldMap::panTargetX = -1;
        WorldMap::panTargetY = -1;
    }
    WorldMap::clampViewPosition();
}

// client!lb.d (B)V
void WorldMap::restorePreviousMap() {
    if (WorldMap::previousMapName != nullptr) {
        WorldMap::switchMap(WorldMap::previousMapName);
        WorldMap::previousMapName = nullptr;
    }
}

// client!va.c (BI)V
void WorldMap::highlightMapElement(jint mapFunction) {
    WorldMap::highlightedMapFunction = mapFunction;
    Cs1ScriptRunner::mapHighlightPulseCounter = 20;
    WorldMap::highlightPulseCount = 3;
}

// client!ab.a (Lclient!na;I)V
void WorldMap::panToLabelByPrefix(jvm::Ref<JagString> prefix) {
    jint idx = WorldMap::findLabelByPrefix(prefix);
    if (idx != -1) {
        WorldMap::panToCoords((jint)WorldMap::labels->coordX[idx], (jint)WorldMap::labels->coordY[idx]);
    }
}

// client!rc.a (Lclient!na;Z)Lclient!na;
jvm::Ref<JagString> WorldMap::getLabelTextByPrefix(jvm::Ref<JagString> prefix) {
    jint idx = WorldMap::findLabelByPrefix(prefix);
    return idx == -1 ? WorldMap::EMPTY_STRING : WorldMap::labels->names[idx]->replaceAll(WorldMap::SPACE, WorldMap::LINE_BREAK);
}

// client!rg.d (B)Lclient!bn;
jvm::Ref<Map> WorldMap::getCurrentMap() {
    return WorldMap::currentMap;
}

// client!jd.a (B)I
jint WorldMap::getFirstVisibleLabel() {
    WorldMap::labelIterIndex = 0;
    return WorldMap::getNextVisibleLabel();
}

// client!je.j (I)I
jint WorldMap::getNextVisibleLabel() {
    if (WorldMap::labels == nullptr) {
        return -1;
    }
    while (WorldMap::labelIterIndex < WorldMap::labels->count) {
        if (WorldMap::labels->isVisible(WorldMap::labelIterIndex)) {
            return WorldMap::labelIterIndex++;
        }
        WorldMap::labelIterIndex++;
    }
    return -1;
}

// client!gf.a (BII)V
void WorldMap::panToCoords(jint coordX, jint coordY) {
    WorldMap::panTargetX = coordX - WorldMap::originX;
    jint viewLeft = WorldMap::panTargetX - jvm::f2i(((jfloat)WorldMap::component->width / WorldMap::zoom));
    jint viewRight = WorldMap::panTargetX + jvm::f2i(((jfloat)WorldMap::component->width / WorldMap::zoom));
    if (viewLeft < 0) {
        WorldMap::panTargetX = jvm::f2i(((jfloat)WorldMap::component->width / WorldMap::zoom));
    }
    WorldMap::panTargetY = WorldMap::length + WorldMap::originY - coordY - 1;
    jint viewBottom = jvm::f2i(((jfloat)WorldMap::component->height / WorldMap::zoom)) + WorldMap::panTargetY;
    jint viewTop = WorldMap::panTargetY - jvm::f2i(((jfloat)WorldMap::component->height / WorldMap::zoom));
    if (viewRight > WorldMap::width) {
        WorldMap::panTargetX = WorldMap::width - jvm::f2i(((jfloat)WorldMap::component->width / WorldMap::zoom));
    }
    if (viewTop < 0) {
        WorldMap::panTargetY = jvm::f2i(((jfloat)WorldMap::component->height / WorldMap::zoom));
    }
    if (WorldMap::length < viewBottom) {
        WorldMap::panTargetY = WorldMap::length - jvm::f2i(((jfloat)WorldMap::component->height / WorldMap::zoom));
    }
}

// client!dh.a (Lclient!na;I)V
void WorldMap::panToLabelByExactName(jvm::Ref<JagString> name) {
    jint idx = WorldMap::findLabelByExactName(name);
    if (idx != -1) {
        WorldMap::panToCoords((jint)WorldMap::labels->coordX[idx], (jint)WorldMap::labels->coordY[idx]);
    }
}

// client!hc.a (Lclient!na;Z)I
jint WorldMap::findLabelByExactName(jvm::Ref<JagString> name) {
    if ((WorldMap::labels == nullptr) || (name->length() == 0)) {
        return -1;
    }
    for (jint i = 0; i < WorldMap::labels->count; i++) {
        if (WorldMap::labels->names[i]->replaceAll(WorldMap::SPACE, WorldMap::LINE_BREAK)->strEquals(name)) {
            return i;
        }
    }
    return -1;
}

// client!wl.a ([IIIIIIIIIZB)V
void WorldMap::fillOverlayShape(jvm::JArray<jint> pixels, jint overlayColor, jint x, jint rotation, jint underlayColor, jint shape, jint h, jint w, jint y, jboolean fillUnderlay) {
    jint clippedX = x;
    if (SoftwareRaster::clipRight <= x) {
        return;
    }
    if (x < SoftwareRaster::clipLeft) {
        clippedX = SoftwareRaster::clipLeft;
    }
    jint right = w + x;
    if (SoftwareRaster::clipLeft >= right) {
        return;
    }
    if (SoftwareRaster::clipRight < right) {
        right = SoftwareRaster::clipRight;
    }
    jint clippedY = y;
    if (SoftwareRaster::clipBottom <= y) {
        return;
    }
    jint bottom = y + h;
    if (y < SoftwareRaster::clipTop) {
        clippedY = SoftwareRaster::clipTop;
    }
    if (bottom <= SoftwareRaster::clipTop) {
        return;
    }
    jint offset = clippedX + SoftwareRaster::width * clippedY;
    if (shape == 9) {
        rotation = (rotation + 1) & 0x3;
        shape = 1;
    }
    jint stride = clippedX + SoftwareRaster::width - right;
    clippedY -= y;
    jint adjH = h - clippedY;
    if (SoftwareRaster::clipBottom < bottom) {
        bottom = SoftwareRaster::clipBottom;
    }
    if (shape == 10) {
        rotation = (rotation + 3) & 0x3;
        shape = 1;
    }
    clippedX -= x;
    jint adjW = w - clippedX;
    if (shape == 11) {
        rotation = (rotation + 3) & 0x3;
        shape = 8;
    }
    right -= x;
    jint clippedW = w - right;
    bottom -= y;
    jint clippedH = h - bottom;
    jint row = 0;
    jint col = 0;
    if (shape == 1) {
        if (rotation == 0) {
            for (row = clippedY; row < bottom; row++) {
                for (col = clippedX; col < right; col++) {
                    if (col <= row) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 1) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = clippedX; col < right; col++) {
                    if (row >= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 2) {
            for (row = clippedY; row < bottom; row++) {
                for (col = clippedX; col < right; col++) {
                    if (col >= row) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 3) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = clippedX; col < right; col++) {
                    if (col >= row) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        }
    } else if (shape == 2) {
        if (rotation == 0) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = clippedX; col < right; col++) {
                    if (row >> 1 >= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 1) {
            for (row = clippedY; row < bottom; row++) {
                for (col = clippedX; col < right; col++) {
                    if (offset >= 0 && offset < pixels.length()) {
                        if (row << 1 <= col) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    } else {
                        offset++;
                    }
                }
                offset += stride;
            }
        } else if (rotation == 2) {
            for (row = clippedY; row < bottom; row++) {
                for (col = adjW - 1; col >= clippedW; col--) {
                    if (row >> 1 >= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 3) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = adjW - 1; col >= clippedW; col--) {
                    if (row << 1 <= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        }
    } else if (shape == 3) {
        if (rotation == 0) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = adjW - 1; col >= clippedW; col--) {
                    if (row >> 1 >= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 1) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = clippedX; col < right; col++) {
                    if (col >= row << 1) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 2) {
            for (row = clippedY; row < bottom; row++) {
                for (col = clippedX; col < right; col++) {
                    if (col <= row >> 1) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 3) {
            for (row = clippedY; row < bottom; row++) {
                for (col = adjW - 1; col >= clippedW; col--) {
                    if (row << 1 <= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        }
    } else if (shape == 4) {
        if (rotation == 0) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = clippedX; col < right; col++) {
                    if (row >> 1 <= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 1) {
            for (row = clippedY; row < bottom; row++) {
                for (col = clippedX; col < right; col++) {
                    if (row << 1 >= col) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 2) {
            for (row = clippedY; row < bottom; row++) {
                for (col = adjW - 1; col >= clippedW; col--) {
                    if (col >= row >> 1) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        } else if (rotation == 3) {
            for (row = adjH - 1; row >= clippedH; row--) {
                for (col = adjW - 1; col >= clippedW; col--) {
                    if (col <= row << 1) {
                        pixels[offset] = overlayColor;
                    } else if (fillUnderlay) {
                        pixels[offset] = underlayColor;
                    }
                    offset++;
                }
                offset += stride;
            }
        }
    } else if (shape != 5) {
        if (shape == 6) {
            if (rotation == 0) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = clippedX; col < right; col++) {
                        if (col <= w / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 1) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = clippedX; col < right; col++) {
                        if (row <= h / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 2) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = clippedX; col < right; col++) {
                        if (col >= w / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 3) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = clippedX; col < right; col++) {
                        if (row >= h / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
        }
        if (shape == 7) {
            if (rotation == 0) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = clippedX; col < right; col++) {
                        if (col <= row - h / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 1) {
                for (row = adjH - 1; row >= clippedH; row--) {
                    for (col = clippedX; col < right; col++) {
                        if (row - h / 2 >= col) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 2) {
                for (row = adjH - 1; row >= clippedH; row--) {
                    for (col = adjW - 1; col >= clippedW; col--) {
                        if (col <= row - h / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 3) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = adjW - 1; col >= clippedW; col--) {
                        if (row - h / 2 >= col) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
        }
        if (shape == 8) {
            if (rotation == 0) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = clippedX; col < right; col++) {
                        if (row - h / 2 <= col) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 1) {
                for (row = adjH - 1; row >= clippedH; row--) {
                    for (col = clippedX; col < right; col++) {
                        if (row - h / 2 <= col) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 2) {
                for (row = adjH - 1; row >= clippedH; row--) {
                    for (col = adjW - 1; col >= clippedW; col--) {
                        if (col >= row - h / 2) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
            if (rotation == 3) {
                for (row = clippedY; row < bottom; row++) {
                    for (col = adjW - 1; col >= clippedW; col--) {
                        if (row - h / 2 <= col) {
                            pixels[offset] = overlayColor;
                        } else if (fillUnderlay) {
                            pixels[offset] = underlayColor;
                        }
                        offset++;
                    }
                    offset += stride;
                }
                return;
            }
        }
    } else if (rotation == 0) {
        for (row = adjH - 1; row >= clippedH; row--) {
            for (col = adjW - 1; col >= clippedW; col--) {
                if (row >> 1 <= col) {
                    pixels[offset] = overlayColor;
                } else if (fillUnderlay) {
                    pixels[offset] = underlayColor;
                }
                offset++;
            }
            offset += stride;
        }
    } else if (rotation == 1) {
        for (row = adjH - 1; row >= clippedH; row--) {
            for (col = clippedX; col < right; col++) {
                if (col <= row << 1) {
                    pixels[offset] = overlayColor;
                } else if (fillUnderlay) {
                    pixels[offset] = underlayColor;
                }
                offset++;
            }
            offset += stride;
        }
    } else if (rotation == 2) {
        for (row = clippedY; row < bottom; row++) {
            for (col = clippedX; col < right; col++) {
                if (col >= row >> 1) {
                    pixels[offset] = overlayColor;
                } else if (fillUnderlay) {
                    pixels[offset] = underlayColor;
                }
                offset++;
            }
            offset += stride;
        }
    } else if (rotation == 3) {
        for (row = clippedY; row < bottom; row++) {
            for (col = adjW - 1; col >= clippedW; col--) {
                if (row << 1 >= col) {
                    pixels[offset] = overlayColor;
                } else if (fillUnderlay) {
                    pixels[offset] = underlayColor;
                }
                offset++;
            }
            offset += stride;
        }
    }
}

// client!rg.a (IIIIIIIII)V
void WorldMap::renderMapViewport(jint dstRight, jint dstTop, jint srcRight, jint srcBottom, jint dstLeft, jint srcTop, jint dstBottom, jint srcLeft) {
    jint rangeX = srcRight - srcLeft;
    jint scaleX = jvm::idiv(((dstRight - dstLeft) << 16), rangeX);
    jint rangeY = srcTop - srcBottom;
    jint scaleY = jvm::idiv(((dstBottom - dstTop) << 16), rangeY);
    WorldMap::renderMapTiles(dstTop, srcTop, srcBottom, srcRight, dstLeft, srcLeft, scaleY, scaleX);
}

// client!wa.a (IIIII)V
void WorldMap::render(jint dstX, jint dstY, jint dstW, jint dstH) {
    if (WorldMap::loadPercentage < 100) {
        WorldMap::load();
    }
    if (GlRenderer::enabled) {
        GlRaster::setClip(dstX, dstY, dstX + dstH, dstW + dstY);
    } else {
        SoftwareRaster::setClip(dstX, dstY, dstX + dstH, dstW + dstY);
    }
    jint centerX = 0;
    jint centerY = 0;
    if (WorldMap::loadPercentage < 100) {
        centerX = dstX + dstH / 2;
        centerY = dstW / 2 + dstY - 18 - 20;
        if (GlRenderer::enabled) {
            GlRaster::fillRect(dstX, dstY, dstH, dstW, 0);
            GlRaster::drawRect(centerX - 152, centerY, 304, 34, 9179409);
            GlRaster::drawRect(centerX - 151, centerY + 1, 302, 32, 0);
            GlRaster::fillRect(centerX - 150, centerY + 2, WorldMap::loadPercentage * 3, 30, 9179409);
            GlRaster::fillRect(centerX + WorldMap::loadPercentage * 3 - 150, centerY - -2, 300 - WorldMap::loadPercentage * 3, 30, 0);
        } else {
            SoftwareRaster::fillRect(dstX, dstY, dstH, dstW, 0);
            SoftwareRaster::drawRect(centerX - 152, centerY, 304, 34, 9179409);
            SoftwareRaster::drawRect(centerX - 151, centerY + 1, 302, 32, 0);
            SoftwareRaster::fillRect(centerX - 150, centerY + 2, WorldMap::loadPercentage * 3, 30, 9179409);
            SoftwareRaster::fillRect(WorldMap::loadPercentage * 3 + centerX - 150, centerY - -2, 300 - WorldMap::loadPercentage * 3, 30, 0);
        }
        Fonts::b12Full->renderCenter(LocalizedText::LOADINGDOTDOTDOT, centerX, centerY + 20, 16777215, -1);
        return;
    }
    WorldMap::viewportHeight = jvm::f2i(((jfloat)(dstW * 2) / WorldMap::zoom));
    Cs1ScriptRunner::worldMapViewportX = WorldMap::viewX - jvm::f2i(((jfloat)dstH / WorldMap::zoom));
    jint srcLeft = WorldMap::viewX - jvm::f2i(((jfloat)dstH / WorldMap::zoom));
    centerX = WorldMap::viewY - jvm::f2i(((jfloat)dstW / WorldMap::zoom));
    Cs1ScriptRunner::worldMapViewportY = WorldMap::viewY - jvm::f2i(((jfloat)dstW / WorldMap::zoom));
    jint srcBottom = WorldMap::viewY + jvm::f2i(((jfloat)dstW / WorldMap::zoom));
    centerY = jvm::f2i(((jfloat)dstH / WorldMap::zoom)) + WorldMap::viewX;
    WorldMap::viewportWidth = jvm::f2i(((jfloat)(dstH * 2) / WorldMap::zoom));
    if (GlRenderer::enabled) {
        if ((WorldMap::renderBuffer == nullptr) || (WorldMap::renderBuffer->width != dstH) || (WorldMap::renderBuffer->height != dstW)) {
            WorldMap::renderBuffer = nullptr;
            WorldMap::renderBuffer = jvm::jnew<SoftwareSprite>(dstH, dstW);
        }
        SoftwareRaster::setSize(WorldMap::renderBuffer->pixels, dstH, dstW);
        WorldMap::renderMapViewport(dstH, 0, centerY, centerX, 0, srcBottom, dstW, srcLeft);
        WorldMap::renderMapIcons(dstH, 0, centerY, srcBottom, dstW, 0, srcLeft, centerX);
        WorldMap::renderMapLabels(0, 0, srcLeft, dstH, srcBottom, centerX, centerY, dstW);
        GlRaster::drawPixels(WorldMap::renderBuffer->pixels, dstX, dstY, dstH, dstW);
        SoftwareRaster::pixels = nullptr;
    } else {
        WorldMap::renderMapViewport(dstH + dstX, dstY, centerY, centerX, dstX, srcBottom, dstY + dstW, srcLeft);
        WorldMap::renderMapIcons(dstX + dstH, dstX, centerY, srcBottom, dstW + dstY, dstY, srcLeft, centerX);
        WorldMap::renderMapLabels(dstX, dstY, srcLeft, dstX + dstH, srcBottom, centerX, centerY, dstW + dstY);
    }
    if (WorldMap::highlightPulseCount > 0) {
        Cs1ScriptRunner::mapHighlightPulseCounter--;
        if (Cs1ScriptRunner::mapHighlightPulseCounter == 0) {
            Cs1ScriptRunner::mapHighlightPulseCounter = 20;
            WorldMap::highlightPulseCount--;
        }
    }
    if (Cheat::displayFps) {
        jint debugY = dstY + dstW - 8;
        jint debugX = dstX + dstH - 5;
        Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_FPS, JagString::parseInt(jvm::d2i(GameShell::framesPerSecond))}), debugX, debugY, 16776960, -1);
        jvm::Ref<jext::java_lang_Runtime> runtime = nullptr;
        jint memory = (jint)(([&]() -> jlong { jlong seq1 = jvm::runtimeTotalMemory(); return seq1 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024) / INT64_C(1024));
        jint color = 16776960;
        jint nextLine = debugY - 15;
        if (memory > 95) {
            color = 16711680;
        }
        Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_MEMORY, JagString::parseInt(memory), Cheat::DEBUG_MEMORY_UNIT}), debugX, nextLine, color, -1);
        debugY = nextLine - 15;
    }
}

// client!dl.a (IIIIIIIII)V
void WorldMap::renderMapIcons(jint dstRight, jint dstLeft, jint srcRight, jint srcBottom, jint dstBottom, jint dstTop, jint srcLeft, jint srcTop) {
    jint rangeX = srcRight - srcLeft;
    jint rangeY = srcBottom - srcTop;
    jint scaleX = jvm::idiv(((dstRight - dstLeft) << 16), rangeX);
    jint scaleY = jvm::idiv(((dstBottom - dstTop) << 16), rangeY);
    WorldMap::renderMapIconSprites(dstLeft, srcBottom, srcRight, scaleY, srcLeft, scaleX, srcTop, dstTop);
}

// client!sm.a (IIIIIIIIIII)V
void WorldMap::renderMapIconSprites(jint dstLeft, jint srcBottom, jint srcRight, jint scaleY, jint srcLeft, jint scaleX, jint srcTop, jint dstTop) {
    jint rangeX = srcRight - srcLeft;
    jint highlightAlpha = -1;
    if (WorldMap::highlightPulseCount > 0) {
        if (Cs1ScriptRunner::mapHighlightPulseCounter <= 10) {
            highlightAlpha = Cs1ScriptRunner::mapHighlightPulseCounter * 5;
        } else {
            highlightAlpha = 50 - (Cs1ScriptRunner::mapHighlightPulseCounter - 10) * 5;
        }
    }
    jint rangeY = srcBottom - srcTop;
    jint marginX = jvm::idiv(983040, scaleX);
    jint marginY = jvm::idiv(983040, scaleY);
    for (jint tx = -marginX; tx < rangeX + marginX; tx++) {
        jint pixelLeft = (tx * scaleX) >> 16;
        jint pixelRight = (scaleX * (tx + 1)) >> 16;
        jint tileW = pixelRight - pixelLeft;
        if (tileW > 0) {
            jint chunkX = (srcLeft + tx) >> 6;
            pixelLeft += dstLeft;
            if (chunkX >= 0 && chunkX <= WorldMap::underlayColors.length() - 1) {
                jvm::JArray<jvm::JArray<jint> > locChunks = WorldMap::underlayColors[chunkX];
                for (jint ty = -marginY; ty < rangeY + marginY; ty++) {
                    jint pixelBottom = (scaleY * (ty + 1)) >> 16;
                    jint pixelTop = (ty * scaleY) >> 16;
                    jint tileH = pixelBottom - pixelTop;
                    if (tileH > 0) {
                        pixelTop += dstTop;
                        jint chunkY = (srcTop + ty) >> 6;
                        if (chunkY >= 0 && chunkY <= locChunks.length() - 1 && locChunks[chunkY] != nullptr) {
                            jint tileIdx = ((tx + srcLeft) & 0x3F) + (((srcTop + ty) & 0x3F) << 6);
                            jint locId = locChunks[chunkY][tileIdx];
                            if (locId != 0) {
                                jvm::Ref<LocType> locType = LocTypeList::get(locId - 1);
                                if (!MapList::visibility[locType->mapfunction]) {
                                    if (highlightAlpha != -1 && locType->mapfunction == WorldMap::highlightedMapFunction) {
                                        jvm::Ref<MapElement> element = jvm::jnew<MapElement>();
                                        element->mapX = pixelLeft;
                                        element->mapY = pixelTop;
                                        element->id = locType->mapfunction;
                                        WorldMap::highlightedElements->addTail(element);
                                    } else {
                                        MapList::sprites[locType->mapfunction]->render(pixelLeft - 7, pixelTop + -7);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    for (jvm::Ref<MapElement> element = jvm::jcast<MapElement>(WorldMap::highlightedElements->head()); element != nullptr; element = jvm::jcast<MapElement>(WorldMap::highlightedElements->next())) {
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 15, highlightAlpha);
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 13, highlightAlpha);
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 11, highlightAlpha);
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 9, highlightAlpha);
        MapList::sprites[element->id]->render(element->mapX - 7, element->mapY + -7);
    }
    WorldMap::highlightedElements->clear();
}

// client!fi.a (III)V
void WorldMap::loadOverlayColors(jint hueJitter, jint lightJitter) {
    for (jint i = 0; i < FloTypeList::capacity; i++) {
        jvm::Ref<FloType> floType = FloTypeList::get(i);
        if (floType != nullptr) {
            jint texture = floType->texture;
            if (texture >= 0 && !Rasteriser::textureProvider->isTextureRepeating(texture)) {
                texture = -1;
            }
            jint color = 0;
            jint hsl = 0;
            jint adjustedLight = 0;
            jint finalHsl = 0;
            if (floType->secondaryColor >= 0) {
                hsl = floType->secondaryColor;
                adjustedLight = (hsl & 0x7F) + hueJitter;
                if (adjustedLight < 0) {
                    adjustedLight = 0;
                } else if (adjustedLight > 127) {
                    adjustedLight = 127;
                }
                finalHsl = (hsl & 0x380) + ((lightJitter + hsl) & 0xFC00) + adjustedLight;
                color = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(finalHsl, 96)];
            } else if (texture >= 0) {
                color = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(Rasteriser::textureProvider->getAverageColor(texture), 96)];
            } else if (floType->baseColor == -1) {
                color = -1;
            } else {
                hsl = floType->baseColor;
                adjustedLight = hueJitter + (hsl & 0x7F);
                if (adjustedLight < 0) {
                    adjustedLight = 0;
                } else if (adjustedLight > 127) {
                    adjustedLight = 127;
                }
                finalHsl = adjustedLight + (hsl & 0x380) + ((hsl + lightJitter) & 0xFC00);
                color = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(finalHsl, 96)];
            }
            WorldMap::overlayColors[i + 1] = color;
        }
    }
}

// client!ni.a (ILclient!na;)I
jint WorldMap::findLabelByPrefix(jvm::Ref<JagString> prefix) {
    if ((WorldMap::labels == nullptr) || (prefix->length() == 0)) {
        return -1;
    }
    for (jint i = 0; i < WorldMap::labels->count; i++) {
        if (WorldMap::labels->names[i]->replaceAll(WorldMap::SPACE, WorldMap::LINE_BREAK)->startsWithIgnoreCase(prefix)) {
            return i;
        }
    }
    return -1;
}

// client!cn.a (BIIIIIIII)V
void WorldMap::renderMapLabels(jint dstLeft, jint dstTop, jint srcLeft, jint dstRight, jint srcBottom, jint srcTop, jint srcRight, jint dstBottom) {
    for (jint i = 0; i < WorldMap::labels->count; i++) {
        if (WorldMap::labels->isTextLabel(i)) {
            jint mapX = WorldMap::labels->coordX[i] - WorldMap::originX;
            jint mapY = WorldMap::originY + WorldMap::length - WorldMap::labels->coordY[i] - 1;
            jint screenX = dstLeft + jvm::idiv((dstRight - dstLeft) * (mapX - srcLeft), (srcRight - srcLeft));
            jint labelSize = WorldMap::labels->getLabelSize(i);
            jint screenY = jvm::idiv((dstBottom - dstTop) * (mapY - srcTop), (srcBottom - srcTop)) + dstTop;
            jint color = 16777215;
            jvm::Ref<WorldMapFont> font = nullptr;
            if (labelSize == 0) {
                if ((jdouble)WorldMap::zoom == 3.0) {
                    font = WorldMap::font11;
                }
                if ((jdouble)WorldMap::zoom == 4.0) {
                    font = WorldMap::font12;
                }
                if ((jdouble)WorldMap::zoom == 6.0) {
                    font = WorldMap::font14;
                }
                if ((jdouble)WorldMap::zoom >= 8.0) {
                    font = WorldMap::font17;
                }
            }
            if (labelSize == 1) {
                if ((jdouble)WorldMap::zoom == 3.0) {
                    font = WorldMap::font14;
                }
                if ((jdouble)WorldMap::zoom == 4.0) {
                    font = WorldMap::font17;
                }
                if ((jdouble)WorldMap::zoom == 6.0) {
                    font = WorldMap::font19;
                }
                if ((jdouble)WorldMap::zoom >= 8.0) {
                    font = WorldMap::font22;
                }
            }
            if (labelSize == 2) {
                if ((jdouble)WorldMap::zoom == 3.0) {
                    font = WorldMap::font19;
                }
                color = 16755200;
                if ((jdouble)WorldMap::zoom == 4.0) {
                    font = WorldMap::font22;
                }
                if ((jdouble)WorldMap::zoom == 6.0) {
                    font = WorldMap::font26;
                }
                if ((jdouble)WorldMap::zoom >= 8.0) {
                    font = WorldMap::font30;
                }
            }
            if (WorldMap::labels->colors[i] != -1) {
                color = WorldMap::labels->colors[i];
            }
            if (font != nullptr) {
                jint lineCount = Fonts::p11Full->splitParagraph(WorldMap::labels->names[i], nullptr, WorldMap::labelLines);
                screenY -= font->getLineHeight() * (lineCount - 1) / 2;
                screenY += font->getAscent() / 2;
                for (jint line = 0; line < lineCount; line++) {
                    jvm::Ref<JagString> text = WorldMap::labelLines[line];
                    if (lineCount - 1 > line) {
                        text->setLength(text->length() - 4);
                    }
                    font->renderStringCenter(text, screenX, screenY, color);
                    screenY += font->getLineHeight();
                }
            }
        }
    }
}

// static initializers, in Java's textual order
void WorldMap::clinit() {
    UNDERLAY = JagString::parse(jvm::String("underlay"));
    LABELS = JagString::parse(jvm::String("_labels"));
    OVERLAY = JagString::parse(jvm::String("overlay"));
    OVERLAY2 = JagString::parse(jvm::String("overlay2"));
    LOC = JagString::parse(jvm::String("loc"));
    randomLightOffset = jvm::d2i((jvm::mathRandom() * 33.0)) - 16;
    randomHueOffset = jvm::d2i((jvm::mathRandom() * 17.0)) - 8;
    mapElements = jvm::jnew<LinkedList>();
    EMPTY_STRING = JagString::parse(jvm::String(""));
    SPACE = JagString::parse(jvm::String(" "));
    LINE_BREAK = JagString::parse(jvm::String("<br>"));
    highlightedElements = jvm::jnew<LinkedList>();
    labelLines = jvm::JArray<jvm::Ref<JagString> >(5);
}


} // namespace rt4
