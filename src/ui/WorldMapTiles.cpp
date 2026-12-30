#include "ui/WorldMapTiles.h"

#include "cache/ByteReader.h"
#include "client/Client.h"
#include "config/FloType.h"
#include "config/FloTypeList.h"
#include "config/FluType.h"
#include "config/FluTypeList.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/Arithmetic.h"
#include "core/ColorUtils.h"
#include "core/IntUtils.h"
#include "core/Object.h"
#include "core/Random.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "world/SceneGraph.h"
#include "ui/WorldMap.h"

namespace rt4 {

namespace {

const int CHUNK = 64;
const int BLUR = 5;  // the ground's colors are mixed with those of as many tiles around


// lightness and hue are added to the color's own; the hue counts from bit 10
int tinted(int hsl, int lightness, int hue) {
    return ((hsl + hue) & 0xFC00) + (hsl & 0x380) + ints::clamp((hsl & 0x7F) + lightness, 0, 127);
}

int overlayColor(Client& client, const FloType& type) {
    const int lightness = client.scene.lightnessJitter >> 1, hue = (client.scene.hueJitter >> 2) << 10;
    int hsl;
    if (type.secondaryColor >= 0) hsl = tinted(type.secondaryColor, lightness, hue);
    else if (type.texture >= 0 && client.rasteriser.textures->info(type.texture).repeating) hsl = client.rasteriser.textures->info(type.texture).averageColor;
    else if (type.baseColor == -1) return -1;
    else hsl = tinted(type.baseColor, lightness, hue);
    return client.rasteriser.palette.at(colors::shadeOverlay(hsl, 96));
}

// The colors of several tiles
struct GroundSum {
    int hue = 0, saturation = 0, lightness = 0, chroma = 0, count = 0;

    void add(const GroundSum& other, int sign) {
        hue += sign * other.hue;
        saturation += sign * other.saturation;
        lightness += sign * other.lightness;
        chroma += sign * other.chroma;
        count += sign * other.count;
    }

    void add(Client& client, int underlay, int sign) {
        if (underlay == 0) return;
        const Ref<FluType> type = client.fluTypes.get(underlay - 1);
        hue += sign * type->weightedHue;
        saturation += sign * type->saturation;
        lightness += sign * type->lightness;
        chroma += sign * type->chroma;
        count += sign;
    }

    int hsl() const { return chroma == 0 ? 0 : colors::packHsl(divide(hue * 256, chroma), divide(saturation, count), divide(lightness, count)); }
};

} // namespace

WorldMapTiles::WorldMapTiles(Client& client, int originX, int originY, int width, int length, int background)
    : client_(client), originX(originX), originY(originY), width(width), length(length), chunks_((width / CHUNK) * (length / CHUNK)), overlayColors_(256), background_(background) {
    for (int i = 0; i < client_.floTypes.capacity && i < 255; i++) {
        const Ref<FloType> type = client_.floTypes.get(i);
        if (type != nullptr) overlayColors_[i + 1] = overlayColor(client_, *type);
    }
}

void WorldMapTiles::pickTint(Client& client) {
    client.worldMap.groundLightness = (truncToInt(randomDouble() * 33.0) - 16) >> 1;
    client.worldMap.groundHue = ((truncToInt(randomDouble() * 17.0) - 8) >> 2) << 10;
}

const WorldMapTiles::Chunk* WorldMapTiles::chunkAt(int x, int y) const {
    return x >= 0 && x < width && y >= 0 && y < length ? &chunks_[x / CHUNK * (length / CHUNK) + y / CHUNK] : nullptr;
}

int WorldMapTiles::backgroundAt(int x, int y) const {
    if (background_ != -1) return background_;
    return (x & 4) == (y & 4) ? overlayColors_[client_.floTypes.waterOverlayId + 1] : 0x4B5368;
}

// The files have chunks, or parts of 8 by 8 tiles of them. Calls read(chunk, tile, x, y) to read
// each tile of them, with no chunk if it isn't on this map.
template <typename Read> void WorldMapTiles::readTiles(ByteReader& data, const Read& read) {
    while (!data.isAtEnd()) {
        int fromX = 0, fromY = 0, size = CHUNK;
        if (data.g1() == 1) {
            fromX = data.g1() * 8;
            fromY = data.g1() * 8;
            size = 8;
        }
        const int left = data.g1() * CHUNK - originX;
        const int bottom = originY + length - data.g1() * CHUNK - 1;
        Chunk* const chunk = const_cast<Chunk*>(chunkAt(left, bottom));
        for (int x = fromX; x < fromX + size; x++) {
            for (int y = fromY; y < fromY + size; y++) read(chunk, (CHUNK - 1 - y) * CHUNK + x, left + x, bottom - y);
        }
    }
}

void WorldMapTiles::readGround(ByteReader& data) {
    std::vector<uint8_t> underlays(width * length);  // FluTypes, + 1
    readTiles(data, [&](const Chunk* chunk, int, int x, int y) {
        const uint8_t underlay = (uint8_t)data.g1();
        if (chunk != nullptr) underlays[x * length + y] = underlay;
    });

    std::vector<GroundSum> columns(length);  // of each row, over the tiles near x
    std::vector<PackedTilesWriter> ground(length / CHUNK);  // of the chunks at x
    for (int x = -BLUR; x < width; x++) {
        for (int y = 0; y < length; y++) {
            if (x + BLUR < width) columns[y].add(client_, underlays[(x + BLUR) * length + y], 1);
            if (x - BLUR >= 0) columns[y].add(client_, underlays[(x - BLUR) * length + y], -1);
        }
        if (x < 0) continue;
        GroundSum sum;
        for (int y = -BLUR; y < length; y++) {
            if (y + BLUR < length) sum.add(columns[y + BLUR], 1);
            if (y - BLUR >= 0) sum.add(columns[y - BLUR], -1);
            if (y < 0 || underlays[x * length + y] == 0) continue;
            Chunk& chunk = chunks_[x / CHUNK * (length / CHUNK) + y / CHUNK];
            const int color = client_.rasteriser.palette.at(colors::shadeUnderlay(tinted(sum.hsl(), client_.worldMap.groundLightness, client_.worldMap.groundHue), 96));
            ground[y / CHUNK].set(chunk.ground, y % CHUNK * CHUNK + x % CHUNK, color);
        }
        if (x % CHUNK == CHUNK - 1) for (PackedTilesWriter& writer : ground) writer.finish();
    }
}

void WorldMapTiles::readOverlays(ByteReader& data, bool isUpper) {
    PackedTilesWriter writer;
    readTiles(data, [&](Chunk* chunk, int tile, int, int) {
        const int id = data.g1();
        if (id == 0) return;
        const int shape = data.g1();
        if (chunk != nullptr) writer.set(isUpper ? chunk->upper : chunk->lower, tile, id | shape << 8);
    });
    writer.finish();
}

void WorldMapTiles::readLocs(ByteReader& data) {
    enum { HAS_WALL = 1, HAS_SCENERY = 2, HAS_ICON = 4 };
    PackedTilesWriter walls, sceneries, iconTiles;
    readTiles(data, [&](Chunk* chunk, int tile, int x, int y) {
        const int flags = data.g1();
        const int wall = flags & HAS_WALL ? data.g1() : 0, scenery = flags & HAS_SCENERY ? data.g3() : 0, loc = flags & HAS_ICON ? data.g3() : 0;
        if (chunk == nullptr) return;
        if (wall != 0) walls.set(chunk->walls, tile, wall);
        if (scenery != 0) sceneries.set(chunk->scenery, tile, scenery);
        if (!(flags & HAS_ICON)) return;
        Ref<LocType> type = client_.locTypes.get(loc - 1);
        if (type->variants) {
            type = type->getVariant(client_);
            if (type == nullptr || type->mapfunction == -1) return;
        }
        iconTiles.set(chunk->icons, tile, type->mapfunction + 1);
        icons.push_back(Icon{type->mapfunction, x - x % CHUNK, y - y % CHUNK + CHUNK - 1});
    });
    walls.finish();
    sceneries.finish();
    iconTiles.finish();
}

} // namespace rt4
