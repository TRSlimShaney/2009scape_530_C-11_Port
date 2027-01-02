#include "ui/WorldMapDrawing.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>

#include "config/MsiType.h"
#include "config/MsiTypeList.h"
#include "core/Arithmetic.h"
#include "core/Object.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "ui/MapList.h"

namespace rt4 {

WorldMapDrawing::WorldMapDrawing(Client& client, const WorldMapTiles& map, const Area& tiles, const Area& screen, bool isCutLeft, bool isCutAbove)
    : client_(client), map_(map), tiles_(tiles), screen_(screen),
      scaleX_(divide((screen.right - screen.left) << 16, tiles.right - tiles.left)), scaleY_(divide((screen.bottom - screen.top) << 16, tiles.bottom - tiles.top)), isCutLeft_(isCutLeft), isCutAbove_(isCutAbove) {}

WorldMapDrawing::Span WorldMapDrawing::column(int x) const {
    const int start = ((x - tiles_.left) * scaleX_) >> 16, end = ((x - tiles_.left + 1) * scaleX_) >> 16;
    return Span{screen_.left + start, end - start};
}

WorldMapDrawing::Span WorldMapDrawing::row(int y) const {
    const int start = ((y - tiles_.top) * scaleY_) >> 16, end = ((y - tiles_.top + 1) * scaleY_) >> 16;
    return Span{screen_.top + start, end - start};
}

// Calls draw(chunk, tile, box) for those of the tiles that are on the map
template <typename Draw> void WorldMapDrawing::forTiles(const Area& tiles, const Draw& draw) const {
    for (int x = tiles.left; x < tiles.right; x++) {
        const Span across = column(x);
        if (across.size <= 0) continue;
        for (int y = tiles.top; y < tiles.bottom; y++) {
            const Span down = row(y);
            const WorldMapTiles::Chunk* const chunk = map_.chunkAt(x, y);
            if (down.size > 0 && chunk != nullptr) draw(*chunk, (y & 63) << 6 | (x & 63), Box{across.start, down.start, across.size, down.size});
        }
    }
}

void WorldMapDrawing::drawTiles() const {
    // Where the map goes on, one tile more, as the last one that fits may be cut off
    const int right = tiles_.right + (isCutLeft_ || map_.width > tiles_.right), bottom = tiles_.bottom + (isCutAbove_ || map_.length > tiles_.bottom);
    for (int x = tiles_.left; x < right; x++) {
        const Span across = column(x);
        if (across.size <= 0) continue;
        for (int y = tiles_.top; y < bottom; y++) {
            const Span down = row(y);
            if (down.size > 0) drawTile(map_.chunkAt(x, y), x, y, Box{across.start, down.start, across.size, down.size});
        }
    }
    // Scenery is larger than its tile, so what is just outside may be seen too.
    forTiles(Area{tiles_.left - 2, tiles_.top - 2, right + 2, bottom + 2}, [this](const WorldMapTiles::Chunk& chunk, int tile, const Box& box) {
        const int scenery = chunk.scenery.at(tile);
        if (scenery != 0) drawScenery(client_, box, scenery);
    });
}

void WorldMapDrawing::drawTile(const WorldMapTiles::Chunk* chunk, int x, int y, const Box& box) const {
    const int tile = (y & 63) << 6 | (x & 63);
    int ground = chunk == nullptr || chunk->ground.isEmpty() ? map_.backgroundAt(x, y) : chunk->ground.at(tile);
    if (ground == 0) ground = 1;  // (0 is see-through)
    const auto fill = [&box, this](int color) { client_.raster.fillRect(box.x, box.y, box.width, box.height, color); };
    if (chunk == nullptr) {
        fill(ground);
        return;
    }

    const bool isTiny = box.width <= 1 || box.height <= 1;
    const int lowerOverlay = chunk->lower.at(tile), upperOverlay = chunk->upper.at(tile);
    const int lower = map_.colorOf(lowerOverlay), upper = map_.colorOf(upperOverlay);
    if (lower == 0 && upper == 0) fill(ground);
    if (lower != 0) {
        const int shape = lowerOverlay >> 8, color = lower == -1 ? 1 : lower;
        if (shape >> 2 == 0 || isTiny) fill(color);
        else drawShape(client_, box, shape >> 2, shape & 3, color, true, ground);
    }
    if (upper != 0) {
        const int shape = upperOverlay >> 8, color = upper == -1 ? ground : upper;
        if (shape >> 2 == 0 || isTiny) fill(color);
        drawShape(client_, box, shape >> 2, shape & 3, color, lower == 0, 0);
    }
    const int wall = chunk->walls.at(tile);
    if (wall != 0) drawWall(client_, box, wall);
}

// Fills the part of the tile that an overlay of that shape covers. Each row of it is covered from the
// left up to some place, or from there to the right.
void WorldMapDrawing::drawShape(Client& client, const Box& box, int shape, int turns, int color, bool fillsRest, int rest) {
    enum { DIAGONAL = 1, LOW_CORNER, LOW_CORNER_MIRRORED, HIGH_CORNER, HIGH_CORNER_MIRRORED, HALF, SMALL_CORNER, NO_SMALL_CORNER };
    enum { U = 1, M = 2 };  // upside down, mirrored
    static const struct { uint8_t flips[4]; bool isFromPlace[4]; } SHAPES[] = {
        {{0, U, 0, U}, {false, false, true, true}},
        {{U, 0, M, U | M}, {false, true, false, true}},
        {{U | M, U, 0, M}, {false, true, false, true}},
        {{U, 0, M, U | M}, {true, false, true, false}},
        {{U | M, U, 0, M}, {true, false, true, false}},
        {{0, 0, 0, 0}, {false, false, true, true}},
        {{0, U, U | M, M}, {false, false, false, false}},
        {{0, U, U | M, M}, {true, true, true, true}},
    };
    if (shape == 9 || shape == 10) {
        turns += shape == 9 ? 1 : 3;
        shape = DIAGONAL;
    } else if (shape == 11) {
        turns += 3;
        shape = NO_SMALL_CORNER;
    }
    turns &= 3;
    if (shape < DIAGONAL || shape > NO_SMALL_CORNER) return;
    const int flips = SHAPES[shape - 1].flips[turns];
    const bool isFromPlace = SHAPES[shape - 1].isFromPlace[turns];

    for (int i = 0; i < box.height; i++) {
        const int row = flips & U ? box.height - 1 - i : i;
        int from = 0, to = box.width;
        if (shape == HALF && (turns & 1)) {
            if (turns == 1 ? row > box.height / 2 : row < box.height / 2) to = 0;
        } else {
            int place;
            if (shape == DIAGONAL) place = row;
            else if (shape == HALF) place = box.width / 2;
            else if (shape == SMALL_CORNER || shape == NO_SMALL_CORNER) place = row - box.height / 2;
            else place = turns & 1 ? row << 1 : row >> 1;
            if (isFromPlace) from = std::min(std::max(place, 0), box.width);
            else to = std::min(std::max(place + 1, 0), box.width);
        }
        if (flips & M) {
            const int mirrored = box.width - to;
            to = box.width - from;
            from = mirrored;
        }
        const int y = box.y + i;
        client.raster.drawHorizontalLine(box.x + from, y, to - from, color);
        if (!fillsRest) continue;
        client.raster.drawHorizontalLine(box.x, y, from, rest);
        client.raster.drawHorizontalLine(box.x + to, y, box.width - to, rest);
    }
}

void WorldMapDrawing::drawWall(Client& client, const Box& box, int wall) {
    const int left = box.x, top = box.y, right = box.x + box.width - 1, bottom = box.y + box.height - 1;
    // Doors are the same as the walls four before them.
    const bool isDoor = (wall >= 5 && wall <= 8) || (wall >= 13 && wall <= 16) || (wall >= 21 && wall <= 24) || wall == 27 || wall == 28;
    const int color = isDoor ? 0xCC0000 : 0xCCCCCC;
    const auto across = [&](int y) { client.raster.drawHorizontalLine(left, y, box.width, color); };
    const auto down = [&](int x, int lineColor) { client.raster.drawVerticalLine(x, top, box.height, lineColor); };
    const auto dot = [&](int x, int y) { client.raster.drawHorizontalLine(x, y, 1, color); };
    switch (isDoor ? wall - 4 : wall) {
    case 1: down(left, color); break;
    case 2: across(top); break;
    case 3: down(right, color); break;
    case 4: across(bottom); break;
    case 9: down(left, 0xFFFFFF); across(top); break;
    case 10: down(right, 0xFFFFFF); across(top); break;
    case 11: down(right, 0xFFFFFF); across(bottom); break;
    case 12: down(left, 0xFFFFFF); across(bottom); break;
    case 17: dot(left, top); break;
    case 18: dot(right, top); break;
    case 19: dot(right, bottom); break;
    case 20: dot(left, bottom); break;
    case 25: for (int i = 0; i < box.height; i++) dot(left + i, bottom - i); break;
    case 26: for (int i = 0; i < box.height; i++) dot(left + i, top + i); break;
    default: break;
    }
}

void WorldMapDrawing::drawScenery(Client& client, const Box& box, int scenery) {
    if ((scenery & 0x3FFF) == 0) return;
    const int turns = (scenery >> 14) & 3;
    const Ref<MsiType> type = client.msiTypes.get((scenery & 0x3FFF) - 1);
    const Ref<SoftwareIndexedSprite> sprite = type->getSprite(client, turns);
    if (sprite == nullptr) return;
    int width = box.width * sprite->width / 4, height = box.height * sprite->height / 4;
    if (type->stretchToTile) {
        int across = (scenery >> 16) & 0xF, down = (scenery >> 20) & 0xF;
        if (turns & 1) std::swap(across, down);
        width = box.width * across;
        height = box.height * down;
    }
    if (width == 0 || height == 0) return;
    const int y = box.y + box.height - height;
    if (type->tintColor == 0) sprite->renderScaled(client, box.x, y, width, height);
    else sprite->renderScaledTinted(client, box.x, y, width, height, type->tintColor);
}

void WorldMapDrawing::drawIcons(int highlighted, int strength) const {
    const int marginX = divide(15 << 16, scaleX_), marginY = divide(15 << 16, scaleY_);  // of 15 pixels
    std::vector<Box> lit;
    forTiles(Area{tiles_.left - marginX, tiles_.top - marginY, tiles_.right + marginX, tiles_.bottom + marginY}, [&](const WorldMapTiles::Chunk& chunk, int tile, const Box& box) {
        const int icon = chunk.icons.at(tile) - 1;
        if (icon == -1 || client_.maps.isIconHidden(icon)) return;
        if (icon == highlighted) lit.push_back(box);
        else client_.maps.icons[icon]->render(client_, box.x - 7, box.y - 7);
    });
    for (const Box& box : lit) {
        for (int radius = 15; radius >= 9; radius -= 2) SoftwareRaster::fillCircleAlpha(client_, box.x, box.y, radius, 0xFFFF00, strength);
        client_.maps.icons[highlighted]->render(client_, box.x - 7, box.y - 7);
    }
}

void WorldMapDrawing::drawLabels(const std::vector<MapLabel>& labels, const WorldMapFonts& fonts, float zoom) const {
    for (const MapLabel& label : labels) {
        const WorldMapFont* const font = label.isOnWorldMap() ? fonts.find(label.size(), zoom) : nullptr;
        if (font == nullptr) continue;
        const int mapX = label.x - map_.originX, mapY = map_.originY + map_.length - label.y - 1;
        const int x = screen_.left + divide((screen_.right - screen_.left) * (mapX - tiles_.left), tiles_.right - tiles_.left);
        int y = screen_.top + divide((screen_.bottom - screen_.top) * (mapY - tiles_.top), tiles_.bottom - tiles_.top);
        const int color = label.color != -1 ? label.color : label.size() == 2 ? 0xFFAA00 : 0xFFFFFF;

        const std::vector<Text> lines = client_.fonts.p11Full->splitParagraph(label.name, Font::NO_LIMIT);
        const int count = (int)lines.size();
        y -= font->lineHeight() * (count - 1) / 2;
        y += font->ascent() / 2;
        for (int i = 0; i < count; i++) {
            const bool isLast = i == count - 1;
            font->drawCentered(client_, isLast ? lines[i] : lines[i].substring(0, lines[i].length() - 4), x, y, color);  // without its <br>
            y += font->lineHeight();
        }
    }
}

} // namespace rt4
