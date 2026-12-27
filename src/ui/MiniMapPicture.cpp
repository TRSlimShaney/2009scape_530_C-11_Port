#include "ui/MiniMapPicture.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>

#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/MsiType.h"
#include "config/MsiTypeList.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Random.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "world/CollisionMap.h"
#include "world/MapLocs.h"
#include "world/PathFinder.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"

namespace rt4 {

Ref<Sprite> MiniMapPicture::sprite;
std::vector<MiniMapPicture::Icon> MiniMapPicture::icons;
Ref<SoftwareSprite> MiniMapPicture::s_unfinished;
int MiniMapPicture::s_level = -1;

namespace {

const int SIZE = MiniMapPicture::SIZE;
const int TILES = 104;

// Of a loc on the map
struct Loc {
    Ref<LocType> type;
    int shape, rotation;
    bool hasOptions;

    explicit Loc(int64_t key)
        : type(LocTypeList::get((int)ushr64(key, 32) & 0x7FFFFFFF)), shape((int)key >> 14 & 31), rotation((int)key >> 20 & 3), hasOptions(key > 0) {}
};

// The top left pixel of a tile. The picture's rows go south.
int leftOf(int x) { return MiniMapPicture::BORDER + x * 4; }
int topOf(int y) { return MiniMapPicture::BORDER + (TILES - 1 - y) * 4; }

// Some of these are on the level above: bridges
template <typename Draw> bool forTiles(int level, const Draw& draw) {
    for (int y = 1; y < TILES - 1; y++) {
        for (int x = 1; x < TILES - 1; x++) {
            if ((theClient().scene.renderFlags.at(level, x, y) & 0x18) == 0 && !draw(level, x, y)) return false;
            if (level < 3 && (theClient().scene.renderFlags.at(level + 1, x, y) & 0x8) != 0 && !draw(level + 1, x, y)) return false;
        }
    }
    return true;
}

// ---- The ground --------------------------------------------------------------------------------

void drawGroundOf(ArrayView<int> pixels, int level, int x, int y) {
    // Where the overlay is, for each shape: a row of the tile in each digit, with its left pixel in the highest bit
    static const uint16_t SHAPES[] = {0x0000, 0xFFFF, 0x8CEF, 0xCC88, 0x3311, 0x77FF, 0xEEFF, 0xCCCC, 0x008C, 0xFF73, 0xFC88, 0x0377, 0x006F};
    const Owned<Tile>& tile = theClient().scene.tiles().at(level, x, y);
    if (tile == nullptr || tile->ground == nullptr) return;
    const GroundTile& ground = *tile->ground;
    const bool isPlain = ground.shape == GroundTile::PLAIN;
    if (isPlain && ground.overlayRgb == 0) return;
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            int place;  // in the shape, before it was turned
            switch (ground.rotation) {
            case 0: place = row * 4 + column; break;
            case 1: place = (3 - column) * 4 + row; break;
            case 2: place = 15 - row * 4 - column; break;
            default: place = column * 4 + 3 - row; break;
            }
            const bool isOverlay = (SHAPES[ground.shape] >> (15 - place) & 1) != 0;
            if (isOverlay || ground.underlayRgb != 0) pixels[(topOf(y) + row) * SIZE + leftOf(x) + column] = isOverlay ? ground.overlayRgb : ground.underlayRgb;
        }
    }
}

// ---- Walls and scenery -------------------------------------------------------------------------

// Four pixels
void drawLine(int x, int y, int stepX, int stepY, int color) {
    for (int i = 0; i < 4; i++) SoftwareRaster::pixels[(y + i * stepY) * SIZE + x + i * stepX] = color;
}

void drawSide(int x, int y, int side, int color) {
    switch (side & 3) {
    case 0: drawLine(leftOf(x), topOf(y), 0, 1, color); break;
    case 1: drawLine(leftOf(x), topOf(y), 1, 0, color); break;
    case 2: drawLine(leftOf(x) + 3, topOf(y), 0, 1, color); break;
    case 3: drawLine(leftOf(x), topOf(y) + 3, 1, 0, color); break;
    }
}

void drawWall(const Loc& wall, int x, int y, int color) {
    enum { STRAIGHT = 0, CORNER = 2, PILLAR = 3 };
    if (wall.shape == STRAIGHT || wall.shape == CORNER) drawSide(x, y, wall.rotation, color);
    if (wall.shape == CORNER) drawSide(x, y, wall.rotation + 1, color);
    if (wall.shape == PILLAR) {
        const int right = wall.rotation == 1 || wall.rotation == 2 ? 3 : 0, down = wall.rotation >= 2 ? 3 : 0;
        SoftwareRaster::pixels[(topOf(y) + down) * SIZE + leftOf(x) + right] = color;
    }
}

void drawDiagonalWall(const Loc& wall, int x, int y) {
    const int color = wall.hasOptions ? 0xEE0000 : 0xEEEEEE;
    if (wall.rotation & 1) drawLine(leftOf(x), topOf(y), 1, 1, color);
    else drawLine(leftOf(x), topOf(y) + 3, 1, -1, color);
}

// Its picture; false if that is not there yet
bool drawScenery(const Loc& loc, int x, int y) {
    const LocType& type = *loc.type;
    const Ref<MsiType> picture = MsiTypeList::get(type.mapscene);
    if (picture->spriteId == -1) return true;
    const int rotation = type.mapSceneRotated ? (loc.rotation + type.mapSceneAngleOffset) & 3 : 0;
    const Ref<SoftwareIndexedSprite> sprite = picture->getSprite(rotation);
    if (sprite == nullptr) return false;
    int across = type.width, down = type.length;
    if (rotation & 1) std::swap(across, down);
    const int width = picture->stretchToTile ? across * 4 : sprite->innerWidth, height = picture->stretchToTile ? down * 4 : sprite->innerHeight;
    const int top = topOf(y + down - 1);
    if (picture->tintColor == 0) sprite->renderScaled(leftOf(x), top, width, height);
    else sprite->renderScaledTinted(leftOf(x), top, width, height, picture->tintColor);
    return true;
}

struct WallColors { int wall, door; };

bool drawLocsOf(int level, int x, int y, const WallColors& colors) {
    const int64_t wall = theClient().scene.getKey(level, MapLocs::WALL, x, y);
    if (wall != 0) {
        const Loc loc(wall);
        if (loc.type->mapscene == -1) drawWall(loc, x, y, loc.hasOptions ? colors.door : colors.wall);
        else if (!drawScenery(loc, x, y)) return false;
    }
    const int64_t scenery = theClient().scene.getKey(level, MapLocs::SCENERY, x, y);
    if (scenery != 0) {
        const int DIAGONAL_WALL = 9;
        const Loc loc(scenery);
        if (loc.type->mapscene != -1) {
            if (!drawScenery(loc, x, y)) return false;
        } else if (loc.shape == DIAGONAL_WALL) {
            drawDiagonalWall(loc, x, y);
        }
    }
    const int64_t decor = theClient().scene.getKey(level, MapLocs::GROUND_DECOR, x, y);
    if (decor == 0) return true;
    const Loc loc(decor);
    return loc.type->mapscene == -1 || drawScenery(loc, x, y);
}

int iconOf(const LocType& type) {
    if (type.variants) {
        for (int id : type.variants.ids) {
            if (id == -1) continue;
            const int icon = LocTypeList::get(id)->mapfunction;
            if (icon >= 0) return icon;
        }
    }
    return type.mapfunction;
}

} // namespace

void MiniMapPicture::forget() { s_level = -1; }

void MiniMapPicture::clear() {
    forget();
    sprite = nullptr;
}

bool MiniMapPicture::update(int level) {
    if (level == s_level) return false;
    if (s_unfinished == nullptr) {
        s_unfinished = GlRenderer::enabled || sprite == nullptr ? makeRef<SoftwareSprite>(SIZE, SIZE) : castRef<SoftwareSprite>(sprite);
        drawGround(level);
        findIcons(level);
    }
    s_unfinished->makeTarget();
    const bool isFinished = drawLocs(level);
    if (GlRenderer::enabled) SoftwareRaster::pixels = nullptr;
    else SoftwareRaster::frameBuffer->makeTarget();
    if (!isFinished) return false;

    if (GlRenderer::enabled) {
        std::replace(s_unfinished->pixels.begin(), s_unfinished->pixels.end(), 0, 1);  // 0 is see-through
        sprite = makeRef<GlSprite>(*s_unfinished);
    } else {
        sprite = s_unfinished;
    }
    s_unfinished = nullptr;
    s_level = level;
    return true;
}

void MiniMapPicture::drawGround(int level) {
    const ArrayView<int> pixels = s_unfinished->pixels;
    std::fill(pixels.begin(), pixels.end(), 1);
    forTiles(level, [&pixels](int level, int x, int y) {
        drawGroundOf(pixels, level, x, y);
        return true;
    });
}

void MiniMapPicture::findIcons(int level) {
    static const int FIXED[] = {22, 29, 34, 36, 46, 47, 48};  // stay where they are
    const Grid<int>& flags = theClient().pathFinder.collisionMaps.at(level)->flags;
    icons.clear();
    for (int x = 0; x < TILES; x++) {
        for (int y = 0; y < TILES; y++) {
            const int64_t key = theClient().scene.getKey(level, MapLocs::GROUND_DECOR, x, y);
            if (key == 0) continue;
            const Loc loc(key);
            const int icon = iconOf(*loc.type);
            if (icon < 0) continue;
            int iconX = x, iconY = y;
            if (std::find(std::begin(FIXED), std::end(FIXED), icon) == std::end(FIXED)) {
                for (int step = 0; step < 10; step++) {
                    switch (truncToInt(randomDouble() * 4.0)) {
                    case 0: if (iconX > 0 && iconX > x - 3 && (flags.at(iconX - 1, iconY) & CollisionMap::FROM_EAST) == 0) iconX--; break;
                    case 1: if (iconX < TILES - 1 && iconX < x + 3 && (flags.at(iconX + 1, iconY) & CollisionMap::FROM_WEST) == 0) iconX++; break;
                    case 2: if (iconY > 0 && iconY > y - 3 && (flags.at(iconX, iconY - 1) & CollisionMap::FROM_NORTH) == 0) iconY--; break;
                    case 3: if (iconY < TILES - 1 && iconY < y + 3 && (flags.at(iconX, iconY + 1) & CollisionMap::FROM_SOUTH) == 0) iconY++; break;
                    }
                }
            }
            icons.push_back(Icon{loc.type->id, iconX, iconY});
        }
    }
}

bool MiniMapPicture::drawLocs(int level) {
    // Never quite the same colors either
    const auto part = []() { return 228 + truncToInt(randomDouble() * 20.0); };
    const int green = part(), red = part(), blue = part(), door = part();
    const WallColors colors = {red << 16 | green << 8 | blue, door << 16};
    return forTiles(level, [&colors](int level, int x, int y) { return drawLocsOf(level, x, y, colors); });
}

} // namespace rt4
