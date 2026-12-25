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

jvm::Ref<JagString> WorldMap::UNDERLAY;
jvm::Ref<JagString> WorldMap::LABELS;
jvm::Ref<JagString> WorldMap::OVERLAY;
jvm::Ref<JagString> WorldMap::OVERLAY2;
jvm::Ref<JagString> WorldMap::LOC;
int WorldMap::randomLightOffset;
int WorldMap::randomHueOffset;
jvm::Ref<LinkedList> WorldMap::mapElements;
jvm::Ref<JagString> WorldMap::EMPTY_STRING;
jvm::Ref<JagString> WorldMap::SPACE;
jvm::Ref<JagString> WorldMap::LINE_BREAK;
jvm::Ref<LinkedList> WorldMap::highlightedElements;
jvm::JArray<jvm::Ref<JagString> > WorldMap::labelLines;
jvm::Ref<Map> WorldMap::currentMap;
int WorldMap::loadPercentage = 0;
float WorldMap::zoom;
float WorldMap::targetZoom;
int WorldMap::originX;
int WorldMap::originY;
int WorldMap::length;
int WorldMap::width;
jvm::JArray<int> WorldMap::overlayColors;
jvm::Ref<WorldMapFont> WorldMap::font26;
jvm::Ref<WorldMapFont> WorldMap::font30;
jvm::Ref<WorldMapFont> WorldMap::font22;
jvm::Ref<WorldMapFont> WorldMap::font19;
jvm::Ref<WorldMapFont> WorldMap::font17;
jvm::Ref<WorldMapFont> WorldMap::font14;
jvm::Ref<WorldMapFont> WorldMap::font12;
jvm::Ref<WorldMapFont> WorldMap::font11;
int WorldMap::viewX;
int WorldMap::panTargetY = -1;
int WorldMap::panTargetX = -1;
int WorldMap::viewY;
jvm::Ref<MapElementList> WorldMap::labels;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > WorldMap::overlayIds;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > WorldMap::wallData;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > WorldMap::overlayShapes;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > WorldMap::secondaryOverlayIds;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > WorldMap::secondaryOverlayShapes;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > WorldMap::scenery;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > WorldMap::underlayColors;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > WorldMap::blendedUnderlayColors;
jvm::Ref<Component> WorldMap::component;
jvm::Ref<JagString> WorldMap::previousMapName;
jvm::Ref<Sprite> WorldMap::overviewSprite;
jvm::Ref<SoftwareSprite> WorldMap::renderBuffer;
int WorldMap::viewportWidth;
int WorldMap::viewportHeight;
int WorldMap::labelIterIndex;
int WorldMap::highlightPulseCount;
int WorldMap::highlightedMapFunction;

WorldMap::WorldMap() {
}

WorldMap::~WorldMap() {
}

void WorldMap::load() {
    if (currentMap == nullptr) {
        return;
    }
    if (loadPercentage < 10) {
        if (!MapList::archive->isGroupReady(currentMap->group)) {
            loadPercentage = client::js5Archive23->getPercentageComplete(currentMap->group) / 10;
            return;
        }
        client::clearScene();
        loadPercentage = 10;
    }
    if (loadPercentage == 10) {
        originX = (currentMap->displayMinX >> 6) << 6;
        originY = (currentMap->displayMaxX >> 6) << 6;
        WorldMap::length = ((currentMap->displayMinZ >> 6) << 6) + 64 - originY;
        WorldMap::width = ((currentMap->displayMaxZ >> 6) << 6) + 64 - originX;
        if (currentMap->defaultZoom == 37) {
            zoom = 3.0f;
            targetZoom = 3.0f;
        } else if (currentMap->defaultZoom == 50) {
            zoom = 4.0f;
            targetZoom = 4.0f;
        } else if (currentMap->defaultZoom == 75) {
            zoom = 6.0f;
            targetZoom = 6.0f;
        } else if (currentMap->defaultZoom == 100) {
            zoom = 8.0f;
            targetZoom = 8.0f;
        } else if (currentMap->defaultZoom == 200) {
            zoom = 16.0f;
            targetZoom = 16.0f;
        } else {
            zoom = 8.0f;
            targetZoom = 8.0f;
        }
        int playerX = (PlayerList::self->xFine >> 7) + Camera::originX - originX;
        int viewXInit = playerX + jvm::d2i((jvm::mathRandom() * 10.0)) - 5;
        int playerY = originY + WorldMap::length - Camera::originY - (PlayerList::self->yFine >> 7) - 1;
        int viewYInit = playerY + jvm::d2i((jvm::mathRandom() * 10.0)) - 5;
        if (viewXInit >= 0 && WorldMap::width > viewXInit && viewYInit >= 0 && viewYInit < WorldMap::length) {
            viewX = viewXInit;
            viewY = viewYInit;
        } else {
            viewY = originY + WorldMap::length - currentMap->originY * 64 - 1;
            viewX = currentMap->originX * 64 - originX;
        }
        clampViewPosition();
        overlayColors = jvm::JArray<int>(FloTypeList::capacity + 1);
        int length = WorldMap::length >> 6;
        int width = WorldMap::width >> 6;
        overlayShapes = jvm::newArray2D<jvm::JArray<int8_t>>(width, length);
        int lightJitter = (SceneGraph::lightnessJitter >> 2) << 10;
        wallData = jvm::newArray2D<jvm::JArray<int8_t>>(width, length);
        underlayColors = jvm::newArray2D<jvm::JArray<int>>(width, length);
        overlayIds = jvm::newArray2D<jvm::JArray<int8_t>>(width, length);
        blendedUnderlayColors = jvm::newArray2D<jvm::JArray<int>>(width, length);
        secondaryOverlayIds = jvm::newArray2D<jvm::JArray<int8_t>>(width, length);
        int hueJitter = SceneGraph::hueJitter >> 1;
        secondaryOverlayShapes = jvm::newArray2D<jvm::JArray<int8_t>>(width, length);
        scenery = jvm::newArray2D<jvm::JArray<int>>(width, length);
        loadOverlayColors(hueJitter, lightJitter);
        loadPercentage = 20;
    } else if (loadPercentage == 20) {
        readUnderlay(jvm::jnew<Buffer>(MapList::archive->fetchFile(UNDERLAY, currentMap->group)));
        loadPercentage = 30;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 30) {
        readOverlay(jvm::jnew<Buffer>(MapList::archive->fetchFile(OVERLAY, currentMap->group)));
        loadPercentage = 40;
        GameShell::resetTimer();
    } else if (loadPercentage == 40) {
        readOverlay2(jvm::jnew<Buffer>(MapList::archive->fetchFile(OVERLAY2, currentMap->group)));
        loadPercentage = 50;
        GameShell::resetTimer();
    } else if (loadPercentage == 50) {
        readLocs(jvm::jnew<Buffer>(MapList::archive->fetchFile(LOC, currentMap->group)));
        loadPercentage = 60;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 60) {
        if (MapList::archive->isGroupNameValid(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{currentMap->group, LABELS}))) {
            if (!MapList::archive->isGroupReady(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{currentMap->group, LABELS}))) {
                return;
            }
            labels = MapElementList::create(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{currentMap->group, LABELS}), MapList::archive);
        } else {
            labels = jvm::jnew<MapElementList>(0);
        }
        loadPercentage = 70;
        GameShell::resetTimer();
    } else if (loadPercentage == 70) {
        font11 = jvm::jnew<WorldMapFont>(11, true, GameShell::canvas);
        loadPercentage = 73;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 73) {
        font12 = jvm::jnew<WorldMapFont>(12, true, GameShell::canvas);
        loadPercentage = 76;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 76) {
        font14 = jvm::jnew<WorldMapFont>(14, true, GameShell::canvas);
        loadPercentage = 79;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 79) {
        font17 = jvm::jnew<WorldMapFont>(17, true, GameShell::canvas);
        loadPercentage = 82;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 82) {
        font19 = jvm::jnew<WorldMapFont>(19, true, GameShell::canvas);
        loadPercentage = 85;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 85) {
        font22 = jvm::jnew<WorldMapFont>(22, true, GameShell::canvas);
        loadPercentage = 88;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else if (loadPercentage == 88) {
        font26 = jvm::jnew<WorldMapFont>(26, true, GameShell::canvas);
        loadPercentage = 91;
        ClientProt::ping(true);
        GameShell::resetTimer();
    } else {
        font30 = jvm::jnew<WorldMapFont>(30, true, GameShell::canvas);
        loadPercentage = 100;
        ClientProt::ping(true);
        GameShell::resetTimer();
        (void)0;
    }
}

void WorldMap::clampViewPosition() {
    if (viewX < 0) {
        panTargetY = -1;
        viewX = 0;
        panTargetX = -1;
    }
    if (viewX > width) {
        panTargetY = -1;
        viewX = width;
        panTargetX = -1;
    }
    if (viewY < 0) {
        panTargetX = -1;
        panTargetY = -1;
        viewY = 0;
    }
    if (length < viewY) {
        viewY = length;
        panTargetY = -1;
        panTargetX = -1;
    }
}

void WorldMap::readUnderlay(jvm::Ref<Buffer> data) {
    int lightOffset = randomLightOffset >> 1;
    int hueOffset = (randomHueOffset >> 2) << 10;
    jvm::JArray<jvm::JArray<int8_t> > underlays = jvm::newArray2D<int8_t>(width, length);
    int chunkY = 0;
    int x = 0;
    int y = 0;
    while (data->offset < data->data.length()) {
        int subChunkX = 0;
        chunkY = 0;
        bool hasSubChunk = false;
        if (data->g1() == 1) {
            chunkY = data->g1();
            subChunkX = data->g1();
            hasSubChunk = true;
        }
        int chunkIdX = data->g1();
        int chunkIdY = data->g1();
        int baseX = chunkIdX * 64 - originX;
        int baseY = length + originY - chunkIdY * 64 - 1;
        if (baseX >= 0 && baseY - 63 >= 0 && WorldMap::width > baseX + 63 && WorldMap::length > baseY) {
            for (x = 0; x < 64; x++) {
                jvm::JArray<int8_t> underlay = underlays[baseX + x];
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
    int mapWidth = width;
    chunkY = length;
    jvm::JArray<int> satAccum = jvm::JArray<int>(chunkY);
    jvm::JArray<int> hueAccum = jvm::JArray<int>(chunkY);
    jvm::JArray<int> lightAccum = jvm::JArray<int>(chunkY);
    jvm::JArray<int> chromaAccum = jvm::JArray<int>(chunkY);
    jvm::JArray<int> countAccum = jvm::JArray<int>(chunkY);
    for (x = -5; x < mapWidth; x++) {
        int right = 0;
        int left = 0;
        for (int row = 0; row < chunkY; row++) {
            y = x + 5;
            int unused = 0;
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
            jvm::JArray<jvm::JArray<int> > colorChunks = blendedUnderlayColors[x >> 6];
            y = 0;
            right = 0;
            int sumChroma = 0;
            int sumCount = 0;
            left = 0;
            for (int col = -5; col < chunkY; col++) {
                int addIdx = col + 5;
                if (chunkY > addIdx) {
                    sumCount += countAccum[addIdx];
                    right += satAccum[addIdx];
                    left += lightAccum[addIdx];
                    y += hueAccum[addIdx];
                    sumChroma += chromaAccum[addIdx];
                }
                int subIdx = col - 5;
                if (subIdx >= 0) {
                    left -= lightAccum[subIdx];
                    sumChroma -= chromaAccum[subIdx];
                    y -= hueAccum[subIdx];
                    sumCount -= countAccum[subIdx];
                    right -= satAccum[subIdx];
                }
                if (col >= 0 && sumCount > 0) {
                    jvm::JArray<int> colorChunk = colorChunks[col >> 6];
                    int hsl = sumChroma == 0 ? 0 : ColorUtils::packHsl(jvm::idiv(left, sumCount), jvm::idiv(right, sumCount), jvm::idiv(y * 256, sumChroma));
                    if (underlays[x][col] != 0) {
                        if (colorChunk == nullptr) {
                            colorChunk = colorChunks[col >> 6] = jvm::JArray<int>(4096);
                        }
                        int adjustedLight = lightOffset + (hsl & 0x7F);
                        if (adjustedLight < 0) {
                            adjustedLight = 0;
                        } else if (adjustedLight > 127) {
                            adjustedLight = 127;
                        }
                        int finalHsl = adjustedLight + (hsl & 0x380) + ((hsl + hueOffset) & 0xFC00);
                        colorChunk[((col & 0x3F) << 6) + (x & 0x3F)] = Rasteriser::palette[ColorUtils::multiplyLightnessSafe(96, finalHsl)];
                    } else if (colorChunk != nullptr) {
                        colorChunk[((col & 0x3F) << 6) + (x & 0x3F)] = 0;
                    }
                }
            }
        }
    }
}

void WorldMap::readOverlay(jvm::Ref<Buffer> data) {
    while (true) {
        {
            if (data->offset < data->data.length()) {
                int subChunkX = 0;
                bool hasSubChunk = false;
                int subChunkY = 0;
                if (data->g1() == 1) {
                    hasSubChunk = true;
                    subChunkX = data->g1();
                    subChunkY = data->g1();
                }
                int chunkIdX = data->g1();
                int chunkIdY = data->g1();
                int baseY = originY + length - chunkIdY * 64 - 1;
                int baseX = chunkIdX * 64 - originX;
                int8_t overlayId = 0;
                int x = 0;
                if (baseX >= 0 && baseY - 63 >= 0 && baseX + 63 < width && baseY < length) {
                    x = baseX >> 6;
                    int chunkX = baseY >> 6;
                    int col = 0;
                    while (true) {
                        if (col >= 64) {
                            goto nextChunk_continue1;
                        }
                        for (int row = 0; row < 64; row++) {
                            if (!hasSubChunk || (col >= subChunkX * 8 && col < subChunkX * 8 + 8 && row >= subChunkY * 8 && row < subChunkY * 8 + 8)) {
                                overlayId = data->g1b();
                                if (overlayId != 0) {
                                    if (overlayIds[x][chunkX] == nullptr) {
                                        overlayIds[x][chunkX] = jvm::JArray<int8_t>(4096);
                                    }
                                    overlayIds[x][chunkX][col + ((63 - row) << 6)] = overlayId;
                                    int8_t shape = data->g1b();
                                    if (overlayShapes[x][chunkX] == nullptr) {
                                        overlayShapes[x][chunkX] = jvm::JArray<int8_t>(4096);
                                    }
                                    overlayShapes[x][chunkX][col + ((63 - row) << 6)] = shape;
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

void WorldMap::readOverlay2(jvm::Ref<Buffer> data) {
    while (true) {
        {
            if (data->offset < data->data.length()) {
                int subChunkX = 0;
                bool hasSubChunk = false;
                int subChunkY = 0;
                if (data->g1() == 1) {
                    hasSubChunk = true;
                    subChunkX = data->g1();
                    subChunkY = data->g1();
                }
                int chunkIdX = data->g1();
                int chunkIdY = data->g1();
                int baseX = chunkIdX * 64 - originX;
                int baseY = length + originY - chunkIdY * 64 - 1;
                int8_t overlayId = 0;
                int x = 0;
                if (baseX >= 0 && baseY - 63 >= 0 && WorldMap::width > baseX + 63 && baseY < length) {
                    x = baseX >> 6;
                    int chunkY = baseY >> 6;
                    int col = 0;
                    while (true) {
                        if (col >= 64) {
                            goto nextChunk_continue1;
                        }
                        for (int row = 0; row < 64; row++) {
                            if (!hasSubChunk || (subChunkX * 8 <= col && subChunkX * 8 + 8 > col && row >= subChunkY * 8 && subChunkY * 8 + 8 > row)) {
                                overlayId = data->g1b();
                                if (overlayId != 0) {
                                    if (secondaryOverlayIds[x][chunkY] == nullptr) {
                                        secondaryOverlayIds[x][chunkY] = jvm::JArray<int8_t>(4096);
                                    }
                                    secondaryOverlayIds[x][chunkY][((63 - row) << 6) + col] = overlayId;
                                    int8_t shape = data->g1b();
                                    if (secondaryOverlayShapes[x][chunkY] == nullptr) {
                                        secondaryOverlayShapes[x][chunkY] = jvm::JArray<int8_t>(4096);
                                    }
                                    secondaryOverlayShapes[x][chunkY][col + ((63 - row) << 6)] = shape;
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

void WorldMap::readLocs(jvm::Ref<Buffer> data) {
    while (true) {
        {
            if (data->data.length() > data->offset) {
                bool hasSubChunk = false;
                int subChunkX = 0;
                int subChunkY = 0;
                if (data->g1() == 1) {
                    subChunkX = data->g1();
                    hasSubChunk = true;
                    subChunkY = data->g1();
                }
                int chunkIdX = data->g1();
                int chunkIdY = data->g1();
                int baseX = chunkIdX * 64 - originX;
                int baseY = originY + length - chunkIdY * 64 - 1;
                int chunkX = 0;
                int chunkY = 0;
                if (baseX >= 0 && baseY - 63 >= 0 && WorldMap::width > baseX + 63 && baseY < length) {
                    chunkX = baseX >> 6;
                    chunkY = baseY >> 6;
                    int col = 0;
                    while (true) {
                        if (col >= 64) {
                            goto nextChunk_continue1;
                        }
                        for (int row = 0; row < 64; row++) {
                            if (!hasSubChunk || (subChunkX * 8 <= col && col < subChunkX * 8 + 8 && row >= subChunkY * 8 && row < subChunkY * 8 + 8)) {
                                int flags = data->g1();
                                if (flags != 0) {
                                    int id = 0;
                                    if ((flags & 0x1) == 1) {
                                        id = data->g1();
                                        if (wallData[chunkX][chunkY] == nullptr) {
                                            wallData[chunkX][chunkY] = jvm::JArray<int8_t>(4096);
                                        }
                                        wallData[chunkX][chunkY][col + ((63 - row) << 6)] = (int8_t)id;
                                    }
                                    if ((flags & 0x2) == 2) {
                                        id = data->g3();
                                        if (scenery[chunkX][chunkY] == nullptr) {
                                            scenery[chunkX][chunkY] = jvm::JArray<int>(4096);
                                        }
                                        scenery[chunkX][chunkY][((63 - row) << 6) + col] = id;
                                    }
                                    if ((flags & 0x4) == 4) {
                                        id = data->g3();
                                        if (underlayColors[chunkX][chunkY] == nullptr) {
                                            underlayColors[chunkX][chunkY] = jvm::JArray<int>(4096);
                                        }
                                        id--;
                                        jvm::Ref<LocType> locType = LocTypeList::get(id);
                                        if (locType->multiLocs != nullptr) {
                                            locType = locType->getMultiLoc();
                                            if ((locType == nullptr) || (locType->mapfunction == -1)) {
                                                continue;
                                            }
                                        }
                                        underlayColors[chunkX][chunkY][((63 - row) << 6) + col] = locType->id + 1;
                                        jvm::Ref<MapElement> element = jvm::jnew<MapElement>();
                                        element->id = locType->mapfunction;
                                        element->mapX = baseX;
                                        element->mapY = baseY;
                                        mapElements->addTail(element);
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

void WorldMap::renderMapTiles(int dstY, int srcBottom, int srcTop, int srcRight, int dstX, int srcLeft, int scaleY, int scaleX) {
    int tilesX = srcRight - srcLeft;
    int tilesY = srcBottom - srcTop;
    if (width > srcRight) {
        tilesX++;
    }
    if (length > srcBottom) {
        tilesY++;
    }
    int tx = 0;
    int pixelLeft = 0;
    int pixelRight = 0;
    int tileW = 0;
    int chunkX = 0;
    int bgColor = 0;
    int pixelTop = 0;
    int pixelBottom = 0;
    int tileH = 0;
    int ty = 0;
    int mapScene = 0;
    int mapSceneId = 0;
    int angle = 0;
    int localX = 0;
    int tileIdx = 0;
    int color = 0;
    int ovlColor = 0;
    jvm::JArray<jvm::JArray<int> > chunk2d;
    for (tx = 0; tx < tilesX; tx++) {
        pixelLeft = (tx * scaleX) >> 16;
        pixelRight = ((tx + 1) * scaleX) >> 16;
        tileW = pixelRight - pixelLeft;
        if (tileW > 0) {
            chunkX = (tx + srcLeft) >> 6;
            if (chunkX >= 0 && WorldMap::blendedUnderlayColors.length() - 1 >= chunkX) {
                pixelLeft += dstX;
                chunk2d = blendedUnderlayColors[chunkX];
                jvm::JArray<jvm::JArray<int8_t> > ovlIds = overlayIds[chunkX];
                jvm::JArray<jvm::JArray<int8_t> > ovlShapes = overlayShapes[chunkX];
                jvm::JArray<jvm::JArray<int8_t> > walls = wallData[chunkX];
                jvm::JArray<jvm::JArray<int8_t> > secOvlShapes = secondaryOverlayShapes[chunkX];
                pixelRight += dstX;
                jvm::JArray<jvm::JArray<int8_t> > secOvlIds = secondaryOverlayIds[chunkX];
                for (ty = 0; ty < tilesY; ty++) {
                    mapScene = (scaleY * ty) >> 16;
                    mapSceneId = ((ty + 1) * scaleY) >> 16;
                    int subTileH = mapSceneId - mapScene;
                    if (subTileH > 0) {
                        mapSceneId += dstY;
                        angle = (srcTop + ty) >> 6;
                        int localY = (srcTop + ty) & 0x3F;
                        mapScene += dstY;
                        localX = (tx + srcLeft) & 0x3F;
                        tileIdx = (localY << 6) + localX;
                        if ((angle < 0) || (chunk2d.length() - 1 < angle) || (chunk2d[angle] == nullptr)) {
                            if (currentMap->backgroundColor != -1) {
                                color = currentMap->backgroundColor;
                            } else if (((ty + srcTop) & 0x4) == ((srcLeft + tx) & 0x4)) {
                                color = overlayColors[FloType::waterOverlayId + 1];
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
                        ovlColor = ovlIds[angle] == nullptr ? 0 : overlayColors[ovlIds[angle][tileIdx] & 0xFF];
                        if (color == 0) {
                            color = 1;
                        }
                        int secOvlColor = secOvlIds[angle] == nullptr ? 0 : overlayColors[secOvlIds[angle][tileIdx] & 0xFF];
                        int shapeType = 0;
                        if (ovlColor == 0 && secOvlColor == 0) {
                            SoftwareRaster::fillRect(pixelLeft, mapScene, tileW, subTileH, color);
                        } else {
                            int8_t shapeData = 0;
                            if (ovlColor != 0) {
                                if (ovlColor == -1) {
                                    ovlColor = 1;
                                }
                                shapeData = ovlShapes[angle] == nullptr ? (int8_t)0 : ovlShapes[angle][tileIdx];
                                shapeType = shapeData & 0xFC;
                                if ((shapeType == 0) || (tileW <= 1) || (subTileH <= 1)) {
                                    SoftwareRaster::fillRect(pixelLeft, mapScene, tileW, subTileH, ovlColor);
                                } else {
                                    fillOverlayShape(SoftwareRaster::pixels, ovlColor, pixelLeft, shapeData & 0x3, color, shapeType >> 2, subTileH, tileW, mapScene, true);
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
                                fillOverlayShape(SoftwareRaster::pixels, secOvlColor, pixelLeft, shapeData & 0x3, 0, shapeType >> 2, subTileH, tileW, mapScene, ovlColor == 0);
                            }
                        }
                        if (walls[angle] != nullptr) {
                            int wallType = walls[angle][tileIdx] & 0xFF;
                            if (wallType != 0) {
                                if (tileW == 1) {
                                    shapeType = pixelLeft;
                                } else {
                                    shapeType = pixelRight - 1;
                                }
                                int wallBottom = 0;
                                if (subTileH == 1) {
                                    wallBottom = mapScene;
                                } else {
                                    wallBottom = mapSceneId - 1;
                                }
                                int wallColor = 13421772;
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
                                    int dy = 0;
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
                for (int fy = 0; fy < tilesY; fy++) {
                    if (currentMap->backgroundColor != -1) {
                        bgColor = currentMap->backgroundColor;
                    } else if (((tx + srcLeft) & 0x4) == ((fy + srcTop) & 0x4)) {
                        bgColor = overlayColors[FloType::waterOverlayId + 1];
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
                chunk2d = scenery[chunkX];
                for (bgColor = -2; bgColor < tilesY + 2; bgColor++) {
                    pixelTop = (bgColor * scaleY) >> 16;
                    pixelBottom = ((bgColor + 1) * scaleY) >> 16;
                    tileH = pixelBottom - pixelTop;
                    if (tileH > 0) {
                        pixelTop += dstY;
                        int chunkY = (bgColor + srcTop) >> 6;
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

void WorldMap::clear(bool saveName) {
    overlayShapes = nullptr;
    underlayColors = nullptr;
    component = nullptr;
    overlayIds = nullptr;
    overlayColors = nullptr;
    secondaryOverlayShapes = nullptr;
    if (saveName && WorldMap::currentMap != nullptr) {
        previousMapName = currentMap->group;
    } else {
        previousMapName = nullptr;
    }
    wallData = nullptr;
    secondaryOverlayIds = nullptr;
    scenery = nullptr;
    blendedUnderlayColors = nullptr;
    loadPercentage = 0;
    currentMap = nullptr;
    mapElements->clear();
    labels = nullptr;
    panTargetY = -1;
    font22 = nullptr;
    font30 = nullptr;
    font12 = nullptr;
    font26 = nullptr;
    font11 = nullptr;
    font14 = nullptr;
    font17 = nullptr;
    font19 = nullptr;
    overviewSprite = nullptr;
    panTargetX = -1;
    renderBuffer = nullptr;
}

void WorldMap::setViewFromMousePosition(int compW, int mouseY, int mouseX, int compH) {
    viewX = jvm::idiv(width * mouseX, compW);
    viewY = jvm::idiv(length * mouseY, compH);
    panTargetX = -1;
    panTargetY = -1;
    clampViewPosition();
}

void WorldMap::setViewY(int y) {
    panTargetY = -1;
    panTargetY = -1;
    viewY = y;
    clampViewPosition();
}

void WorldMap::setViewX(int x) {
    panTargetY = -1;
    panTargetX = -1;
    viewX = x;
    clampViewPosition();
}

int WorldMap::getTargetZoom() {
    if ((double)targetZoom == 3.0) {
        return 37;
    } else if ((double)targetZoom == 4.0) {
        return 50;
    } else if ((double)targetZoom == 6.0) {
        return 75;
    } else if ((double)targetZoom == 8.0) {
        return 100;
    } else {
        return 200;
    }
}

void WorldMap::switchMap(jvm::Ref<JagString> name) {
    clear(false);
    setMapByName(name);
}

void WorldMap::setMapByName(jvm::Ref<JagString> name) {
    for (jvm::Ref<Map> map = jvm::jcast<Map>(MapList::maps->head()); map != nullptr; map = jvm::jcast<Map>(MapList::maps->next())) {
        if (map->group->strEquals(name)) {
            currentMap = map;
            return;
        }
    }
}

void WorldMap::setTargetZoom(int zoomLevel) {
    panTargetY = -1;
    if (zoomLevel == 37) {
        targetZoom = 3.0f;
    } else if (zoomLevel == 50) {
        targetZoom = 4.0f;
    } else if (zoomLevel == 75) {
        targetZoom = 6.0f;
    } else if (zoomLevel == 100) {
        targetZoom = 8.0f;
    } else if (zoomLevel == 200) {
        targetZoom = 16.0f;
    }
    panTargetY = -1;
}

void WorldMap::reset() {
    clear(false);
    (void)0;
    client::setGameState(25);
}

void WorldMap::updateZoomAndScroll() {
    if (zoom < targetZoom) {
        zoom = (float)((double)zoom + (double)zoom / 30.0);
        if (targetZoom < zoom) {
            zoom = targetZoom;
        }
        clampViewPosition();
    } else if (targetZoom < zoom) {
        zoom = (float)((double)zoom - (double)zoom / 30.0);
        if (targetZoom > zoom) {
            zoom = targetZoom;
        }
        clampViewPosition();
    }
    if ((panTargetX == -1) || (panTargetY == -1)) {
        return;
    }
    int dx = panTargetX - viewX;
    if ((dx < 2) || (dx > 2)) {
        dx >>= 4;
    }
    int dy = panTargetY - viewY;
    if ((dy < 2) || (dy > 2)) {
        dy >>= 4;
    }
    viewY -= -dy;
    viewX += dx;
    if (dx == 0 && dy == 0) {
        panTargetX = -1;
        panTargetY = -1;
    }
    clampViewPosition();
}

void WorldMap::restorePreviousMap() {
    if (previousMapName != nullptr) {
        switchMap(previousMapName);
        previousMapName = nullptr;
    }
}

void WorldMap::highlightMapElement(int mapFunction) {
    highlightedMapFunction = mapFunction;
    Cs1ScriptRunner::mapHighlightPulseCounter = 20;
    highlightPulseCount = 3;
}

void WorldMap::panToLabelByPrefix(jvm::Ref<JagString> prefix) {
    int idx = findLabelByPrefix(prefix);
    if (idx != -1) {
        panToCoords((int)labels->coordX[idx], (int)labels->coordY[idx]);
    }
}

jvm::Ref<JagString> WorldMap::getLabelTextByPrefix(jvm::Ref<JagString> prefix) {
    int idx = findLabelByPrefix(prefix);
    return idx == -1 ? EMPTY_STRING : labels->names[idx]->replaceAll(SPACE, LINE_BREAK);
}

jvm::Ref<Map> WorldMap::getCurrentMap() {
    return currentMap;
}

int WorldMap::getFirstVisibleLabel() {
    labelIterIndex = 0;
    return getNextVisibleLabel();
}

int WorldMap::getNextVisibleLabel() {
    if (labels == nullptr) {
        return -1;
    }
    while (labelIterIndex < labels->count) {
        if (labels->isVisible(labelIterIndex)) {
            return labelIterIndex++;
        }
        labelIterIndex++;
    }
    return -1;
}

void WorldMap::panToCoords(int coordX, int coordY) {
    panTargetX = coordX - originX;
    int viewLeft = panTargetX - jvm::f2i(((float)component->width / zoom));
    int viewRight = panTargetX + jvm::f2i(((float)component->width / zoom));
    if (viewLeft < 0) {
        panTargetX = jvm::f2i(((float)component->width / zoom));
    }
    panTargetY = length + originY - coordY - 1;
    int viewBottom = jvm::f2i(((float)component->height / zoom)) + panTargetY;
    int viewTop = panTargetY - jvm::f2i(((float)component->height / zoom));
    if (viewRight > width) {
        panTargetX = width - jvm::f2i(((float)component->width / zoom));
    }
    if (viewTop < 0) {
        panTargetY = jvm::f2i(((float)component->height / zoom));
    }
    if (length < viewBottom) {
        panTargetY = length - jvm::f2i(((float)component->height / zoom));
    }
}

void WorldMap::panToLabelByExactName(jvm::Ref<JagString> name) {
    int idx = findLabelByExactName(name);
    if (idx != -1) {
        panToCoords((int)labels->coordX[idx], (int)labels->coordY[idx]);
    }
}

int WorldMap::findLabelByExactName(jvm::Ref<JagString> name) {
    if ((labels == nullptr) || (name->length() == 0)) {
        return -1;
    }
    for (int i = 0; i < labels->count; i++) {
        if (labels->names[i]->replaceAll(SPACE, LINE_BREAK)->strEquals(name)) {
            return i;
        }
    }
    return -1;
}

void WorldMap::fillOverlayShape(jvm::JArray<int> pixels, int overlayColor, int x, int rotation, int underlayColor, int shape, int h, int w, int y, bool fillUnderlay) {
    int clippedX = x;
    if (SoftwareRaster::clipRight <= x) {
        return;
    }
    if (x < SoftwareRaster::clipLeft) {
        clippedX = SoftwareRaster::clipLeft;
    }
    int right = w + x;
    if (SoftwareRaster::clipLeft >= right) {
        return;
    }
    if (SoftwareRaster::clipRight < right) {
        right = SoftwareRaster::clipRight;
    }
    int clippedY = y;
    if (SoftwareRaster::clipBottom <= y) {
        return;
    }
    int bottom = y + h;
    if (y < SoftwareRaster::clipTop) {
        clippedY = SoftwareRaster::clipTop;
    }
    if (bottom <= SoftwareRaster::clipTop) {
        return;
    }
    int offset = clippedX + SoftwareRaster::width * clippedY;
    if (shape == 9) {
        rotation = (rotation + 1) & 0x3;
        shape = 1;
    }
    int stride = clippedX + SoftwareRaster::width - right;
    clippedY -= y;
    int adjH = h - clippedY;
    if (SoftwareRaster::clipBottom < bottom) {
        bottom = SoftwareRaster::clipBottom;
    }
    if (shape == 10) {
        rotation = (rotation + 3) & 0x3;
        shape = 1;
    }
    clippedX -= x;
    int adjW = w - clippedX;
    if (shape == 11) {
        rotation = (rotation + 3) & 0x3;
        shape = 8;
    }
    right -= x;
    int clippedW = w - right;
    bottom -= y;
    int clippedH = h - bottom;
    int row = 0;
    int col = 0;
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

void WorldMap::renderMapViewport(int dstRight, int dstTop, int srcRight, int srcBottom, int dstLeft, int srcTop, int dstBottom, int srcLeft) {
    int rangeX = srcRight - srcLeft;
    int scaleX = jvm::idiv(((dstRight - dstLeft) << 16), rangeX);
    int rangeY = srcTop - srcBottom;
    int scaleY = jvm::idiv(((dstBottom - dstTop) << 16), rangeY);
    renderMapTiles(dstTop, srcTop, srcBottom, srcRight, dstLeft, srcLeft, scaleY, scaleX);
}

void WorldMap::render(int dstX, int dstY, int dstW, int dstH) {
    if (loadPercentage < 100) {
        load();
    }
    if (GlRenderer::enabled) {
        GlRaster::setClip(dstX, dstY, dstX + dstH, dstW + dstY);
    } else {
        SoftwareRaster::setClip(dstX, dstY, dstX + dstH, dstW + dstY);
    }
    int centerX = 0;
    int centerY = 0;
    if (loadPercentage < 100) {
        centerX = dstX + dstH / 2;
        centerY = dstW / 2 + dstY - 18 - 20;
        if (GlRenderer::enabled) {
            GlRaster::fillRect(dstX, dstY, dstH, dstW, 0);
            GlRaster::drawRect(centerX - 152, centerY, 304, 34, 9179409);
            GlRaster::drawRect(centerX - 151, centerY + 1, 302, 32, 0);
            GlRaster::fillRect(centerX - 150, centerY + 2, loadPercentage * 3, 30, 9179409);
            GlRaster::fillRect(centerX + loadPercentage * 3 - 150, centerY - -2, 300 - loadPercentage * 3, 30, 0);
        } else {
            SoftwareRaster::fillRect(dstX, dstY, dstH, dstW, 0);
            SoftwareRaster::drawRect(centerX - 152, centerY, 304, 34, 9179409);
            SoftwareRaster::drawRect(centerX - 151, centerY + 1, 302, 32, 0);
            SoftwareRaster::fillRect(centerX - 150, centerY + 2, loadPercentage * 3, 30, 9179409);
            SoftwareRaster::fillRect(loadPercentage * 3 + centerX - 150, centerY - -2, 300 - loadPercentage * 3, 30, 0);
        }
        Fonts::b12Full->renderCenter(LocalizedText::LOADINGDOTDOTDOT, centerX, centerY + 20, 16777215, -1);
        return;
    }
    viewportHeight = jvm::f2i(((float)(dstW * 2) / zoom));
    Cs1ScriptRunner::worldMapViewportX = viewX - jvm::f2i(((float)dstH / zoom));
    int srcLeft = viewX - jvm::f2i(((float)dstH / zoom));
    centerX = viewY - jvm::f2i(((float)dstW / zoom));
    Cs1ScriptRunner::worldMapViewportY = viewY - jvm::f2i(((float)dstW / zoom));
    int srcBottom = viewY + jvm::f2i(((float)dstW / zoom));
    centerY = jvm::f2i(((float)dstH / zoom)) + viewX;
    viewportWidth = jvm::f2i(((float)(dstH * 2) / zoom));
    if (GlRenderer::enabled) {
        if ((renderBuffer == nullptr) || (renderBuffer->width != dstH) || (renderBuffer->height != dstW)) {
            renderBuffer = nullptr;
            renderBuffer = jvm::jnew<SoftwareSprite>(dstH, dstW);
        }
        SoftwareRaster::setSize(renderBuffer->pixels, dstH, dstW);
        renderMapViewport(dstH, 0, centerY, centerX, 0, srcBottom, dstW, srcLeft);
        renderMapIcons(dstH, 0, centerY, srcBottom, dstW, 0, srcLeft, centerX);
        renderMapLabels(0, 0, srcLeft, dstH, srcBottom, centerX, centerY, dstW);
        GlRaster::drawPixels(renderBuffer->pixels, dstX, dstY, dstH, dstW);
        SoftwareRaster::pixels = nullptr;
    } else {
        renderMapViewport(dstH + dstX, dstY, centerY, centerX, dstX, srcBottom, dstY + dstW, srcLeft);
        renderMapIcons(dstX + dstH, dstX, centerY, srcBottom, dstW + dstY, dstY, srcLeft, centerX);
        renderMapLabels(dstX, dstY, srcLeft, dstX + dstH, srcBottom, centerX, centerY, dstW + dstY);
    }
    if (highlightPulseCount > 0) {
        Cs1ScriptRunner::mapHighlightPulseCounter--;
        if (Cs1ScriptRunner::mapHighlightPulseCounter == 0) {
            Cs1ScriptRunner::mapHighlightPulseCounter = 20;
            highlightPulseCount--;
        }
    }
    if (Cheat::displayFps) {
        int debugY = dstY + dstW - 8;
        int debugX = dstX + dstH - 5;
        Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_FPS, JagString::parseInt(jvm::d2i(GameShell::framesPerSecond))}), debugX, debugY, 16776960, -1);
        jvm::Ref<jext::java_lang_Runtime> runtime = nullptr;
        int memory = (int)(([&]() -> int64_t { int64_t seq1 = jvm::runtimeTotalMemory(); return seq1 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024) / INT64_C(1024));
        int color = 16776960;
        int nextLine = debugY - 15;
        if (memory > 95) {
            color = 16711680;
        }
        Fonts::p12Full->renderRight(JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::DEBUG_MEMORY, JagString::parseInt(memory), Cheat::DEBUG_MEMORY_UNIT}), debugX, nextLine, color, -1);
        debugY = nextLine - 15;
    }
}

void WorldMap::renderMapIcons(int dstRight, int dstLeft, int srcRight, int srcBottom, int dstBottom, int dstTop, int srcLeft, int srcTop) {
    int rangeX = srcRight - srcLeft;
    int rangeY = srcBottom - srcTop;
    int scaleX = jvm::idiv(((dstRight - dstLeft) << 16), rangeX);
    int scaleY = jvm::idiv(((dstBottom - dstTop) << 16), rangeY);
    renderMapIconSprites(dstLeft, srcBottom, srcRight, scaleY, srcLeft, scaleX, srcTop, dstTop);
}

void WorldMap::renderMapIconSprites(int dstLeft, int srcBottom, int srcRight, int scaleY, int srcLeft, int scaleX, int srcTop, int dstTop) {
    int rangeX = srcRight - srcLeft;
    int highlightAlpha = -1;
    if (highlightPulseCount > 0) {
        if (Cs1ScriptRunner::mapHighlightPulseCounter <= 10) {
            highlightAlpha = Cs1ScriptRunner::mapHighlightPulseCounter * 5;
        } else {
            highlightAlpha = 50 - (Cs1ScriptRunner::mapHighlightPulseCounter - 10) * 5;
        }
    }
    int rangeY = srcBottom - srcTop;
    int marginX = jvm::idiv(983040, scaleX);
    int marginY = jvm::idiv(983040, scaleY);
    for (int tx = -marginX; tx < rangeX + marginX; tx++) {
        int pixelLeft = (tx * scaleX) >> 16;
        int pixelRight = (scaleX * (tx + 1)) >> 16;
        int tileW = pixelRight - pixelLeft;
        if (tileW > 0) {
            int chunkX = (srcLeft + tx) >> 6;
            pixelLeft += dstLeft;
            if (chunkX >= 0 && chunkX <= underlayColors.length() - 1) {
                jvm::JArray<jvm::JArray<int> > locChunks = underlayColors[chunkX];
                for (int ty = -marginY; ty < rangeY + marginY; ty++) {
                    int pixelBottom = (scaleY * (ty + 1)) >> 16;
                    int pixelTop = (ty * scaleY) >> 16;
                    int tileH = pixelBottom - pixelTop;
                    if (tileH > 0) {
                        pixelTop += dstTop;
                        int chunkY = (srcTop + ty) >> 6;
                        if (chunkY >= 0 && chunkY <= locChunks.length() - 1 && locChunks[chunkY] != nullptr) {
                            int tileIdx = ((tx + srcLeft) & 0x3F) + (((srcTop + ty) & 0x3F) << 6);
                            int locId = locChunks[chunkY][tileIdx];
                            if (locId != 0) {
                                jvm::Ref<LocType> locType = LocTypeList::get(locId - 1);
                                if (!MapList::visibility[locType->mapfunction]) {
                                    if (highlightAlpha != -1 && locType->mapfunction == highlightedMapFunction) {
                                        jvm::Ref<MapElement> element = jvm::jnew<MapElement>();
                                        element->mapX = pixelLeft;
                                        element->mapY = pixelTop;
                                        element->id = locType->mapfunction;
                                        highlightedElements->addTail(element);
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
    for (jvm::Ref<MapElement> element = jvm::jcast<MapElement>(highlightedElements->head()); element != nullptr; element = jvm::jcast<MapElement>(highlightedElements->next())) {
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 15, highlightAlpha);
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 13, highlightAlpha);
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 11, highlightAlpha);
        SoftwareRaster::fillCircleAlpha(element->mapX, element->mapY, 9, highlightAlpha);
        MapList::sprites[element->id]->render(element->mapX - 7, element->mapY + -7);
    }
    highlightedElements->clear();
}

void WorldMap::loadOverlayColors(int hueJitter, int lightJitter) {
    for (int i = 0; i < FloTypeList::capacity; i++) {
        jvm::Ref<FloType> floType = FloTypeList::get(i);
        if (floType != nullptr) {
            int texture = floType->texture;
            if (texture >= 0 && !Rasteriser::textureProvider->isTextureRepeating(texture)) {
                texture = -1;
            }
            int color = 0;
            int hsl = 0;
            int adjustedLight = 0;
            int finalHsl = 0;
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
            overlayColors[i + 1] = color;
        }
    }
}

int WorldMap::findLabelByPrefix(jvm::Ref<JagString> prefix) {
    if ((labels == nullptr) || (prefix->length() == 0)) {
        return -1;
    }
    for (int i = 0; i < labels->count; i++) {
        if (labels->names[i]->replaceAll(SPACE, LINE_BREAK)->startsWithIgnoreCase(prefix)) {
            return i;
        }
    }
    return -1;
}

void WorldMap::renderMapLabels(int dstLeft, int dstTop, int srcLeft, int dstRight, int srcBottom, int srcTop, int srcRight, int dstBottom) {
    for (int i = 0; i < labels->count; i++) {
        if (labels->isTextLabel(i)) {
            int mapX = labels->coordX[i] - originX;
            int mapY = originY + length - labels->coordY[i] - 1;
            int screenX = dstLeft + jvm::idiv((dstRight - dstLeft) * (mapX - srcLeft), (srcRight - srcLeft));
            int labelSize = labels->getLabelSize(i);
            int screenY = jvm::idiv((dstBottom - dstTop) * (mapY - srcTop), (srcBottom - srcTop)) + dstTop;
            int color = 16777215;
            jvm::Ref<WorldMapFont> font = nullptr;
            if (labelSize == 0) {
                if ((double)zoom == 3.0) {
                    font = font11;
                }
                if ((double)zoom == 4.0) {
                    font = font12;
                }
                if ((double)zoom == 6.0) {
                    font = font14;
                }
                if ((double)zoom >= 8.0) {
                    font = font17;
                }
            }
            if (labelSize == 1) {
                if ((double)zoom == 3.0) {
                    font = font14;
                }
                if ((double)zoom == 4.0) {
                    font = font17;
                }
                if ((double)zoom == 6.0) {
                    font = font19;
                }
                if ((double)zoom >= 8.0) {
                    font = font22;
                }
            }
            if (labelSize == 2) {
                if ((double)zoom == 3.0) {
                    font = font19;
                }
                color = 16755200;
                if ((double)zoom == 4.0) {
                    font = font22;
                }
                if ((double)zoom == 6.0) {
                    font = font26;
                }
                if ((double)zoom >= 8.0) {
                    font = font30;
                }
            }
            if (labels->colors[i] != -1) {
                color = labels->colors[i];
            }
            if (font != nullptr) {
                int lineCount = Fonts::p11Full->splitParagraph(labels->names[i], nullptr, labelLines);
                screenY -= font->getLineHeight() * (lineCount - 1) / 2;
                screenY += font->getAscent() / 2;
                for (int line = 0; line < lineCount; line++) {
                    jvm::Ref<JagString> text = labelLines[line];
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
