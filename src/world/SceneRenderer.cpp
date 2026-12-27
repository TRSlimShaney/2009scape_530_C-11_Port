#include "world/SceneRenderer.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <vector>

#include "core/Array.h"
#include "core/Errors.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/ColorUtils.h"
#include "core/IntUtils.h"
#include "core/MathUtils.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "graphics/GlModelArrays.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "platform/OpenGL.h"
#include "world/TilePick.h"
#include "world/Lights.h"
#include "world/Occlusion.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/Tile.h"

namespace rt4 {


namespace {

const int SIZE = SceneGraph::SIZE;
const int STEP_LEVEL = SIZE * SIZE, STEP_X = SIZE;  // in arrays with all the tiles of the map
const int NEAREST = 50;  // what is closer to the camera isn't drawn

SceneRenderer::Camera s_camera;
int s_cameraX, s_cameraY;  // its tile
int s_sinPitch, s_cosPitch, s_sinYaw, s_cosYaw;

// Around the camera: SceneGraph::visibility tiles on every side
std::vector<uint8_t> s_inView;
int s_viewSize;

uint8_t& inView(int x, int y) { return s_inView[(x + theClient().scene.visibility - s_cameraX) * s_viewSize + y + theClient().scene.visibility - s_cameraY]; }

int s_drawing = 0;  // counts them
bool s_underwater;
int s_pendingCount;  // of tiles

// A wall across a corner stands between the scenery of its tile. While it has yet to be drawn, this has the
// sides it touches, else 0.
uint8_t s_cornerSides[4 * SIZE * SIZE];

uint8_t& cornerSidesOf(const Tile& tile) { return s_cornerSides[SceneRenderer::indexOf(tile.drawLevel, tile.x, tile.y)]; }

// Tiles that are to be looked at again. One that is added twice is only there once, at the end.
class TileQueue {
public:
    void clear() {
        tiles_.clear();
        next_ = 0;
    }
    void add(Tile* tile) {
        tiles_.push_back(tile);
        places_[SceneRenderer::indexOf(tile->drawLevel, tile->x, tile->y)] = tiles_.size();
    }
    Tile* removeFirst() {
        while (next_ < tiles_.size()) {
            Tile* const tile = tiles_[next_++];
            if (places_[SceneRenderer::indexOf(tile->drawLevel, tile->x, tile->y)] == next_) return tile;
        }
        return nullptr;
    }

private:
    std::vector<Tile*> tiles_;
    size_t next_ = 0;
    size_t places_[4 * SIZE * SIZE] = {};  // plus 1, of the last time each was added
} s_queue;

// What is behind a tile and what is before it depends on where the camera is: the first number of these
// is 0 if that is east of the tile, 1 on its column and 2 west of it, plus 3 on its row and 6 north of it.
const uint8_t EARLY_SIDES[] = {19, 55, 38, 155, 255, 110, 137, 205, 76};  // of walls behind the scenery
const uint8_t LATE_SIDES[] = {76, 8, 137, 4, 0, 1, 38, 2, 19};            // and of those before it
const uint8_t SPLIT_CORNERS[] = {160, 192, 80, 96, 0, 144, 80, 48, 160};  // of walls in between
// The sides of the scenery behind a wall across a corner, for each corner
const uint8_t SIDES_BEHIND[4][9] = {
    {0, 0, 2, 0, 0, 2, 1, 1, 0}, {2, 0, 0, 2, 0, 0, 0, 4, 4}, {0, 4, 4, 8, 0, 0, 8, 0, 0}, {1, 1, 0, 0, 0, 8, 0, 0, 8}};
const uint8_t CORNER_SIDES[] = {WEST | NORTH, NORTH | EAST, EAST | SOUTH, WEST | SOUTH};

int relationTo(const Tile& tile) {
    return (s_cameraX == tile.x ? 1 : s_cameraX < tile.x ? 2 : 0) + (s_cameraY == tile.y ? 3 : s_cameraY > tile.y ? 6 : 0);
}

int cornerOf(int side) { return side == NORTH_WEST ? 0 : side == NORTH_EAST ? 1 : side == SOUTH_EAST ? 2 : 3; }

// Whether any of a corner of a tile, from the lowest ground to well above the highest, is on the screen
bool isColumnInView(int x, int y, int viewDistance) {
    const Wrapping dx = x * 128 - s_camera.x, dy = y * 128 - s_camera.y;
    const LevelGrids<int>& lowest = theClient().scene.hasUnderwater() ? theClient().scene.underwater.heights : theClient().scene.surface.heights;
    const Wrapping heights[] = {theClient().scene.surface.heights.at(3, x, y) - s_camera.height - 1000, lowest.at(0, x, y) + 128 - s_camera.height};
    const Wrapping across = (dy * s_sinYaw + dx * s_cosYaw) >> 16, ahead = (dy * s_cosYaw - dx * s_sinYaw) >> 16;
    int distance[2], screenX[2], screenY[2];
    for (int i = 0; i < 2; i++) {
        distance[i] = std::max<int>((heights[i] * s_sinPitch + ahead * s_cosPitch) >> 16, 1);
        screenX[i] = divide(across << 9, distance[i]);
        screenY[i] = divide(((heights[i] * s_cosPitch - ahead * s_sinPitch) >> 16) << 9, distance[i]);
    }
    const auto areOutside = [](const int* values, int min, int max) { return std::max(values[0], values[1]) < min || std::min(values[0], values[1]) > max; };
    const int margin = theClient().rasteriser.screenMargin;
    return !areOutside(distance, NEAREST, viewDistance) && !areOutside(screenX, theClient().rasteriser.screenLowerX - margin, theClient().rasteriser.screenUpperX + margin) &&
           !areOutside(screenY, theClient().rasteriser.screenLowerY - margin, theClient().rasteriser.screenUpperY + margin);
}

void findTilesInView() {
    const int visibility = theClient().scene.visibility, size = visibility * 2 + 1;
    const int viewDistance = theClient().gl.enabled ? (int16_t)GlobalConfig::VIEW_DISTANCE : 3500;
    std::vector<uint8_t> corners((size + 1) * (size + 1));
    for (int i = 0; i <= size; i++) {
        for (int j = 0; j <= size; j++) {
            const int x = s_cameraX + i - visibility, y = s_cameraY + j - visibility;
            corners[i * (size + 1) + j] = x >= 0 && y >= 0 && x < SIZE && y < SIZE && isColumnInView(x, y, viewDistance);
        }
    }
    s_viewSize = size;
    s_inView.resize(size * size);
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            const uint8_t* const corner = &corners[i * (size + 1) + j];
            s_inView[i * size + j] = corner[0] || corner[1] || corner[size + 1] || corner[size + 2];
        }
    }
}

// The water above the things that are drawn now
int s_waterColor, s_waterDepth;
int s_skippedWater;
bool s_hasSkippedWater = false;

void setWaterColor(int color) {
    if (color == s_waterColor) return;
    s_waterColor = color;
    Materials::setWaterColor(color);
    float fog[4];
    Materials::getWaterFogColor(fog);
    theClient().atmosphere.setFogColor(fog);
}

void setWaterDepth(int water) {
    const int depth = ushr(water, 24) << 3;
    if (depth == s_waterDepth) return;
    s_waterDepth = depth;
    Materials::setWaterDepth(depth);
}

bool hasEntities(const Tile& tile) {
    return tile.sceneryLen > 0 || tile.wall != nullptr || tile.wallDecor != nullptr || tile.groundDecor != nullptr || tile.objStack != nullptr || tile.underBridge != nullptr;
}

// Most tiles have nothing under water to draw. Not setting up the water for those halves the OpenGL calls
// of a frame; what the last one has is set at the end, for what is drawn above it.
void setWater(const Tile& tile) {
    const int water = theClient().scene.tileWaterData.at(tile.x, tile.y);
    s_hasSkippedWater = !hasEntities(tile);
    if (s_hasSkippedWater) {
        s_skippedWater = water;
        return;
    }
    setWaterColor(water & 0xFFFFFF);
    setWaterDepth(water);
    const Grid<int>& surface = theClient().scene.surface.heights[0];
    const int height = (surface.at(tile.x, tile.y) + surface.at(tile.x + 1, tile.y) + surface.at(tile.x, tile.y + 1) + surface.at(tile.x + 1, tile.y + 1)) >> 2;
    Materials::set(Materials::UNDERWATER, -height);
}

float depthLayerOf(int level) { return 201.5f - (float)(level + 1) * 50.0f; }

// Of what is drawn next. OpenGL is only told when something is: on most tiles nothing is.
float s_depthLayer;

void setDepthLayer(float layer) { s_depthLayer = layer; }

void applyDepthLayer() {
    if (theClient().gl.enabled) theClient().gl.setDepthLayer(s_depthLayer);
}

void lightFrom(int level, int x, int y) {
    if (theClient().gl.enabled) theClient().lights.shineOn(level, x, y);
}

// A wall before the scenery is lit from the next tile.
void lightWall(const Tile& tile, int side) {
    const bool isWest = side == WEST || side == NORTH_WEST || side == SOUTH_WEST, isEast = side == EAST || side == NORTH_EAST || side == SOUTH_EAST;
    const bool isSouth = side == SOUTH || side == SOUTH_WEST || side == SOUTH_EAST, isNorth = side == NORTH || side == NORTH_WEST || side == NORTH_EAST;
    const int x = tile.x + isEast - isWest, y = tile.y + isNorth - isSouth;
    if (x >= 0 && y >= 0 && x < SIZE && y < SIZE) lightFrom(tile.level, x, y);
}

template <typename Thing>
void drawEntity(const Tile& tile, const Thing& thing, const Ref<Entity>& entity, int angle = 0, int offsetX = 0, int offsetY = 0, int above = 0) {
    applyDepthLayer();
    entity->render(angle, s_sinPitch, s_cosPitch, s_sinYaw, s_cosYaw, thing.xFine + offsetX - s_camera.x, thing.zFine - above - s_camera.height,
                   thing.yFine + offsetY - s_camera.y, thing.key, tile.drawLevel);
}

// A corner of the ground, seen from the camera
struct Seen {
    int x, y;  // on the screen
    Rasteriser::Place place;
};

// Whether the point the user clicked is in a triangle
bool isClicked(const Seen& a, const Seen& b, const Seen& c) {
    if (!theClient().tilePick.isPending) return false;
    const int x = theClient().tilePick.x + theClient().rasteriser.centerX, y = theClient().tilePick.y + theClient().rasteriser.centerY;
    if (y < std::min({a.y, b.y, c.y}) || y > std::max({a.y, b.y, c.y}) || x < std::min({a.x, b.x, c.x}) || x > std::max({a.x, b.x, c.x})) return false;
    const auto side = [&](const Seen& from, const Seen& to) { return Wrapping(y - from.y) * (to.x - from.x) - Wrapping(x - from.x) * (to.y - from.y); };
    const Wrapping ab = side(a, b), bc = side(b, c), ca = side(c, a);
    return ab * bc > 0 && bc * ca > 0;
}

// In HD, and where it is hidden, this only looks for the click: GlTile draws the ground.
void drawGround(const GroundTile& ground, int x, int y, bool isHidden) {
    const bool isDrawn = !theClient().gl.enabled && !isHidden;
    if (!isDrawn && !theClient().tilePick.isPending) return;
    Seen seen[6];
    for (int i = 0; i < ground.vertexCount; i++) {
        const GroundTile::Vertex& vertex = ground.vertices[i];
        const Wrapping dx = vertex.x - s_camera.x, dy = vertex.y - s_camera.y, down = vertex.height - s_camera.height;
        const Wrapping across = (dy * s_sinYaw + dx * s_cosYaw) >> 16, ahead = (dy * s_cosYaw - dx * s_sinYaw) >> 16;
        const int distance = (down * s_sinPitch + ahead * s_cosPitch) >> 16;
        if (distance < NEAREST) return;
        const int below = (down * s_cosPitch - ahead * s_sinPitch) >> 16;
        seen[i] = {theClient().rasteriser.centerX + divide(across << 9, distance), theClient().rasteriser.centerY + divide(below << 9, distance), {across, below, distance}};
    }
    theClient().rasteriser.alpha = 0;
    for (int i = 0; i < ground.triangleCount; i++) {
        const GroundTile::Triangle& triangle = ground.triangles[i];
        const Seen &a = seen[triangle.vertex[0]], &b = seen[triangle.vertex[1]], &c = seen[triangle.vertex[2]];
        if (Wrapping(a.x - b.x) * (c.y - b.y) - Wrapping(a.y - b.y) * (c.x - b.x) <= 0) continue;  // seen from below
        if (isClicked(a, b, c)) {
            theClient().tilePick.found(x, y);
        }
        if (!isDrawn) continue;
        int color[3] = {triangle.color[0], triangle.color[1], triangle.color[2]};
        if (triangle.texture == -1) {
            if (color[0] == colors::NO_COLOR) continue;
        } else if (theClient().preferences.manyGroundTextures) {
            const Seen &p = ground.flat ? seen[0] : a, &m = ground.flat ? seen[1] : b, &n = ground.flat ? seen[3] : c;
            theClient().rasteriser.fillGroundTexture({a.x, a.y, color[0]}, {b.x, b.y, color[1]}, {c.x, c.y, color[2]}, p.place, m.place, n.place, triangle.texture);
            continue;
        } else {
            const int average = theClient().rasteriser.textures->info(triangle.texture).averageColor;
            for (int& corner : color) corner = colors::shade(average, corner);
        }
        theClient().rasteriser.fillGouraudTriangle({a.x, a.y, color[0]}, {b.x, b.y, color[1]}, {c.x, c.y, color[2]});
    }
}

// On a bridge, what is below it is drawn first.
void drawUnderBridge(const Tile& tile) {
    const Tile& below = *tile.underBridge;
    setDepthLayer(depthLayerOf(below.level));
    if (below.ground != nullptr) drawGround(*below.ground, tile.x, tile.y, Occlusion::isGroundHidden(0, tile.x, tile.y));
    if (const Wall* const wall = below.wall.get()) {
        if ((wall->primaryFlags & tile.lateSides) == 0) lightFrom(tile.drawLevel, tile.x, tile.y);
        else lightWall(tile, wall->primaryFlags);
        drawEntity(tile, *wall, wall->primary);
    }
    for (int i = 0; i < below.sceneryLen; i++) {
        lightFrom(tile.drawLevel, tile.x, tile.y);
        drawEntity(tile, *below.scenery[i], below.scenery[i]->entity, below.scenery[i]->orientation);
    }
}

void drawGroundDecor(const Tile& tile, bool isInteractive, float depthLayer) {
    const GroundDecor* const decor = tile.groundDecor.get();
    if (decor == nullptr || ((decor->key >> 31 & 1) != 0) != isInteractive) return;
    if (decor->flat) setDepthLayer(depthLayer + 50.0f - 1.5f);
    lightFrom(tile.drawLevel, tile.x, tile.y);
    drawEntity(tile, *decor, decor->entity);
    if (decor->flat) setDepthLayer(depthLayer);
}

// isLate: after the scenery of the tile. sides: on which it is drawn now
void drawWallDecor(const Tile& tile, int sides, bool isLate) {
    const WallDecor& decor = *tile.wallDecor;
    bool isFront = true;
    if ((decor.flags & sides) == 0) {
        if (decor.flags != WallDecor::DIAGONAL) return;
        const int dx = decor.xFine - s_camera.x, dy = decor.yFine - s_camera.y, rotation = decor.rotation;
        const int turnedX = rotation == 1 || rotation == 2 ? -dx : dx, turnedY = rotation == 2 || rotation == 3 ? -dy : dy;
        isFront = (turnedY < turnedX) != isLate;
        if (!isFront && decor.secondary == nullptr) return;
    }
    lightFrom(tile.drawLevel, tile.x, tile.y);
    if (isFront) drawEntity(tile, decor, decor.primary, 0, decor.xOffset, decor.yOffset);
    else drawEntity(tile, decor, decor.secondary);
}

void drawItems(const Tile& tile) {
    const ObjStackEntity& items = *tile.objStack;
    lightFrom(tile.drawLevel, tile.x, tile.y);
    for (const Ref<Entity>* item : {&items.secondary, &items.tertiary, &items.primary}) {
        if (*item != nullptr) drawEntity(tile, items, *item, 0, 0, 0, items.heightOffset);
    }
}

void drawWallsAtTheBack(Tile& tile, int relation) {
    const Wall& wall = *tile.wall;
    uint8_t& cornerSides = cornerSidesOf(tile);
    cornerSides = 0;
    if ((wall.primaryFlags & SPLIT_CORNERS[relation]) != 0) {
        const int corner = cornerOf(wall.primaryFlags);
        cornerSides = CORNER_SIDES[corner];
        tile.sidesBehind = SIDES_BEHIND[corner][relation];
        tile.sidesBefore = cornerSides - tile.sidesBehind;
    }
    const auto drawIfSeen = [&](int side, const Ref<Entity>& entity) {
        if ((side & EARLY_SIDES[relation]) == 0 || Occlusion::isWallHidden(tile.level, tile.x, tile.y, side)) return;
        lightFrom(tile.drawLevel, tile.x, tile.y);
        drawEntity(tile, wall, entity);
    };
    drawIfSeen(wall.primaryFlags, wall.primary);
    drawIfSeen(wall.secondaryFlags, wall.secondary);
}

// The ground, and what is behind the scenery
void drawFirstPart(Tile& tile, float depthLayer) {
    if (tile.underBridge != nullptr) {
        drawUnderBridge(tile);
        setDepthLayer(depthLayer);
    }
    bool isGroundSeen = false;
    if (tile.ground != nullptr) {
        const GroundTile& ground = *tile.ground;
        isGroundSeen = !Occlusion::isGroundHidden(tile.level, tile.x, tile.y);
        const bool isEmpty = ground.shape == GroundTile::PLAIN && ground.triangles[0].color[0] == colors::NO_COLOR;
        // Ground without a color is only there to click on, and not on a higher level than that of the click.
        if (!isGroundSeen || !isEmpty || (theClient().tilePick.isPending && tile.drawLevel <= theClient().tilePick.plane)) drawGround(ground, tile.x, tile.y, !isGroundSeen);
    }
    if (isGroundSeen) drawGroundDecor(tile, true, depthLayer);

    int earlySides = 0;
    if (tile.wall != nullptr || tile.wallDecor != nullptr) {
        const int relation = relationTo(tile);
        earlySides = EARLY_SIDES[relation];
        tile.lateSides = LATE_SIDES[relation];
        if (tile.wall != nullptr) drawWallsAtTheBack(tile, relation);
    }
    if (tile.wallDecor != nullptr && !Occlusion::isHiddenAbove(tile.level, tile.x, tile.y, tile.wallDecor->primary->getMinY())) {
        setDepthLayer(depthLayer - 0.5f);
        drawWallDecor(tile, earlySides, false);
        setDepthLayer(depthLayer);
    }
    if (isGroundSeen) {
        drawGroundDecor(tile, false, depthLayer);
        if (tile.objStack != nullptr && tile.objStack->heightOffset == 0) drawItems(tile);
    }
}

// A wall across a corner is lit from the side the camera sees.
void lightCornerWall(const Tile& tile, const Wall& wall) {
    if (!theClient().gl.enabled) return;
    int x = tile.x, y = tile.y;
    if ((wall.key >> 14 & 63) == 1) {
        const int rotation = (int)(wall.key >> 20 & 3);
        const int stepX = rotation == 1 || rotation == 2 ? 1 : -1, stepY = rotation < 2 ? 1 : -1;
        const int dx = wall.xFine - s_camera.x + stepX * 64, dy = wall.yFine - s_camera.y + stepY * 64;
        const int nextX = x + stepX, nextY = y + stepY;
        if (dy * stepY < -dx * stepX && nextX >= 0 && nextY >= 0 && nextX < SIZE && nextY < SIZE) {
            x = nextX;
            y = nextY;
        }
    }
    lightFrom(tile.drawLevel, x, y);
}

// Draws the wall across a corner once the scenery behind it is there.
void drawCornerWall(const Tile& tile) {
    uint8_t& cornerSides = cornerSidesOf(tile);
    for (int i = 0; i < tile.sceneryLen; i++) {
        if (tile.scenery[i]->drawCycle != s_drawing && (tile.scenerySides[i] & cornerSides) == tile.sidesBehind) return;
    }
    const Wall& wall = *tile.wall;
    if (!Occlusion::isWallHidden(tile.level, tile.x, tile.y, wall.primaryFlags)) {
        lightCornerWall(tile, wall);
        drawEntity(tile, wall, wall.primary);
    }
    cornerSides = 0;
}

void lightScenery(const Tile& tile, const Scenery& scenery) {
    if (!theClient().gl.enabled) return;
    const int level = tile.drawLevel, x = tile.x, y = tile.y;
    if ((scenery.key >> 14 & 63) != 9) {
        theClient().lights.shineOn(level, scenery.xMin, scenery.yMin, scenery.xMax, scenery.yMax);
        return;
    }
    // A diagonal wall: not by lights that are only behind it
    lightFrom(level, x, y);
    const int dx = scenery.xFine - s_camera.x, dy = scenery.yFine - s_camera.y;
    const bool isTurned = (scenery.key >> 20 & 1) != 0;
    const int nextY = dy > (isTurned ? -dx : dx) ? y - 1 : y + 1;
    const int nextX = (nextY < y) == isTurned ? x - 1 : x + 1;
    theClient().lights.keepThoseAt(level, x, nextY, nextX, y);
}

// Whether something behind it has yet to be drawn. Throws for a tile that isn't there, which the end of a
// bridge can have.
bool mustWait(const Tile& tile, const Scenery& scenery) {
    const Grid<Owned<Tile>>& tiles = theClient().scene.tiles()[tile.drawLevel];
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            if (tiles.at(x, y) == nullptr) throw NullError();
            const int part = SceneRenderer::indexOf(tile.drawLevel, x, y);
            if (theClient().sceneRenderer.isUntouched(part)) return true;
            if (s_cornerSides[part] == 0) continue;
            const int sides = (x > scenery.xMin ? WEST : 0) | (x < scenery.xMax ? EAST : 0) | (y > scenery.yMin ? SOUTH : 0) | (y < scenery.yMax ? NORTH : 0);
            if ((sides & s_cornerSides[part]) == tile.sidesBefore) return true;
        }
    }
    return false;
}

void drawScenery(const Tile& tile, Scenery& scenery) {
    scenery.drawCycle = s_drawing;
    if (!Occlusion::isAreaHidden(tile.level, scenery.xMin, scenery.xMax, scenery.yMin, scenery.yMax, scenery.entity->getMinY())) {
        lightScenery(tile, scenery);
        drawEntity(tile, scenery, scenery.entity, scenery.orientation);
    }
    // The other tiles may have waited for it.
    const Grid<Owned<Tile>>& tiles = theClient().scene.tiles()[tile.drawLevel];
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            Tile* const part = tiles.at(x, y).get();
            const int index = SceneRenderer::indexOf(tile.drawLevel, x, y);
            if (s_cornerSides[index] != 0 || (part != &tile && theClient().sceneRenderer.isPending(index))) s_queue.add(part);
        }
    }
}

// Draws the scenery that needn't wait, the farthest first.
void drawReadyScenery(Tile& tile) {
    struct Ready {
        Scenery* scenery;
        int tiles;     // how far it is
        int distance;  // the same in fine units, squared
    } ready[Tile::MAX_SCENERY];
    int count = 0;
    tile.sceneryPending = false;
    for (int i = 0; i < tile.sceneryLen; i++) {
        Scenery& scenery = *tile.scenery[i];
        if (scenery.drawCycle == s_drawing) continue;
        if (mustWait(tile, scenery)) {
            tile.sceneryPending = true;
            continue;
        }
        const int dx = scenery.xFine - s_camera.x, dy = scenery.yFine - s_camera.y;
        ready[count++] = {&scenery, std::max(s_cameraX - scenery.xMin, scenery.xMax - s_cameraX) + std::max(s_cameraY - scenery.yMin, scenery.yMax - s_cameraY), dx * dx + dy * dy};
    }
    std::stable_sort(ready, ready + count, [](const Ready& a, const Ready& b) { return a.tiles != b.tiles ? a.tiles > b.tiles : a.distance > b.distance; });
    for (int i = 0; i < count; i++) drawScenery(tile, *ready[i].scenery);
}

// What is before the scenery
void drawLastPart(const Tile& tile) {
    if (tile.objStack != nullptr && tile.objStack->heightOffset != 0) drawItems(tile);
    if (tile.lateSides == 0) return;
    if (tile.wallDecor != nullptr && !Occlusion::isHiddenAbove(tile.level, tile.x, tile.y, tile.wallDecor->primary->getMinY())) drawWallDecor(tile, tile.lateSides, true);
    if (tile.wall == nullptr) return;
    const Wall& wall = *tile.wall;
    const auto drawIfSeen = [&](int side, const Ref<Entity>& entity) {
        if ((side & tile.lateSides) == 0 || Occlusion::isWallHidden(tile.level, tile.x, tile.y, side)) return;
        lightWall(tile, side);
        drawEntity(tile, wall, entity);
    };
    drawIfSeen(wall.secondaryFlags, wall.secondary);
    drawIfSeen(wall.primaryFlags, wall.primary);
}

// The tile next to one
struct Neighbor {
    int dx, dy;
    Side side;

    int step() const { return dx * STEP_X + dy; }
    // Whether it is away from the camera, or on the same row or column, and may be drawn
    bool isBehind(const Tile& tile) const {
        if (dx < 0) return tile.x <= s_cameraX && tile.x > theClient().sceneRenderer.fromX;
        if (dx > 0) return tile.x >= s_cameraX && tile.x < theClient().sceneRenderer.toX - 1;
        if (dy < 0) return tile.y <= s_cameraY && tile.y > theClient().sceneRenderer.fromY;
        return tile.y >= s_cameraY && tile.y < theClient().sceneRenderer.toY - 1;
    }
    bool isBefore(const Tile& tile) const {
        return dx > 0 ? tile.x < s_cameraX : dx < 0 ? tile.x > s_cameraX : dy > 0 ? tile.y < s_cameraY : tile.y > s_cameraY;
    }
};
const Neighbor NEIGHBORS[] = {{-1, 0, WEST}, {1, 0, EAST}, {0, -1, SOUTH}, {0, 1, NORTH}};

void queueIfPending(int level, int x, int y) {
    if (theClient().sceneRenderer.isPending(SceneRenderer::indexOf(level, x, y))) s_queue.add(theClient().scene.tiles().at(level, x, y).get());
}

// Whether everything behind and below a tile is there, but for scenery it has a part of
bool canStart(const Tile& tile, int index) {
    if (tile.drawLevel > 0 && theClient().sceneRenderer.isPending(index - STEP_LEVEL)) return false;
    for (const Neighbor& neighbor : NEIGHBORS) {
        if (!neighbor.isBehind(tile)) continue;
        const int next = index + neighbor.step();
        if (theClient().sceneRenderer.isPending(next) && (theClient().sceneRenderer.isUntouched(next) || (tile.allScenerySides & neighbor.side) == 0)) return false;
    }
    return true;
}

bool canFinish(const Tile& tile, int index) {
    if (!theClient().sceneRenderer.isPending(index) || s_cornerSides[index] != 0) return false;
    for (const Neighbor& neighbor : NEIGHBORS) {
        if (neighbor.isBehind(tile) && theClient().sceneRenderer.isPending(index + neighbor.step())) return false;
    }
    return true;
}

} // namespace

// Draws a tile as far as it can be, and then those that waited for it. isForced: even if there are tiles
// behind it that aren't there yet, for scenery that is before and behind each other.
void SceneRenderer::drawTile(Tile* first, bool isForced) {
    // In the order they are looked for in the original: it shows where things are see-through.
    static const Neighbor FROM_FIRST[] = {{1, 0, EAST}, {0, 1, NORTH}, {-1, 0, WEST}, {0, -1, SOUTH}};
    s_queue.clear();
    s_queue.add(first);
    while (Tile* const next = s_queue.removeFirst()) {
        Tile& tile = *next;
        const int index = indexOf(tile.drawLevel, tile.x, tile.y);
        if (!isPending(index)) continue;
        float depthLayer = 0.0f;
        if (theClient().gl.enabled) {
            if (s_underwater) setWater(tile);
            depthLayer = s_underwater ? 201.5f : depthLayerOf(tile.level);
            setDepthLayer(depthLayer);
        }
        if (isUntouched(index)) {
            if (!isForced && !canStart(tile, index)) continue;
            isForced = false;
            s_states[index] = PENDING;
            tile.sceneryPending = tile.sceneryLen > 0;
            drawFirstPart(tile, depthLayer);
            for (const Neighbor& neighbor : FROM_FIRST) {
                if ((tile.allScenerySides & neighbor.side) != 0 && neighbor.isBefore(tile)) queueIfPending(tile.drawLevel, tile.x + neighbor.dx, tile.y + neighbor.dy);
            }
        }
        if (s_cornerSides[index] != 0) drawCornerWall(tile);
        if (tile.sceneryPending) {
            try {
                drawReadyScenery(tile);
            } catch (const CannotDraw&) {
                tile.sceneryPending = false;
            } catch (const Error&) {
                tile.sceneryPending = false;  // the rest of the map is drawn without it
            }
            if (tile.sceneryPending) continue;
        }
        if (!canFinish(tile, index)) continue;
        s_states[index] = 0;
        s_pendingCount--;
        drawLastPart(tile);
        if (tile.drawLevel < theClient().scene.levels() - 1) queueIfPending(tile.drawLevel + 1, tile.x, tile.y);
        for (const Neighbor& neighbor : FROM_FIRST) {
            if (neighbor.isBefore(tile)) queueIfPending(tile.drawLevel, tile.x + neighbor.dx, tile.y + neighbor.dy);
        }
    }
}

// All tiles, from the farthest to the one the camera is on. False if every tile was done before the end.
bool SceneRenderer::drawTiles(bool isForced) {
    const int visibility = theClient().scene.visibility;
    for (int level = theClient().scene.startLevel; level < theClient().scene.levels(); level++) {
        const Grid<Owned<Tile>>& tiles = theClient().scene.tiles()[level];
        const auto drawAt = [&](int x, int y) {
            if (x < fromX || x >= toX || y < fromY || y >= toY) return;
            if (isUntouched(indexOf(level, x, y))) drawTile(tiles.at(x, y).get(), isForced);
        };
        for (int dx = visibility; dx >= 0; dx--) {
            if (s_cameraX - dx < fromX && s_cameraX + dx >= toX) continue;
            for (int dy = visibility; dy >= 0; dy--) {
                drawAt(s_cameraX - dx, s_cameraY - dy);
                drawAt(s_cameraX - dx, s_cameraY + dy);
                drawAt(s_cameraX + dx, s_cameraY - dy);
                drawAt(s_cameraX + dx, s_cameraY + dy);
                if (s_pendingCount == 0) return false;
            }
        }
    }
    return true;
}

namespace {

// Lets the things on a tile move that isn't drawn.
void updateEntities(const Tile& tile, int level) {
    const auto update = [&](const Ref<Entity>& entity, int angle, int xFine, int yFine, int zFine) {
        if (entity != nullptr) entity->updateModel(angle, level, zFine, xFine, yFine);
    };
    if (const Wall* const wall = tile.wall.get()) {
        update(wall->primary, 0, wall->xFine, wall->yFine, wall->zFine);
        update(wall->secondary, 0, wall->xFine, wall->yFine, wall->zFine);
    }
    if (const WallDecor* const decor = tile.wallDecor.get()) {
        update(decor->primary, decor->rotation, decor->xFine, decor->yFine, decor->zFine);
        update(decor->secondary, decor->rotation, decor->xFine, decor->yFine, decor->zFine);
    }
    if (const GroundDecor* const decor = tile.groundDecor.get()) update(decor->entity, 0, decor->xFine, decor->yFine, decor->zFine);
    for (int i = 0; i < tile.sceneryLen; i++) {
        const Scenery& scenery = *tile.scenery[i];
        update(scenery.entity, scenery.orientation, scenery.xFine, scenery.yFine, scenery.zFine);
    }
}

} // namespace

void SceneRenderer::prepareTiles(int playerX, int playerY) {
    s_pendingCount = 0;
    std::fill(std::begin(s_states), std::end(s_states), 0);
    std::fill(std::begin(s_cornerSides), std::end(s_cornerSides), 0);
    for (int level = theClient().scene.startLevel; level < theClient().scene.levels(); level++) {
        const Grid<Owned<Tile>>& tiles = theClient().scene.tiles()[level];
        for (int x = fromX; x < toX; x++) {
            for (int y = fromY; y < toY; y++) {
                const Tile* const tile = tiles.at(x, y).get();
                if (tile == nullptr) continue;
                if (inView(x, y) && (s_underwater || !theClient().roofs.isLeftOut(level, x, y))) {
                    s_states[indexOf(level, x, y)] = UNTOUCHED | PENDING;
                    s_pendingCount++;
                } else if (std::abs(x - playerX) <= 16 && std::abs(y - playerY) <= 16) {
                    updateEntities(*tile, level);
                }
            }
        }
    }
}

namespace {

void drawBottomMeshes() {
    Materials::darkenSurface();
    Materials::beginBottom();
    s_waterColor = s_waterDepth = -1;
    for (const Owned<GlTile>& mesh : theClient().scene.meshes()[0]) {
        setWaterColor(mesh->underwaterColor);
        mesh->renderTiles(251.5f - (mesh->blend ? 1.0f : 0.5f), false);
    }
    Materials::disableDepthCoordinates();
}

void drawGroundMeshes() {
    for (int level = theClient().scene.startLevel; level < theClient().scene.levels(); level++) {
        for (const Owned<GlTile>& mesh : theClient().scene.meshes()[level]) {
            if (mesh->texture != -1 && theClient().preferences.highWaterDetail && theClient().rasteriser.textures->info(mesh->texture).material == Materials::WATER) {
                Materials::setWaterColor(mesh->underwaterColor);
            }
            mesh->renderTiles(201.5f - (float)level * 50.0f - (mesh->blend ? 1.0f : 0.5f), false);
        }
        if (level == 0 && theClient().preferences.sceneryShadowsType > 0) {
            theClient().gl.setDepthLayer(101.5f);
            ShadowMap::draw();
        }
    }
    theClient().lights.drawOnGround();
}

} // namespace

// The surface, or the ground under water
void SceneRenderer::drawAll(int playerX, int playerY) {
    s_drawing++;
    Occlusion::startDrawing();
    prepareTiles(playerX, playerY);
    if (theClient().gl.enabled) {
        glPushMatrix();
        glTranslatef((float)-s_camera.x, (float)-s_camera.height, (float)-s_camera.y);
        if (s_underwater) drawBottomMeshes();
        else drawGroundMeshes();
        glPopMatrix();
    }
    bool isLeftOver;
    {
        const GlModelArrays::Scope scope;
        isLeftOver = drawTiles(false) && drawTiles(true);
    }
    if (isLeftOver || !s_underwater) theClient().tilePick.stop();
}

bool SceneRenderer::isAnyInView(int minX, int maxX, int minY, int maxY) {
    const int visibility = theClient().scene.visibility;
    minY = std::max(minY, s_cameraY - visibility);
    maxY = std::min(maxY, s_cameraY + visibility);
    for (int x = std::max(minX, s_cameraX - visibility); x <= std::min(maxX, s_cameraX + visibility); x++) {
        for (int y = minY; y <= maxY; y++) {
            if (inView(x, y)) return true;
        }
    }
    return false;
}

void SceneRenderer::draw(const Camera& camera, int playerX, int playerY) {
    s_camera = camera;
    s_camera.x = ints::clamp(camera.x, 0, SIZE * 128 - 1);
    s_camera.y = ints::clamp(camera.y, 0, SIZE * 128 - 1);
    s_cameraX = s_camera.x / 128;
    s_cameraY = s_camera.y / 128;
    s_sinPitch = MathUtils::sin.at(camera.pitch);
    s_cosPitch = MathUtils::cos.at(camera.pitch);
    s_sinYaw = MathUtils::sin.at(camera.yaw);
    s_cosYaw = MathUtils::cos.at(camera.yaw);
    fromX = std::max(s_cameraX - theClient().scene.visibility, 0);
    fromY = std::max(s_cameraY - theClient().scene.visibility, 0);
    toX = std::min(s_cameraX + theClient().scene.visibility, SIZE);
    toY = std::min(s_cameraY + theClient().scene.visibility, SIZE);
    findTilesInView();
    theClient().lights.setCamera(s_camera.x, s_camera.y, s_camera.height);
    Occlusion::setCamera(s_camera.x, s_camera.y, s_camera.height);
    if (theClient().scene.hasUnderwater()) {
        s_underwater = true;
        theClient().scene.setUnderwater(true);
        drawAll(playerX, playerY);
        if (theClient().gl.enabled) {
            Materials::endBottom();
            theClient().atmosphere.resetFogColor();
            if (s_hasSkippedWater) {
                Materials::setWaterColor(s_skippedWater & 0xFFFFFF);
                Materials::setWaterDepth(ushr(s_skippedWater, 24) << 3);
                s_hasSkippedWater = false;
            }
            theClient().lights.turnOff();
        }
        theClient().scene.setUnderwater(false);
    }
    s_underwater = false;
    drawAll(playerX, playerY);
}

} // namespace rt4
