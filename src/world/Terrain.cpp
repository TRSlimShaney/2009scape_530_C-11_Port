#include "world/Terrain.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

#include "core/Errors.h"
#include "config/FloType.h"
#include "config/FloTypeList.h"
#include "config/FluType.h"
#include "config/FluTypeList.h"
#include "config/LightType.h"
#include "config/LightTypeList.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/ColorUtils.h"
#include "core/IntUtils.h"
#include "core/Random.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/PerlinNoise.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/Environment.h"
#include "world/GroundMesh.h"
#include "world/Light.h"
#include "world/Lights.h"
#include "world/Occlusion.h"
#include "world/PathFinder.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/Tile.h"

namespace rt4 {

namespace {

const int SIZE = GroundLevel::SIZE;

bool isOnMap(int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE; }

// Where a place in a square is after the square is turned. last: the highest there is
void turn(int rotation, int last, int& x, int& y) {
    const int turnedX[] = {x, y, last - x, last - y}, turnedY[] = {y, last - x, last - y, x};
    x = turnedX[rotation];
    y = turnedY[rotation];
}

void makeWalkable(int level, int x, int y) {
    if (x > 0 && x < SIZE - 1 && y > 0 && y < SIZE - 1) theClient().pathFinder.collisionMaps[level]->flags.at(x, y) &= ~CollisionMap::UNKNOWN;
}

// What follows the tiles in a file: the light, which it gives back, and lamps
template <typename Place>
Environment readLights(Buffer& buffer, const Place& place) {
    Environment environment;
    while (buffer.offset < buffer.data.length()) {
        const int kind = buffer.g1();
        if (kind == 129) {
            // How much room the camera needs over each 4x4 tiles, by level. No map has it.
            for (int level = 0; level < 4; level++) {
                if (buffer.g1() == 1) buffer.offset += 256;
            }
        } else if (kind == 0) {
            environment = Environment(theClient().atmosphere.ordinary, buffer);
        } else if (kind == 1) {
            for (int left = buffer.g1(); left > 0; left--) {
                Light light(buffer);
                if (light.flickerPreset == Light::OWN_FLICKER) {
                    const Ref<LightType> type = theClient().lightTypes.get(buffer.g2());
                    light.flicker = {type->flickerType, type->flickerSpeed, type->alphaMin, type->alphaMax};
                }
                place(light);
            }
        } else {
            throw StateError();
        }
    }
    return environment;
}

void addLight(Light& light) {
    const int x = light.x >> 7, y = light.y >> 7;
    if (!isOnMap(x, y)) return;
    light.onBridge = (theClient().scene.renderFlags.at(1, x, y) & 2) != 0;
    // The original client also loses its place on the map here, so that most shine on nothing.
    light.y = theClient().scene.tileHeights().at(light.level, x, y) - light.y;
    theClient().lights.add(std::move(light));
}

// How the colours of this visit to the map differ from what they should be
int varied(int hsl) {
    const int lightness = ints::clamp((hsl & 0x7F) + (theClient().scene.lightnessJitter >> 1), 0, 127);
    return ((hsl + ((theClient().scene.hueJitter >> 2) << 10)) & 0xFC00) + (hsl & 0x380) + lightness;
}

struct ColorSum {
    int hue, saturation, lightness, chroma, count;

    void add(const ColorSum& other, int sign) {
        hue += sign * other.hue;
        saturation += sign * other.saturation;
        lightness += sign * other.lightness;
        chroma += sign * other.chroma;
        count += sign * other.count;
    }
};

// The colours of the underlays run into each other: each is the average of 10x10 tiles.
void blendUnderlays(const GroundLevel& ground, GroundColors& colors) {
    ColorSum columns[SIZE] = {};
    const auto addRow = [&](int x, int sign) {
        if (x < 0 || x >= SIZE) return;
        for (int y = 0; y < SIZE; y++) {
            if (ground.underlay[x][y] == 0) continue;
            const Ref<FluType> type = theClient().fluTypes.get(ground.underlay[x][y] - 1);
            columns[y].add({type->weightedHue, type->saturation, type->lightness, type->chroma, 1}, sign);
        }
    };
    for (int x = -5; x < SIZE; x++) {
        addRow(x + 5, 1);
        addRow(x - 5, -1);
        if (x < 0) continue;
        ColorSum sum = {};
        for (int y = -5; y < SIZE; y++) {
            if (y + 5 < SIZE) sum.add(columns[y + 5], 1);
            if (y - 5 >= 0) sum.add(columns[y - 5], -1);
            if (y >= 0 && sum.count > 0) {
                colors.underlay[x][y] = colors::packHsl(divide(sum.hue * 256, sum.chroma), divide(sum.saturation, sum.count), divide(sum.lightness, sum.count));
            }
        }
    }
}

// How light each corner is, by which way it faces and the shadows of objects
void light(const GroundLevel& ground, const Grid<int>& heights, GroundColors& colors) {
    int lightX = -50, lightY = -10, lightZ = -50, ambient = 74;
    const bool isLitByGl = theClient().gl.enabled && theClient().preferences.highDetailLighting;
    if (theClient().gl.enabled) {
        lightX = truncToInt(theClient().atmosphere.lightPosition[0]);
        lightY = truncToInt(theClient().atmosphere.lightPosition[1]);
        lightZ = truncToInt(theClient().atmosphere.lightPosition[2]);
        ambient = 96;
    }
    const int length = truncToInt(std::sqrt((double)(lightX * lightX + lightY * lightY + lightZ * lightZ)));
    const int strength = (length * (theClient().gl.enabled ? 1024 : 768)) >> 8;
    for (int x = 1; x < SIZE - 1; x++) {
        for (int y = 1; y < SIZE - 1; y++) {
            const auto& at = ground.shadow;
            const int shadow = (at[x][y] >> 1) + (at[x - 1][y] >> 2) + (at[x][y - 1] >> 2) + (at[x + 1][y] >> 3) + (at[x][y + 1] >> 3);
            if (isLitByGl) {
                colors.light[x][y] = 74 - shadow;
                continue;
            }
            const int slopeX = heights.at(x + 1, y) - heights.at(x - 1, y), slopeZ = heights.at(x, y + 1) - heights.at(x, y - 1);
            const int size = truncToInt(std::sqrt((double)(slopeX * slopeX + slopeZ * slopeZ + 65536)));
            const int facing = divide(slopeX << 8, size) * lightX + divide(-65536, size) * lightY + divide(slopeZ << 8, size) * lightZ;
            colors.light[x][y] = divide(facing, strength) + ambient - (theClient().gl.enabled ? truncToInt((float)shadow * 1.7f) : shadow);
        }
    }
}

bool isWater(const FloType& type) {
    return type.texture != -1 && theClient().rasteriser.textures->info(type.texture).material == Materials::WATER;
}

// The colour and density of the water on a tile or next to it, or 0
int waterAt(const GroundLevel& ground, int x, int y) {
    const auto look = [&](int atX, int atY) {
        if (!isOnMap(atX, atY) || ground.overlay[atX][atY] == 0) return 0;
        const Ref<FloType> type = theClient().floTypes.get(ground.overlay[atX][atY] - 1);
        return isWater(*type) ? type->waterColor + (type->waterOpacity << 24) : 0;
    };
    if (const int water = look(x, y)) return water;
    for (int nextX = x - 1; nextX <= x + 1; nextX++) {
        for (int nextY = y - 1; nextY <= y + 1; nextY++) {
            if (const int water = look(nextX, nextY)) return water;
        }
    }
    return 0;
}

} // namespace

Terrain::Terrain(bool underwater) : underwater(underwater), levels(underwater ? 1 : 4) {
    theClient().scene.firstVisibleLevel = 99;
}

void Terrain::readTile(Buffer& buffer, int level, int x, int y, int rotation, int noiseX, int noiseY) {
    const bool isUsed = isOnMap(x, y);
    if (isUsed && !underwater) theClient().scene.renderFlags.at(level, x, y) = 0;
    int code;
    while ((code = buffer.g1()) > 1) {
        const int overlay = code <= 49 ? buffer.g1() : 0;
        if (!isUsed) continue;
        GroundLevel& ground = levels[level];
        if (code <= 49) {
            ground.overlay[x][y] = (uint8_t)overlay;
            ground.shape[x][y] = (uint8_t)((code - 2) / 4);
            ground.rotation[x][y] = (uint8_t)((code - 2 + rotation) & 3);
        } else if (code > 81) {
            ground.underlay[x][y] = (uint8_t)(code - 81);
        } else if (!underwater) {
            theClient().scene.renderFlags.at(level, x, y) = (int8_t)(code - 49);
        }
    }
    int height = code == 1 ? buffer.g1() : 0;
    if (!isUsed) return;
    int& to = theClient().scene.tileHeights().at(level, x, y);
    if (underwater) {
        to = theClient().scene.surface.heights.at(0, x, y) + height * 8;
        return;
    }
    if (code == 0) {
        height = level == 0 ? PerlinNoise::getTileHeight(y + noiseY + 556238, x + noiseX + 932731) : 30;
    } else if (height == 1) {
        height = 0;
    }
    to = (level == 0 ? 0 : theClient().scene.tileHeights().at(level - 1, x, y)) - height * 8;
}

void Terrain::read(const Array<int8_t>& data, int toX, int toY) {
    const int noiseX = theClient().scene.centralZoneX * 8 - 48, noiseY = theClient().scene.centralZoneY * 8 - 48;
    Buffer buffer(data);
    for (int level = 0; level < (int)levels.size(); level++) {
        for (int x = toX; x < toX + 64; x++) {
            for (int y = toY; y < toY + 64; y++) {
                if (!underwater) makeWalkable(level, x, y);
                readTile(buffer, level, x, y, 0, noiseX, noiseY);
            }
        }
    }
    if (!theClient().gl.enabled || underwater) return;
    const int regionId = (((toX + theClient().camera.originX) >> 6) << 8) + ((toY + theClient().camera.originY) >> 6);
    const Environment environment = readLights(buffer, [&](Light& light) {
        light.isSteady = regionId == 8005 && light.x == 3063 && light.y == 3046 && light.level == 2;
        light.x += toX << 7;
        light.y += toY << 7;
        addLight(light);
    });
    for (int x = std::max(toX >> 3, 0); x < std::min((toX >> 3) + 8, 13); x++) {
        for (int y = std::max(toY >> 3, 0); y < std::min((toY >> 3) + 8, 13); y++) theClient().atmosphere.environments[x][y] = environment;
    }
}

void Terrain::readChunk(const Array<int8_t>& data, const MapPart& chunk) {
    Buffer buffer(data);
    for (int level = 0; level < (int)levels.size(); level++) {
        for (int regionX = 0; regionX < 64; regionX++) {
            for (int regionY = 0; regionY < 64; regionY++) {
                if (!chunk.contains(level, regionX, regionY)) {
                    readTile(buffer, 0, -1, -1, 0, 0, 0);
                    continue;
                }
                int x = regionX & 7, y = regionY & 7;
                turn(chunk.rotation, 7, x, y);
                if (!underwater) makeWalkable(chunk.toLevel, chunk.toX + x, chunk.toY + y);
                readTile(buffer, chunk.toLevel, chunk.toX + x, chunk.toY + y, chunk.rotation, 0, 0);
            }
        }
    }
    if (!theClient().gl.enabled || underwater) return;
    theClient().atmosphere.environments[chunk.toX >> 3][chunk.toY >> 3] = readLights(buffer, [&](Light& light) {
        if (!chunk.contains(light.level, light.x >> 7, light.y >> 7)) return;
        light.x &= 1023;
        light.y &= 1023;
        turn(chunk.rotation, 1023, light.x, light.y);
        light.x += chunk.toX << 7;
        light.y += chunk.toY << 7;
        addLight(light);
    });
}

void Terrain::setEmpty(int level, int toX, int toY, int size) {
    // It goes on from the ground west and south of it, where that isn't as high as the level below.
    Grid<int>& heights = theClient().scene.tileHeights()[level];
    const auto below = [&](int x, int y) { return level == 0 ? 0 : theClient().scene.tileHeights().at(level - 1, x, y); };
    for (int x = std::max(toX, 0); x <= toX + size && x < SIZE; x++) {
        for (int y = std::max(toY, 0); y <= toY + size && y < SIZE; y++) {
            levels[level].shadow[x][y] = 127;
            if (x < toX + size && y < toY + size) heights.at(x, y) = below(x, y);
        }
    }
    if (toX > 0 && toX < SIZE) {
        for (int y = std::max(toY + 1, 0); y < std::min(toY + size, (int)SIZE); y++) heights.at(toX, y) = heights.at(toX - 1, y);
    }
    if (toY > 0 && toY < SIZE) {
        for (int x = std::max(toX + 1, 0); x < std::min(toX + size, (int)SIZE); x++) heights.at(x, toY) = heights.at(x, toY - 1);
    }
    if (!isOnMap(toX, toY)) return;
    const int fromX[] = {toX - 1, toX, toX - 1}, fromY[] = {toY, toY - 1, toY - 1};
    for (int i = 0; i < 3; i++) {
        if (fromX[i] < 0 || fromY[i] < 0 || heights.at(fromX[i], fromY[i]) == below(fromX[i], fromY[i])) continue;
        heights.at(toX, toY) = heights.at(fromX[i], fromY[i]);
        break;
    }
}

void Terrain::build() {
    if (!underwater) {
        for (int level = 0; level < 4; level++) {
            for (int x = 0; x < SIZE; x++) {
                for (int y = 0; y < SIZE; y++) {
                    if ((theClient().scene.renderFlags.at(level, x, y) & 1) == 0) continue;
                    const int walkLevel = (theClient().scene.renderFlags.at(1, x, y) & 2) != 0 ? level - 1 : level;
                    if (walkLevel >= 0) theClient().pathFinder.collisionMaps[walkLevel]->flags.at(x, y) |= CollisionMap::FLOOR;
                }
            }
        }
        theClient().scene.lightnessJitter = ints::clamp(theClient().scene.lightnessJitter + truncToInt(randomDouble() * 5.0) - 2, -16, 16);
        theClient().scene.hueJitter = ints::clamp(theClient().scene.hueJitter + truncToInt(randomDouble() * 5.0) - 2, -8, 8);
    }
    for (int level = 0; level < (int)levels.size(); level++) buildLevel(level);
    theClient().scene.mergeNormals();
    if (underwater) return;
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) {
            if ((theClient().scene.renderFlags.at(1, x, y) & 2) != 0) theClient().scene.bridgeTile(x, y);
        }
    }
    addOccluders();
}

void Terrain::buildLevel(int level) {
    GroundLevel& ground = levels[level];
    const Grid<int>& heights = theClient().scene.tileHeights()[level];
    const Grid<int>& lowest = theClient().scene.tileHeights()[0];
    const std::unique_ptr<GroundColors> colors(new GroundColors());
    light(ground, heights, *colors);
    blendUnderlays(ground, *colors);

    for (int x = 1; x < SIZE - 1; x++) {
        for (int y = 1; y < SIZE - 1; y++) {
            if (!underwater && !theClient().scene.isShown(level, x, y)) continue;
            theClient().scene.firstVisibleLevel = std::min(theClient().scene.firstVisibleLevel, level);
            const int underlayId = ground.underlay[x][y], overlayId = ground.overlay[x][y];
            if (underlayId == 0 && overlayId == 0) continue;

            // Of the corners: south-west, south-east, north-east, north-west
            const int cornerX[] = {x, x + 1, x + 1, x}, cornerY[] = {y, y, y + 1, y + 1};
            int light[4], middle = 0;  // of the height above the lowest ground
            GroundTile::Corners height, below, over;
            for (int i = 0; i < 4; i++) {
                height.at[i] = heights.at(cornerX[i], cornerY[i]);
                light[i] = colors->light[cornerX[i]][cornerY[i]];
                middle += height.at[i] - lowest.at(cornerX[i], cornerY[i]);
            }
            middle >>= 2;
            const bool isFlat = height.at[0] == height.at[1] && height.at[0] == height.at[2] && height.at[0] == height.at[3];
            const Ref<FloType> overlay = overlayId == 0 ? Ref<FloType>() : theClient().floTypes.get(overlayId - 1);
            if (level > 0 && isFlat && (underlayId != 0 || ground.shape[x][y] == 0) && (overlay == nullptr || overlay->occludeUnderlay)) {
                ground.hides[x][y] |= GroundLevel::FLOOR;
            }

            int underlayRgb = 0;
            bool underlayCastsShadow = false;
            for (int i = 0; i < 4; i++) below.at[i] = colors::NO_COLOR;
            if (underlayId != 0) {
                const int hsl = colors->underlay[x][y];
                underlayRgb = theClient().rasteriser.palette[colors::shadeUnderlay(varied(hsl), 96)];
                underlayCastsShadow = hsl != -1 && theClient().fluTypes.get(underlayId - 1)->blockShadow;
                for (int i = 0; i < 4; i++) below.at[i] = colors::shadeUnderlay(hsl, light[i]);
            }
            if (theClient().gl.enabled && !underwater && level == 0 && !theClient().scene.tileWaterData.empty()) {
                if (const int water = waterAt(ground, x, y)) theClient().scene.tileWaterData.at(x, y) = water;
            }

            Tile& tile = theClient().scene.makeTile(level, x, y);
            if (overlay == nullptr) {
                tile.ground = makeOwned<GroundTile>(GroundTile::PLAIN, 0, x, y, height, below, below, -1, underlayRgb, underlayRgb, false);
                if (theClient().gl.enabled && level > 0 && underlayCastsShadow) {
                    theClient().shadowMap.addFloor(x, y, middle, GroundTile::PLAIN, 0, true, true);
                }
                continue;
            }

            int texture = overlay->texture;
            if (texture >= 0 && !theClient().rasteriser.textures->info(texture).repeating) texture = -1;
            int hsl, overlayRgb;
            if (texture >= 0) {
                hsl = -1;
                overlayRgb = theClient().rasteriser.palette[colors::shadeOverlay(theClient().rasteriser.textures->info(texture).averageColor, 96)];
            } else if (overlay->baseColor == -1) {
                hsl = -2;
                overlayRgb = 0;
            } else {
                hsl = overlay->baseColor;
                overlayRgb = theClient().rasteriser.palette[colors::shadeOverlay(varied(hsl), 96)];
            }
            if (overlay->secondaryColor >= 0) overlayRgb = theClient().rasteriser.palette[colors::shadeOverlay(varied(overlay->secondaryColor), 96)];
            for (int i = 0; i < 4; i++) over.at[i] = colors::shadeOverlay(hsl, light[i]);

            const int shape = ground.shape[x][y] + GroundTile::PLAIN, rotation = ground.rotation[x][y];
            tile.ground = makeOwned<GroundTile>(shape, shape == GroundTile::PLAIN ? 0 : rotation, x, y, height, below, over, texture, underlayRgb, overlayRgb, isFlat);
            if (theClient().gl.enabled && level > 0) {
                theClient().shadowMap.addFloor(x, y, middle, shape, rotation, underlayCastsShadow, hsl != -2 && overlay->castsShadow);
            }
        }
    }
    if (theClient().gl.enabled) buildGroundMeshes(ground, *colors, level, underwater);
}

// Finds large walls and floors, which hide what is behind them
void Terrain::addOccluders() {
    struct Range { int first, last; };
    // Takes in what is next to a place as long as the flag is set there: first along one way, then all of
    // that along the other. isSet gets a place on both.
    const auto grow = [](int at, int acrossAt, int acrossEnd, Range& along, Range& across, const std::function<bool(int, int)>& isSet) {
        along = {at, at};
        across = {acrossAt, acrossAt};
        while (along.first > 0 && isSet(along.first - 1, acrossAt)) along.first--;
        while (along.last < SIZE && isSet(along.last + 1, acrossAt)) along.last++;
        const auto isAllSet = [&](int acrossAt) {
            for (int i = along.first; i <= along.last; i++) {
                if (!isSet(i, acrossAt)) return false;
            }
            return true;
        };
        while (across.first > 0 && isAllSet(across.first - 1)) across.first--;
        while (across.last < acrossEnd && isAllSet(across.last + 1)) across.last++;
        return (along.last + 1 - along.first) * (across.last + 1 - across.first);
    };
    const LevelGrids<int>& heights = theClient().scene.tileHeights();
    Range along, across;
    for (int level = 0; level < 4; level++) {
        for (int y = 0; y <= SIZE; y++) {
            for (int x = 0; x <= SIZE; x++) {
                if ((levels[level].hides[x][y] & GroundLevel::WEST_WALL) != 0 &&
                    grow(y, level, 3, along, across, [&](int atY, int atLevel) { return (levels[atLevel].hides[x][atY] & GroundLevel::WEST_WALL) != 0; }) >= 8) {
                    theClient().occlusion.add(Occlusion::WALL_ACROSS_X, {x * 128, x * 128, along.first * 128, along.last * 128 + 128, heights.at(across.last, x, along.first) - 240, heights.at(across.first, x, along.first)});
                    for (int l = across.first; l <= across.last; l++) {
                        for (int i = along.first; i <= along.last; i++) levels[l].hides[x][i] &= ~GroundLevel::WEST_WALL;
                    }
                }
                if ((levels[level].hides[x][y] & GroundLevel::SOUTH_WALL) != 0 &&
                    grow(x, level, 3, along, across, [&](int atX, int atLevel) { return (levels[atLevel].hides[atX][y] & GroundLevel::SOUTH_WALL) != 0; }) >= 8) {
                    theClient().occlusion.add(Occlusion::WALL_ACROSS_Y, {along.first * 128, along.last * 128 + 128, y * 128, y * 128, heights.at(across.last, along.first, y) - 240, heights.at(across.first, along.first, y)});
                    for (int l = across.first; l <= across.last; l++) {
                        for (int i = along.first; i <= along.last; i++) levels[l].hides[i][y] &= ~GroundLevel::SOUTH_WALL;
                    }
                }
                if ((levels[level].hides[x][y] & GroundLevel::FLOOR) != 0 &&
                    grow(y, x, SIZE, along, across, [&](int atY, int atX) { return (levels[level].hides[atX][atY] & GroundLevel::FLOOR) != 0; }) >= 4) {
                    const int height = heights.at(level, across.first, along.first);
                    theClient().occlusion.add(Occlusion::FLOOR, {across.first * 128, across.last * 128 + 128, along.first * 128, along.last * 128 + 128, height, height});
                    for (int atX = across.first; atX <= across.last; atX++) {
                        for (int i = along.first; i <= along.last; i++) levels[level].hides[atX][i] &= ~GroundLevel::FLOOR;
                    }
                }
            }
        }
    }
}

} // namespace rt4
