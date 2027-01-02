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
#include "graphics/SceneTaker.h"
#include "graphics/Textures.h"
#include "platform/OpenGL.h"
#include "world/User.h"
#include "world/TilePick.h"
#include "world/Lights.h"
#include "world/Occlusion.h"
#include "world/Roofs.h"
#include "world/NearModels.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/Tile.h"

namespace rt4 {

namespace {

const int SIZE = SceneGraph::SIZE;
const int STEP_LEVEL = SIZE * SIZE, STEP_X = SIZE;  // in arrays with all the tiles of the map
const int NEAREST = 50;  // what is closer to the camera isn't drawn

// Tiles that are to be looked at again. One that is added twice is only there once, at the end.
class TileQueue {
public:
    void clear() {
        while (removeFirst() != nullptr) {}  // if an error ended the last drawing
        tiles_.clear();
        next_ = 0;
    }
    void add(Tile* tile) {
        tiles_.push_back(tile);
        counts_[SceneRenderer::indexOf(tile->drawLevel, tile->x, tile->y)]++;
    }
    Tile* removeFirst() {
        while (next_ < tiles_.size()) {
            Tile* const tile = tiles_[next_++];
            if (--counts_[SceneRenderer::indexOf(tile->drawLevel, tile->x, tile->y)] == 0) return tile;
        }
        return nullptr;
    }

private:
    std::vector<Tile*> tiles_;
    size_t next_ = 0;
    uint8_t counts_[4 * SIZE * SIZE] = {};  // how often each is there; that is a few times at most
};

// The sides of the scenery behind a wall across a corner, for each corner
const uint8_t SIDES_BEHIND[4][9] = {
    {0, 0, 2, 0, 0, 2, 1, 1, 0}, {2, 0, 0, 2, 0, 0, 0, 4, 4}, {0, 4, 4, 8, 0, 0, 8, 0, 0}, {1, 1, 0, 0, 0, 8, 0, 0, 8}};

} // namespace

struct SceneRenderer::Hidden {
    SceneRenderer::Camera camera;
    int cameraX, cameraY;  // its tile
    int sinPitch, cosPitch, sinYaw, cosYaw;
    // Around the camera: SceneGraph::visibility tiles on every side
    std::vector<uint8_t> inView;
    int viewSize;
    int drawing = 0;  // counts them
    bool underwater;
    int pendingCount;  // of tiles
    // A wall across a corner stands between the scenery of its tile. While it has yet to be drawn, this has the
    // sides it touches, else 0.
    uint8_t cornerSides[4 * SIZE * SIZE];
    TileQueue queue;
    // The water above the things that are drawn now
    int waterColor, waterDepth;
    int skippedWater;
    bool hasSkippedWater = false;
    // Of what is drawn next. OpenGL is only told when something is: on most tiles nothing is.
    float depthLayer;
    // Corners of the ground as a SceneTaker wants them. The next tiles mostly have the same.
    struct Corner {
        int x, y, height;
        int drawing = 0;  // which one it is for
        int atX, atY;     // on the picture
        uint8_t beyond;   // which of its sides
        bool isBefore;    // the camera, and far enough
        SceneTaker::GroundCorner taken;
    };
    Corner corners[512];
};

namespace {

typedef SceneRenderer::Hidden Hidden;

uint8_t& inView(Client& client, Hidden& my, int x, int y) { return my.inView[(x + client.scene.visibility - my.cameraX) * my.viewSize + y + client.scene.visibility - my.cameraY]; }

uint8_t& cornerSidesOf(Hidden& my, const Tile& tile) { return my.cornerSides[SceneRenderer::indexOf(tile.drawLevel, tile.x, tile.y)]; }

// What is behind a tile and what is before it depends on where the camera is: the first number of these
// is 0 if that is east of the tile, 1 on its column and 2 west of it, plus 3 on its row and 6 north of it.
const uint8_t EARLY_SIDES[] = {19, 55, 38, 155, 255, 110, 137, 205, 76};  // of walls behind the scenery
const uint8_t LATE_SIDES[] = {76, 8, 137, 4, 0, 1, 38, 2, 19};            // and of those before it
const uint8_t SPLIT_CORNERS[] = {160, 192, 80, 96, 0, 144, 80, 48, 160};  // of walls in between
const uint8_t CORNER_SIDES[] = {WEST | NORTH, NORTH | EAST, EAST | SOUTH, WEST | SOUTH};

int relationTo(Hidden& my, const Tile& tile) {
    return (my.cameraX == tile.x ? 1 : my.cameraX < tile.x ? 2 : 0) + (my.cameraY == tile.y ? 3 : my.cameraY > tile.y ? 6 : 0);
}

int cornerOf(int side) { return side == NORTH_WEST ? 0 : side == NORTH_EAST ? 1 : side == SOUTH_EAST ? 2 : 3; }

// Whether any of a corner of a tile, from the lowest ground to well above the highest, is on the screen
bool isColumnInView(Client& client, Hidden& my, int x, int y, int viewDistance) {
    const Wrapping dx = x * 128 - my.camera.x, dy = y * 128 - my.camera.y;
    const LevelGrids<int>& lowest = client.scene.hasUnderwater() ? client.scene.underwater.heights : client.scene.surface.heights;
    const Wrapping heights[] = {client.scene.surface.heights.at(3, x, y) - my.camera.height - 1000, lowest.at(0, x, y) + 128 - my.camera.height};
    const Wrapping across = (dy * my.sinYaw + dx * my.cosYaw) >> 16, ahead = (dy * my.cosYaw - dx * my.sinYaw) >> 16;
    int distance[2];
    for (int i = 0; i < 2; i++) distance[i] = std::max<int>((heights[i] * my.sinPitch + ahead * my.cosPitch) >> 16, 1);
    if (std::max(distance[0], distance[1]) < NEAREST || std::min(distance[0], distance[1]) > viewDistance) return false;
    // Whether both places / distance are less than min, or both more than max. Without the divisions of the original, which went
    // towards 0: this is done for thousands of corners in each picture.
    const auto areOutside = [&](const int* places, int min, int max) {
        const auto isLess = [&](int i) { return min > 0 ? places[i] < (int64_t)min * distance[i] : places[i] <= (int64_t)(min - 1) * distance[i]; };
        const auto isMore = [&](int i) { return max >= 0 ? places[i] >= (int64_t)(max + 1) * distance[i] : places[i] > (int64_t)max * distance[i]; };
        return (isLess(0) && isLess(1)) || (isMore(0) && isMore(1));
    };
    const int margin = client.rasteriser.screenMargin;
    const int acrossPlace = client.rasteriser.zoomedAcross(across) << 9, acrossPlaces[2] = {acrossPlace, acrossPlace};
    if (areOutside(acrossPlaces, client.rasteriser.screenLowerX - margin, client.rasteriser.screenUpperX + margin)) return false;
    int downPlaces[2];
    for (int i = 0; i < 2; i++) downPlaces[i] = client.rasteriser.zoomed((heights[i] * my.cosPitch - ahead * my.sinPitch) >> 16) << 9;
    return !areOutside(downPlaces, client.rasteriser.screenLowerY - margin, client.rasteriser.screenUpperY + margin);
}

// Not in the original: the same for all corners of a row, for a SceneTaker. With a pixel more on every side, as it isn't as exact,
// but it takes a third of the time.
class ColumnsInView {
public:
    ColumnsInView(Client& client, const Hidden& my, int viewDistance)
        : highest_(client.scene.surface.heights[3]), lowest_(client.scene.hasUnderwater() ? client.scene.underwater.heights[0] : client.scene.surface.heights[0]),
          cameraX_(my.camera.x), cameraY_(my.camera.y), cameraHeight_(my.camera.height), sinPitch_(my.sinPitch / 65536.0f), cosPitch_(my.cosPitch / 65536.0f),
          sinYaw_(my.sinYaw / 65536.0f), cosYaw_(my.cosYaw / 65536.0f), zoomAcross_(client.rasteriser.zoomAcross * 2.0f), zoom_(client.rasteriser.zoom * 2.0f),
          viewDistance_((float)viewDistance) {
        const Rasteriser& rasteriser = client.rasteriser;
        const int margin = rasteriser.screenMargin + 1;
        left_ = (float)(rasteriser.screenLowerX - margin);
        right_ = (float)(rasteriser.screenUpperX + margin);
        top_ = (float)(rasteriser.screenLowerY - margin);
        bottom_ = (float)(rasteriser.screenUpperY + margin);
    }

    // For the y from fromY on
    void find(int x, int fromY, int count, uint8_t* to) const {
        const int *const highest = &highest_.at(x, fromY), *const lowest = &lowest_.at(x, fromY);
        const float dx = (float)(x * 128 - cameraX_), dy = (float)(fromY * 128 - cameraY_);
        float across = (dy * sinYaw_ + dx * cosYaw_) * zoomAcross_, ahead = dy * cosYaw_ - dx * sinYaw_;
        const float acrossStep = 128 * sinYaw_ * zoomAcross_, aheadStep = 128 * cosYaw_;
        for (int i = 0; i < count; i++, across += acrossStep, ahead += aheadStep) to[i] = isIn(across, ahead, (float)(highest[i] - cameraHeight_ - 1000), (float)(lowest[i] + 128 - cameraHeight_));
    }

private:
    const Grid<int>&highest_, &lowest_;
    int cameraX_, cameraY_, cameraHeight_;
    float sinPitch_, cosPitch_, sinYaw_, cosYaw_, zoomAcross_, zoom_, viewDistance_;
    float left_, right_, top_, bottom_;

    bool isIn(float across, float ahead, float high, float low) const {
        const float first = high * sinPitch_ + ahead * cosPitch_, second = low * sinPitch_ + ahead * cosPitch_;
        const float far = std::max(std::max(first, second), 1.0f), near = std::max(std::min(first, second), 1.0f);
        if (far < NEAREST - 2 || near > viewDistance_ + 2) return false;
        // Left of both, or right of both: the edges are on different sides of the middle, mostly
        if (across < std::min(left_ * near, left_ * far) || across > std::max(right_ * near, right_ * far)) return false;
        const float firstDown = (high * cosPitch_ - ahead * sinPitch_) * zoom_, secondDown = (low * cosPitch_ - ahead * sinPitch_) * zoom_;
        const float firstAway = std::max(first, 1.0f), secondAway = std::max(second, 1.0f);
        return !(firstDown < top_ * firstAway && secondDown < top_ * secondAway) && !(firstDown > bottom_ * firstAway && secondDown > bottom_ * secondAway);
    }
};

void findTilesInView(Client& client, Hidden& my) {
    const int visibility = client.scene.visibility, size = visibility * 2 + 1;
    const int viewDistance = client.gl.enabled ? client.preferences.viewDistance() : client.preferences.sdViewDistance();
    std::vector<uint8_t> corners((size + 1) * (size + 1));
    if (client.rasteriser.isTaken()) {
        const ColumnsInView columns(client, my, viewDistance);
        const int firstY = std::max(my.cameraY - visibility, 0), endY = std::min(my.cameraY - visibility + size + 1, SIZE);
        for (int i = 0; i <= size; i++) {
            const int x = my.cameraX + i - visibility;
            if (x >= 0 && x < SIZE) columns.find(x, firstY, endY - firstY, &corners[i * (size + 1) + firstY - my.cameraY + visibility]);
        }
    } else for (int i = 0; i <= size; i++) {
        for (int j = 0; j <= size; j++) {
            const int x = my.cameraX + i - visibility, y = my.cameraY + j - visibility;
            corners[i * (size + 1) + j] = x >= 0 && y >= 0 && x < SIZE && y < SIZE && isColumnInView(client, my, x, y, viewDistance);
        }
    }
    my.viewSize = size;
    my.inView.resize(size * size);
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            const uint8_t* const corner = &corners[i * (size + 1) + j];
            my.inView[i * size + j] = corner[0] || corner[1] || corner[size + 1] || corner[size + 2];
        }
    }
}

void setWaterColor(Client& client, Hidden& my, int color) {
    if (color == my.waterColor) return;
    my.waterColor = color;
    client.materials.setWaterColor(color);
    float fog[4];
    client.materials.getWaterFogColor(fog);
    client.atmosphere.setFogColor(fog);
}

void setWaterDepth(Client& client, Hidden& my, int water) {
    const int depth = ushr(water, 24) << 3;
    if (depth == my.waterDepth) return;
    my.waterDepth = depth;
    client.materials.setWaterDepth(depth);
}

bool hasEntities(const Tile& tile) {
    return tile.sceneryLen > 0 || tile.wall != nullptr || tile.wallDecor() != nullptr || tile.groundDecor() != nullptr || tile.objStack() != nullptr || tile.underBridge() != nullptr;
}

// Most tiles have nothing under water to draw. Not setting up the water for those halves the OpenGL calls
// of a frame; what the last one has is set at the end, for what is drawn above it.
void setWater(Client& client, Hidden& my, const Tile& tile) {
    const int water = client.scene.tileWaterData.at(tile.x, tile.y);
    my.hasSkippedWater = !hasEntities(tile);
    if (my.hasSkippedWater) {
        my.skippedWater = water;
        return;
    }
    setWaterColor(client, my, water & 0xFFFFFF);
    setWaterDepth(client, my, water);
    const Grid<int>& surface = client.scene.surface.heights[0];
    const int height = (surface.at(tile.x, tile.y) + surface.at(tile.x + 1, tile.y) + surface.at(tile.x, tile.y + 1) + surface.at(tile.x + 1, tile.y + 1)) >> 2;
    client.materials.set(Materials::UNDERWATER, -height);
}

float depthLayerOf(int level) { return 201.5f - (float)(level + 1) * 50.0f; }

void setDepthLayer(Hidden& my, float layer) { my.depthLayer = layer; }

void applyDepthLayer(Client& client, Hidden& my) {
    if (client.gl.enabled) client.gl.setDepthLayer(my.depthLayer);
    else client.rasteriser.depthBias = my.depthLayer * 1.5f;
}

void lightFrom(Client& client, int level, int x, int y) {
    if (client.gl.enabled) client.lights.shineOn(level, x, y);
}

// A wall before the scenery is lit from the next tile.
void lightWall(Client& client, const Tile& tile, int side) {
    const bool isWest = side == WEST || side == NORTH_WEST || side == SOUTH_WEST, isEast = side == EAST || side == NORTH_EAST || side == SOUTH_EAST;
    const bool isSouth = side == SOUTH || side == SOUTH_WEST || side == SOUTH_EAST, isNorth = side == NORTH || side == NORTH_WEST || side == NORTH_EAST;
    const int x = tile.x + isEast - isWest, y = tile.y + isNorth - isSouth;
    if (x >= 0 && y >= 0 && x < SIZE && y < SIZE) lightFrom(client, tile.level, x, y);
}

template <typename Thing>
void drawEntity(Client& client, Hidden& my, const Tile& tile, const Thing& thing, const Ref<Entity>& entity, int angle = 0, int offsetX = 0, int offsetY = 0, int above = 0) {
    applyDepthLayer(client, my);
    entity->render(client, angle, my.sinPitch, my.cosPitch, my.sinYaw, my.cosYaw, thing.xFine + offsetX - my.camera.x, thing.zFine - above - my.camera.height,
                   thing.yFine + offsetY - my.camera.y, thing.key, tile.drawLevel);
}

// A corner of the ground, seen from the camera
struct Seen {
    int x, y;  // on the screen
    Rasteriser::Place place;
};

// Whether the point the user clicked is in a triangle
bool isClicked(Client& client, const Seen& a, const Seen& b, const Seen& c) {
    if (!client.tilePick.isPending) return false;
    const int x = client.tilePick.x + client.rasteriser.centerX, y = client.tilePick.y + client.rasteriser.centerY;
    if (y < std::min({a.y, b.y, c.y}) || y > std::max({a.y, b.y, c.y}) || x < std::min({a.x, b.x, c.x}) || x > std::max({a.x, b.x, c.x})) return false;
    const auto side = [&](const Seen& from, const Seen& to) { return Wrapping(y - from.y) * (to.x - from.x) - Wrapping(x - from.x) * (to.y - from.y); };
    const Wrapping ab = side(a, b), bc = side(b, c), ca = side(c, a);
    return ab * bc > 0 && bc * ca > 0;
}

// In HD, and where it is hidden, this only looks for the click: GlTile draws the ground.
// Not in the original: with depths the ground counts as somewhat farther away, for what lies on it.
int deeper(const Seen& corner) { return std::min((corner.place.z + corner.place.z / 64 + 2) * 16, 65535); }

// extra: for those that aren't corners of a tile. Of these, no two of a tile are in the same place of my.corners.
const Hidden::Corner& cornerAt(Client& client, Hidden& my, int x, int y, int height, Hidden::Corner& extra) {
    Hidden::Corner& corner = ((x | y) & 127) != 0 ? extra : my.corners[((x >> 7) * 73 + (y >> 7)) & 511];
    if (corner.drawing == my.drawing && corner.x == x && corner.y == y && corner.height == height) return corner;
    corner.drawing = my.drawing;
    corner.x = x;
    corner.y = y;
    corner.height = height;
    const Rasteriser& rasteriser = client.rasteriser;
    const Wrapping dx = x - my.camera.x, dy = y - my.camera.y, down = height - my.camera.height;
    const Wrapping across = rasteriser.zoomedAcross((dy * my.sinYaw + dx * my.cosYaw) >> 16), ahead = (dy * my.cosYaw - dx * my.sinYaw) >> 16;
    const int distance = (down * my.sinPitch + ahead * my.cosPitch) >> 16;
    corner.isBefore = distance >= NEAREST;
    if (!corner.isBefore) return corner;
    const int below = rasteriser.zoomed((down * my.cosPitch - ahead * my.sinPitch) >> 16);
    corner.atX = rasteriser.centerX + divide(across << 9, distance);
    corner.atY = rasteriser.centerY + divide(below << 9, distance);
    corner.beyond = (uint8_t)((corner.atX <= 0 ? 1 : 0) | (corner.atX >= rasteriser.width ? 2 : 0) | (corner.atY <= 0 ? 4 : 0) | (corner.atY >= rasteriser.height ? 8 : 0));
    // To parts of a pixel, as ModelView::toMatrix has the models: in whole ones, there were gaps between the ground and a cliff beside it.
    const float part = 1.0f / 65536, fromX = (float)(int)dx, fromY = (float)(int)dy, fromHeight = (float)(int)down;
    const float sinPitch = (float)my.sinPitch * part, cosPitch = (float)my.cosPitch * part, sinYaw = (float)my.sinYaw * part, cosYaw = (float)my.cosYaw * part;
    const float exactAhead = fromY * cosYaw - fromX * sinYaw, exactDistance = fromHeight * sinPitch + exactAhead * cosPitch, by = 1.0f / exactDistance;
    corner.taken.x = (float)rasteriser.centerX + (fromY * sinYaw + fromX * cosYaw) * (float)rasteriser.zoomAcross * 2.0f * by;
    corner.taken.y = (float)rasteriser.centerY + (fromHeight * cosPitch - exactAhead * sinPitch) * (float)rasteriser.zoom * 2.0f * by;
    corner.taken.near = 16.0f / std::min((exactDistance + exactDistance / 64 + 2) * 16, 65535.0f);
    corner.taken.byDistance = by;
    return corner;
}

// The same for a SceneTaker. It gets where the corners are in the texture, which needn't be found out from the picture.
void handOverGround(Client& client, const Hidden& my, SceneTaker& taker, const GroundTile& ground, const GroundTile::Mesh& mesh, const Hidden::Corner* const (&seen)[6]) {
    const Rasteriser& rasteriser = client.rasteriser;
    const float bias = my.depthLayer * 1.5f;
    for (int i = 0; i < mesh.triangleCount; i++) {
        const GroundTile::Triangle& triangle = mesh.triangles[i];
        const Hidden::Corner* const at[3] = {seen[triangle.vertex[0]], seen[triangle.vertex[1]], seen[triangle.vertex[2]]};
        if ((at[0]->beyond & at[1]->beyond & at[2]->beyond) != 0) continue;
        if (Wrapping(at[0]->atX - at[1]->atX) * (at[2]->atY - at[1]->atY) - Wrapping(at[0]->atY - at[1]->atY) * (at[2]->atX - at[1]->atX) <= 0) continue;
        if (triangle.texture == -1 && triangle.color[0] == colors::NO_COLOR) continue;
        const bool isTextured = triangle.texture != -1 && client.preferences.manyGroundTextures && taker.isReady(triangle.texture);
        const int average = triangle.texture == -1 || isTextured ? 0 : rasteriser.textures->info(triangle.texture).averageColor;
        SceneTaker::GroundCorner corners[3];
        for (int j = 0; j < 3; j++) {
            SceneTaker::GroundCorner& to = corners[j];
            to = at[j]->taken;
            const int color = triangle.color[j];
            if (!isTextured) {
                to.color = rasteriser.palette[(triangle.texture == -1 ? color : colors::shade(average, color)) & 0xFFFF];
                continue;
            }
            to.color = ints::clamp(color, 0, 255) * 0x010101;
            const GroundTile::Vertex &vertex = mesh.vertices[triangle.vertex[j]], &first = mesh.vertices[0];
            to.u = ground.flat ? (float)(vertex.x - first.x) / 128 : j == 1;
            to.v = ground.flat ? (float)(vertex.y - first.y) / 128 : j == 2;
        }
        taker.addGround(corners, isTextured ? triangle.texture : -1, bias);
    }
}

void drawGround(Client& client, Hidden& my, const GroundTile& ground, int x, int y, bool isHidden) {
    const bool isDrawn = !client.gl.enabled && !isHidden;
    if (!isDrawn && !client.tilePick.isPending) return;
    const GroundTile::Mesh mesh = ground.mesh(x, y);
    if (client.rasteriser.isTaken() && !client.tilePick.isPending) {
        const Hidden::Corner* corners[6];
        Hidden::Corner extra[2];
        for (int i = 0; i < mesh.vertexCount; i++) {
            corners[i] = &cornerAt(client, my, mesh.vertices[i].x, mesh.vertices[i].y, mesh.vertices[i].height, extra[i < 4 ? 0 : i - 4]);
            if (!corners[i]->isBefore) return;
        }
        return handOverGround(client, my, *client.rasteriser.taker, ground, mesh, corners);
    }
    Seen seen[6];
    for (int i = 0; i < mesh.vertexCount; i++) {
        const GroundTile::Vertex& vertex = mesh.vertices[i];
        const Wrapping dx = vertex.x - my.camera.x, dy = vertex.y - my.camera.y, down = vertex.height - my.camera.height;
        const Wrapping across = client.rasteriser.zoomedAcross((dy * my.sinYaw + dx * my.cosYaw) >> 16), ahead = (dy * my.cosYaw - dx * my.sinYaw) >> 16;
        const int distance = (down * my.sinPitch + ahead * my.cosPitch) >> 16;
        if (distance < NEAREST) return;
        const int below = client.rasteriser.zoomed((down * my.cosPitch - ahead * my.sinPitch) >> 16);
        seen[i] = {client.rasteriser.centerX + divide(across << 9, distance), client.rasteriser.centerY + divide(below << 9, distance), {across, below, distance}};
    }
    client.rasteriser.alpha = 0;
    applyDepthLayer(client, my);
    client.rasteriser.isGround = true;
    for (int i = 0; i < mesh.triangleCount; i++) {
        const GroundTile::Triangle& triangle = mesh.triangles[i];
        const Seen &a = seen[triangle.vertex[0]], &b = seen[triangle.vertex[1]], &c = seen[triangle.vertex[2]];
        if (Wrapping(a.x - b.x) * (c.y - b.y) - Wrapping(a.y - b.y) * (c.x - b.x) <= 0) continue;  // seen from below
        if (isClicked(client, a, b, c)) {
            client.tilePick.found(x, y);
        }
        if (!isDrawn) continue;
        int color[3] = {triangle.color[0], triangle.color[1], triangle.color[2]};
        if (triangle.texture == -1) {
            if (color[0] == colors::NO_COLOR) continue;
        } else if (client.preferences.manyGroundTextures) {
            const Seen &p = ground.flat ? seen[0] : a, &m = ground.flat ? seen[1] : b, &n = ground.flat ? seen[3] : c;
            client.rasteriser.fillGroundTexture({a.x, a.y, color[0], deeper(a)}, {b.x, b.y, color[1], deeper(b)}, {c.x, c.y, color[2], deeper(c)}, p.place, m.place, n.place, triangle.texture);
            continue;
        } else {
            const int average = client.rasteriser.textures->info(triangle.texture).averageColor;
            for (int& corner : color) corner = colors::shade(average, corner);
        }
        client.rasteriser.fillGouraudTriangle({a.x, a.y, color[0], deeper(a)}, {b.x, b.y, color[1], deeper(b)}, {c.x, c.y, color[2], deeper(c)});
    }
    client.rasteriser.isGround = false;
}

// On a bridge, what is below it is drawn first.
void drawUnderBridge(Client& client, Hidden& my, const Tile& tile) {
    const Tile& below = *tile.underBridge();
    setDepthLayer(my, depthLayerOf(below.level));
    if (below.ground != nullptr) drawGround(client, my, *below.ground, tile.x, tile.y, client.occlusion.isGroundHidden(0, tile.x, tile.y));
    if (const Wall* const wall = below.wall.get()) {
        if ((wall->primaryFlags & tile.lateSides) == 0) lightFrom(client, tile.drawLevel, tile.x, tile.y);
        else lightWall(client, tile, wall->primaryFlags);
        drawEntity(client, my, tile, *wall, wall->primary);
    }
    for (int i = 0; i < below.sceneryLen; i++) {
        lightFrom(client, tile.drawLevel, tile.x, tile.y);
        drawEntity(client, my, tile, *below.scenery[i], below.scenery[i]->entity, below.scenery[i]->orientation);
    }
}

void drawGroundDecor(Client& client, Hidden& my, const Tile& tile, bool isInteractive, float depthLayer) {
    const GroundDecor* const decor = tile.groundDecor();
    if (decor == nullptr || ((decor->key >> 31 & 1) != 0) != isInteractive) return;
    // Not in the original: where the ground leaves no depth, decoration needn't come before it, and would be seen through a bank before it.
    if (decor->flat && !client.rasteriser.usesDepth) setDepthLayer(my, depthLayer + 50.0f - 1.5f);
    lightFrom(client, tile.drawLevel, tile.x, tile.y);
    drawEntity(client, my, tile, *decor, decor->entity);
    if (decor->flat) setDepthLayer(my, depthLayer);
}

// isLate: after the scenery of the tile. sides: on which it is drawn now
void drawWallDecor(Client& client, Hidden& my, const Tile& tile, int sides, bool isLate) {
    const WallDecor& decor = *tile.wallDecor();
    bool isFront = true;
    if ((decor.flags & sides) == 0) {
        if (decor.flags != WallDecor::DIAGONAL) return;
        const int dx = decor.xFine - my.camera.x, dy = decor.yFine - my.camera.y, rotation = decor.rotation;
        const int turnedX = rotation == 1 || rotation == 2 ? -dx : dx, turnedY = rotation == 2 || rotation == 3 ? -dy : dy;
        isFront = (turnedY < turnedX) != isLate;
        if (!isFront && decor.secondary == nullptr) return;
    }
    lightFrom(client, tile.drawLevel, tile.x, tile.y);
    if (isFront) drawEntity(client, my, tile, decor, decor.primary, 0, decor.xOffset, decor.yOffset);
    else drawEntity(client, my, tile, decor, decor.secondary);
}

void drawItems(Client& client, Hidden& my, const Tile& tile) {
    const ObjStackEntity& items = *tile.objStack();
    lightFrom(client, tile.drawLevel, tile.x, tile.y);
    for (const Ref<Entity>* item : {&items.secondary, &items.tertiary, &items.primary}) {
        if (*item != nullptr) drawEntity(client, my, tile, items, *item, 0, 0, 0, items.heightOffset);
    }
}

void drawWallsAtTheBack(Client& client, Hidden& my, Tile& tile, int relation) {
    const Wall& wall = *tile.wall;
    uint8_t& cornerSides = cornerSidesOf(my, tile);
    cornerSides = 0;
    if ((wall.primaryFlags & SPLIT_CORNERS[relation]) != 0) {
        const int corner = cornerOf(wall.primaryFlags);
        cornerSides = CORNER_SIDES[corner];
        tile.sidesBehind = (uint8_t)SIDES_BEHIND[corner][relation];
        tile.sidesBefore = (uint8_t)(cornerSides - tile.sidesBehind);
    }
    const auto drawIfSeen = [&](int side, const Ref<Entity>& entity) {
        if ((side & EARLY_SIDES[relation]) == 0 || client.occlusion.isWallHidden(tile.level, tile.x, tile.y, side)) return;
        lightFrom(client, tile.drawLevel, tile.x, tile.y);
        drawEntity(client, my, tile, wall, entity);
    };
    drawIfSeen(wall.primaryFlags, wall.primary);
    drawIfSeen(wall.secondaryFlags, wall.secondary);
}

// The ground, and what is behind the scenery
void drawFirstPart(Client& client, Hidden& my, Tile& tile, float depthLayer) {
    if (tile.underBridge() != nullptr) {
        drawUnderBridge(client, my, tile);
        setDepthLayer(my, depthLayer);
    }
    bool isGroundSeen = false;
    if (tile.ground != nullptr) {
        const GroundTile& ground = *tile.ground;
        isGroundSeen = !client.occlusion.isGroundHidden(tile.level, tile.x, tile.y);
        // Ground without a color is only there to click on, and not on a higher level than that of the click.
        if (!isGroundSeen || !ground.isEmpty() || (client.tilePick.isPending && tile.drawLevel <= client.tilePick.plane)) drawGround(client, my, ground, tile.x, tile.y, !isGroundSeen);
    }
    if (isGroundSeen) drawGroundDecor(client, my, tile, true, depthLayer);

    int earlySides = 0;
    if (tile.wall != nullptr || tile.wallDecor() != nullptr) {
        const int relation = relationTo(my, tile);
        earlySides = EARLY_SIDES[relation];
        tile.lateSides = (uint8_t)LATE_SIDES[relation];
        if (tile.wall != nullptr) drawWallsAtTheBack(client, my, tile, relation);
    }
    if (tile.wallDecor() != nullptr && !client.occlusion.isHiddenAbove(tile.level, tile.x, tile.y, tile.wallDecor()->primary->getMinY())) {
        setDepthLayer(my, depthLayer - 0.5f);
        drawWallDecor(client, my, tile, earlySides, false);
        setDepthLayer(my, depthLayer);
    }
    if (isGroundSeen) {
        drawGroundDecor(client, my, tile, false, depthLayer);
        if (tile.objStack() != nullptr && tile.objStack()->heightOffset == 0) drawItems(client, my, tile);
    }
}

// A wall across a corner is lit from the side the camera sees.
void lightCornerWall(Client& client, Hidden& my, const Tile& tile, const Wall& wall) {
    if (!client.gl.enabled) return;
    int x = tile.x, y = tile.y;
    if ((wall.key >> 14 & 63) == 1) {
        const int rotation = (int)(wall.key >> 20 & 3);
        const int stepX = rotation == 1 || rotation == 2 ? 1 : -1, stepY = rotation < 2 ? 1 : -1;
        const int dx = wall.xFine - my.camera.x + stepX * 64, dy = wall.yFine - my.camera.y + stepY * 64;
        const int nextX = x + stepX, nextY = y + stepY;
        if (dy * stepY < -dx * stepX && nextX >= 0 && nextY >= 0 && nextX < SIZE && nextY < SIZE) {
            x = nextX;
            y = nextY;
        }
    }
    lightFrom(client, tile.drawLevel, x, y);
}

// Draws the wall across a corner once the scenery behind it is there.
void drawCornerWall(Client& client, Hidden& my, const Tile& tile) {
    uint8_t& cornerSides = cornerSidesOf(my, tile);
    for (int i = 0; i < tile.sceneryLen; i++) {
        if (tile.scenery[i]->drawCycle != my.drawing && (tile.scenerySides[i] & cornerSides) == tile.sidesBehind) return;
    }
    const Wall& wall = *tile.wall;
    if (!client.occlusion.isWallHidden(tile.level, tile.x, tile.y, wall.primaryFlags)) {
        lightCornerWall(client, my, tile, wall);
        drawEntity(client, my, tile, wall, wall.primary);
    }
    cornerSides = 0;
}

void lightScenery(Client& client, Hidden& my, const Tile& tile, const Scenery& scenery) {
    if (!client.gl.enabled) return;
    const int level = tile.drawLevel, x = tile.x, y = tile.y;
    if ((scenery.key >> 14 & 63) != 9) {
        client.lights.shineOn(level, scenery.xMin, scenery.yMin, scenery.xMax, scenery.yMax);
        return;
    }
    // A diagonal wall: not by lights that are only behind it
    lightFrom(client, level, x, y);
    const int dx = scenery.xFine - my.camera.x, dy = scenery.yFine - my.camera.y;
    const bool isTurned = (scenery.key >> 20 & 1) != 0;
    const int nextY = dy > (isTurned ? -dx : dx) ? y - 1 : y + 1;
    const int nextX = (nextY < y) == isTurned ? x - 1 : x + 1;
    client.lights.keepThoseAt(level, x, nextY, nextX, y);
}

// Whether something behind it has yet to be drawn. Throws for a tile that isn't there, which the end of a
// bridge can have.
bool mustWait(Client& client, Hidden& my, const Tile& tile, const Scenery& scenery) {
    const Grid<Owned<Tile>>& tiles = client.scene.tiles()[tile.drawLevel];
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            if (tiles.at(x, y) == nullptr) throw NullError();
            const int part = SceneRenderer::indexOf(tile.drawLevel, x, y);
            if (client.sceneRenderer.isUntouched(part)) return true;
            if (my.cornerSides[part] == 0) continue;
            const int sides = (x > scenery.xMin ? WEST : 0) | (x < scenery.xMax ? EAST : 0) | (y > scenery.yMin ? SOUTH : 0) | (y < scenery.yMax ? NORTH : 0);
            if ((sides & my.cornerSides[part]) == tile.sidesBefore) return true;
        }
    }
    return false;
}

void drawScenery(Client& client, Hidden& my, const Tile& tile, Scenery& scenery) {
    scenery.drawCycle = my.drawing;
    if (!client.occlusion.isAreaHidden(tile.level, scenery.xMin, scenery.xMax, scenery.yMin, scenery.yMax, scenery.entity->getMinY())) {
        lightScenery(client, my, tile, scenery);
        drawEntity(client, my, tile, scenery, scenery.entity, scenery.orientation);
    }
    // The other tiles may have waited for it.
    const Grid<Owned<Tile>>& tiles = client.scene.tiles()[tile.drawLevel];
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            Tile* const part = tiles.at(x, y).get();
            const int index = SceneRenderer::indexOf(tile.drawLevel, x, y);
            if (my.cornerSides[index] != 0 || (part != &tile && client.sceneRenderer.isPending(index))) my.queue.add(part);
        }
    }
}

// Draws the scenery that needn't wait, the farthest first.
void drawReadyScenery(Client& client, Hidden& my, Tile& tile) {
    struct Ready {
        Scenery* scenery;
        int tiles;     // how far it is
        int distance;  // the same in fine units, squared
    } ready[Tile::MAX_SCENERY];
    int count = 0;
    tile.sceneryPending = false;
    for (int i = 0; i < tile.sceneryLen; i++) {
        Scenery& scenery = *tile.scenery[i];
        if (scenery.drawCycle == my.drawing) continue;
        if (mustWait(client, my, tile, scenery)) {
            tile.sceneryPending = true;
            continue;
        }
        const int dx = scenery.xFine - my.camera.x, dy = scenery.yFine - my.camera.y;
        ready[count++] = {&scenery, std::max(my.cameraX - scenery.xMin, scenery.xMax - my.cameraX) + std::max(my.cameraY - scenery.yMin, scenery.yMax - my.cameraY), dx * dx + dy * dy};
    }
    // The farthest first; others stay in their order. They are few, and std::stable_sort would take memory for each tile.
    const auto isFarther = [](const Ready& a, const Ready& b) { return a.tiles != b.tiles ? a.tiles > b.tiles : a.distance > b.distance; };
    for (int i = 1; i < count; i++) {
        const Ready one = ready[i];
        int at = i;
        for (; at > 0 && isFarther(one, ready[at - 1]); at--) ready[at] = ready[at - 1];
        ready[at] = one;
    }
    for (int i = 0; i < count; i++) drawScenery(client, my, tile, *ready[i].scenery);
}

// What is before the scenery
void drawLastPart(Client& client, Hidden& my, const Tile& tile) {
    if (tile.objStack() != nullptr && tile.objStack()->heightOffset != 0) drawItems(client, my, tile);
    if (tile.lateSides == 0) return;
    if (tile.wallDecor() != nullptr && !client.occlusion.isHiddenAbove(tile.level, tile.x, tile.y, tile.wallDecor()->primary->getMinY())) drawWallDecor(client, my, tile, tile.lateSides, true);
    if (tile.wall == nullptr) return;
    const Wall& wall = *tile.wall;
    const auto drawIfSeen = [&](int side, const Ref<Entity>& entity) {
        if ((side & tile.lateSides) == 0 || client.occlusion.isWallHidden(tile.level, tile.x, tile.y, side)) return;
        lightWall(client, tile, side);
        drawEntity(client, my, tile, wall, entity);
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
    bool isBehind(Client& client, const Hidden& my, const Tile& tile) const {
        if (dx < 0) return tile.x <= my.cameraX && tile.x > client.sceneRenderer.fromX;
        if (dx > 0) return tile.x >= my.cameraX && tile.x < client.sceneRenderer.toX - 1;
        if (dy < 0) return tile.y <= my.cameraY && tile.y > client.sceneRenderer.fromY;
        return tile.y >= my.cameraY && tile.y < client.sceneRenderer.toY - 1;
    }
    bool isBefore(const Hidden& my, const Tile& tile) const {
        return dx > 0 ? tile.x < my.cameraX : dx < 0 ? tile.x > my.cameraX : dy > 0 ? tile.y < my.cameraY : tile.y > my.cameraY;
    }
};
const Neighbor NEIGHBORS[] = {{-1, 0, WEST}, {1, 0, EAST}, {0, -1, SOUTH}, {0, 1, NORTH}};

void queueIfPending(Client& client, Hidden& my, int level, int x, int y) {
    if (client.sceneRenderer.isPending(SceneRenderer::indexOf(level, x, y))) my.queue.add(client.scene.tiles().at(level, x, y).get());
}

// Whether everything behind and below a tile is there, but for scenery it has a part of
bool canStart(Client& client, Hidden& my, const Tile& tile, int index) {
    if (tile.drawLevel > 0 && client.sceneRenderer.isPending(index - STEP_LEVEL)) return false;
    for (const Neighbor& neighbor : NEIGHBORS) {
        if (!neighbor.isBehind(client, my, tile)) continue;
        const int next = index + neighbor.step();
        if (client.sceneRenderer.isPending(next) && (client.sceneRenderer.isUntouched(next) || (tile.allScenerySides & neighbor.side) == 0)) return false;
    }
    return true;
}

bool canFinish(Client& client, Hidden& my, const Tile& tile, int index) {
    if (!client.sceneRenderer.isPending(index) || my.cornerSides[index] != 0) return false;
    for (const Neighbor& neighbor : NEIGHBORS) {
        if (neighbor.isBehind(client, my, tile) && client.sceneRenderer.isPending(index + neighbor.step())) return false;
    }
    return true;
}

} // namespace

SceneRenderer::SceneRenderer(Client& client) : client_(client), hidden(new Hidden()) {}
SceneRenderer::~SceneRenderer() = default;

// Draws a tile as far as it can be, and then those that waited for it. isForced: even if there are tiles
// behind it that aren't there yet, for scenery that is before and behind each other.
void SceneRenderer::drawTile(Tile* first, bool isForced) {
    Hidden& my = *hidden;
    // In the order they are looked for in the original: it shows where things are see-through.
    static const Neighbor FROM_FIRST[] = {{1, 0, EAST}, {0, 1, NORTH}, {-1, 0, WEST}, {0, -1, SOUTH}};
    my.queue.clear();
    my.queue.add(first);
    while (Tile* const next = my.queue.removeFirst()) {
        Tile& tile = *next;
        const int index = indexOf(tile.drawLevel, tile.x, tile.y);
        if (!isPending(index)) continue;
        float depthLayer = 0.0f;
        if (client_.gl.enabled || client_.rasteriser.usesDepth) {
            if (my.underwater && client_.gl.enabled) setWater(client_, my, tile);
            depthLayer = my.underwater ? 201.5f : depthLayerOf(tile.level);
            setDepthLayer(my, depthLayer);
        }
        if (isUntouched(index)) {
            if (!isForced && !canStart(client_, my, tile, index)) continue;
            isForced = false;
            states_[index] = PENDING;
            tile.sceneryPending = tile.sceneryLen > 0;
            drawFirstPart(client_, my, tile, depthLayer);
            for (const Neighbor& neighbor : FROM_FIRST) {
                if ((tile.allScenerySides & neighbor.side) != 0 && neighbor.isBefore(my, tile)) queueIfPending(client_, my, tile.drawLevel, tile.x + neighbor.dx, tile.y + neighbor.dy);
            }
        }
        if (my.cornerSides[index] != 0) drawCornerWall(client_, my, tile);
        if (tile.sceneryPending) {
            try {
                drawReadyScenery(client_, my, tile);
            } catch (const CannotDraw&) {
                tile.sceneryPending = false;
            } catch (const Error&) {
                tile.sceneryPending = false;  // the rest of the map is drawn without it
            }
            if (tile.sceneryPending) continue;
        }
        if (!canFinish(client_, my, tile, index)) continue;
        states_[index] = 0;
        my.pendingCount--;
        drawLastPart(client_, my, tile);
        if (tile.drawLevel < client_.scene.levels() - 1) queueIfPending(client_, my, tile.drawLevel + 1, tile.x, tile.y);
        for (const Neighbor& neighbor : FROM_FIRST) {
            if (neighbor.isBefore(my, tile)) queueIfPending(client_, my, tile.drawLevel, tile.x + neighbor.dx, tile.y + neighbor.dy);
        }
    }
}

// Not in the original: for a SceneTaker, which has the nearest of every pixel in front by its depth. So the tiles needn't wait for
// each other. Only what is see-through still comes after what is behind it: a column of tiles at a time, the farthest first,
// and scenery with the last of its tiles.
void SceneRenderer::drawByDepth() {
    Hidden& my = *hidden;
    const int visibility = client_.scene.visibility, levels = client_.scene.levels();
    const auto drawAt = [&](int x, int y) {
        if (x < fromX || x >= toX || y < fromY || y >= toY) return;
        for (int level = client_.scene.startLevel; level < levels; level++) {
            const int index = indexOf(level, x, y);
            if (!isPending(index)) continue;
            states_[index] = 0;
            my.pendingCount--;
            Tile& tile = *client_.scene.tiles()[level].at(x, y);
            const float depthLayer = my.underwater ? 201.5f : depthLayerOf(tile.level);
            setDepthLayer(my, depthLayer);
            my.cornerSides[index] = 0;
            drawFirstPart(client_, my, tile, depthLayer);
            if (my.cornerSides[index] != 0) {
                const Wall& wall = *tile.wall;
                if (!client_.occlusion.isWallHidden(tile.level, x, y, wall.primaryFlags)) drawEntity(client_, my, tile, wall, wall.primary);
                my.cornerSides[index] = 0;
            }
            if (tile.sceneryLen > 0) {
                try {
                    drawReadyScenery(client_, my, tile);
                } catch (const CannotDraw&) {
                } catch (const Error&) {
                    // the rest of the map is drawn without it
                }
            }
            drawLastPart(client_, my, tile);
        }
    };
    for (int dx = visibility; dx >= 0 && my.pendingCount > 0; dx--) {
        if (my.cameraX - dx < fromX && my.cameraX + dx >= toX) continue;
        for (int dy = visibility; dy >= 0; dy--) {
            drawAt(my.cameraX - dx, my.cameraY - dy);
            if (dy != 0) drawAt(my.cameraX - dx, my.cameraY + dy);
            if (dx == 0) continue;
            drawAt(my.cameraX + dx, my.cameraY - dy);
            if (dy != 0) drawAt(my.cameraX + dx, my.cameraY + dy);
        }
    }
}

// All tiles, from the farthest to the one the camera is on. False if every tile was done before the end.
bool SceneRenderer::drawTiles(bool isForced) {
    Hidden& my = *hidden;
    const int visibility = client_.scene.visibility;
    for (int level = client_.scene.startLevel; level < client_.scene.levels(); level++) {
        const Grid<Owned<Tile>>& tiles = client_.scene.tiles()[level];
        const auto drawAt = [&](int x, int y) {
            if (x < fromX || x >= toX || y < fromY || y >= toY) return;
            if (isUntouched(indexOf(level, x, y))) drawTile(tiles.at(x, y).get(), isForced);
        };
        for (int dx = visibility; dx >= 0; dx--) {
            if (my.cameraX - dx < fromX && my.cameraX + dx >= toX) continue;
            for (int dy = visibility; dy >= 0; dy--) {
                drawAt(my.cameraX - dx, my.cameraY - dy);
                drawAt(my.cameraX - dx, my.cameraY + dy);
                drawAt(my.cameraX + dx, my.cameraY - dy);
                drawAt(my.cameraX + dx, my.cameraY + dy);
                if (my.pendingCount == 0) return false;
            }
        }
    }
    return true;
}

namespace {

// Lets the things on a tile move that isn't drawn.
void updateEntities(Client& client, const Tile& tile, int level) {
    const auto update = [&](const Ref<Entity>& entity, int angle, int xFine, int yFine, int zFine) {
        if (entity != nullptr) entity->updateModel(client, angle, level, zFine, xFine, yFine);
    };
    if (const Wall* const wall = tile.wall.get()) {
        update(wall->primary, 0, wall->xFine, wall->yFine, wall->zFine);
        update(wall->secondary, 0, wall->xFine, wall->yFine, wall->zFine);
    }
    if (const WallDecor* const decor = tile.wallDecor()) {
        update(decor->primary, decor->rotation, decor->xFine, decor->yFine, decor->zFine);
        update(decor->secondary, decor->rotation, decor->xFine, decor->yFine, decor->zFine);
    }
    if (const GroundDecor* const decor = tile.groundDecor()) update(decor->entity, 0, decor->xFine, decor->yFine, decor->zFine);
    for (int i = 0; i < tile.sceneryLen; i++) {
        const Scenery& scenery = *tile.scenery[i];
        update(scenery.entity, scenery.orientation, scenery.xFine, scenery.yFine, scenery.zFine);
    }
}

} // namespace

void SceneRenderer::prepareTiles(int playerX, int playerY) {
    Hidden& my = *hidden;
    my.pendingCount = 0;
    std::fill(std::begin(states_), std::end(states_), 0);
    std::fill(std::begin(my.cornerSides), std::end(my.cornerSides), 0);
    for (int level = client_.scene.startLevel; level < client_.scene.levels(); level++) {
        if (fromY >= toY) continue;
        const Grid<Owned<Tile>>& tiles = client_.scene.tiles()[level];
        const bool canLeaveOut = !my.underwater && !client_.roofs.marks.empty() && level > client_.user.plane;
        for (int x = fromX; x < toX; x++) {
            const Owned<Tile>* const column = &tiles.at(x, fromY);
            const uint8_t* const inViewColumn = &inView(client_, my, x, fromY);
            uint8_t* const states = states_ + indexOf(level, x, fromY);
            for (int i = 0; i < toY - fromY; i++) {
                if (column[i] == nullptr) continue;
                if (inViewColumn[i] && !(canLeaveOut && client_.roofs.isLeftOut(level, x, fromY + i))) {
                    states[i] = UNTOUCHED | PENDING;
                    my.pendingCount++;
                } else if (std::abs(x - playerX) <= 16 && std::abs(fromY + i - playerY) <= 16) {
                    updateEntities(client_, *column[i], level);
                }
            }
        }
    }
}

namespace {

void drawBottomMeshes(Client& client, Hidden& my) {
    client.materials.darkenSurface();
    client.materials.beginBottom();
    my.waterColor = my.waterDepth = -1;
    for (const Owned<GlTile>& mesh : client.scene.meshes()[0]) {
        setWaterColor(client, my, mesh->underwaterColor);
        mesh->renderTiles(client, 251.5f - (mesh->blend ? 1.0f : 0.5f), false);
    }
    client.materials.disableDepthCoordinates();
}

void drawGroundMeshes(Client& client) {
    for (int level = client.scene.startLevel; level < client.scene.levels(); level++) {
        for (const Owned<GlTile>& mesh : client.scene.meshes()[level]) {
            if (mesh->texture != -1 && client.preferences.highWaterDetail && client.rasteriser.textures->info(mesh->texture).material == Materials::WATER) {
                client.materials.setWaterColor(mesh->underwaterColor);
            }
            mesh->renderTiles(client, 201.5f - (float)level * 50.0f - (mesh->blend ? 1.0f : 0.5f), false);
        }
        if (level == 0 && client.preferences.sceneryShadowsType > 0) {
            client.gl.setDepthLayer(101.5f);
            client.shadowMap.draw();
        }
    }
    client.lights.drawOnGround();
}

} // namespace

// The surface, or the ground under water
void SceneRenderer::drawAll(int playerX, int playerY) {
    Hidden& my = *hidden;
    my.drawing++;
    client_.occlusion.startDrawing();
    prepareTiles(playerX, playerY);
    if (client_.gl.enabled) {
        glPushMatrix();
        glTranslatef((float)-my.camera.x, (float)-my.camera.height, (float)-my.camera.y);
        if (my.underwater) drawBottomMeshes(client_, my);
        else drawGroundMeshes(client_);
        glPopMatrix();
    }
    bool isLeftOver = false;
    if (client_.rasteriser.isTaken() && !client_.tilePick.isPending) {
        drawByDepth();
    } else {
        const GlModelArrays::Scope scope(client_);
        isLeftOver = drawTiles(false) && drawTiles(true);
    }
    if (isLeftOver || !my.underwater) client_.tilePick.stop();
}

bool SceneRenderer::isAnyInView(int minX, int maxX, int minY, int maxY) {
    Hidden& my = *hidden;
    const int visibility = client_.scene.visibility;
    minY = std::max(minY, my.cameraY - visibility);
    maxY = std::min(maxY, my.cameraY + visibility);
    for (int x = std::max(minX, my.cameraX - visibility); x <= std::min(maxX, my.cameraX + visibility); x++) {
        for (int y = minY; y <= maxY; y++) {
            if (inView(client_, my, x, y)) return true;
        }
    }
    return false;
}

void SceneRenderer::draw(const Camera& camera, int playerX, int playerY) {
    Hidden& my = *hidden;
    const Rasteriser::Listing listing(client_.rasteriser);
    my.camera = camera;
    my.camera.x = ints::clamp(camera.x, 0, SIZE * 128 - 1);
    my.camera.y = ints::clamp(camera.y, 0, SIZE * 128 - 1);
    my.cameraX = my.camera.x / 128;
    my.cameraY = my.camera.y / 128;
    my.sinPitch = MathUtils::sin.at(camera.pitch);
    my.cosPitch = MathUtils::cos.at(camera.pitch);
    my.sinYaw = MathUtils::sin.at(camera.yaw);
    my.cosYaw = MathUtils::cos.at(camera.yaw);
    fromX = std::max(my.cameraX - client_.scene.visibility, 0);
    fromY = std::max(my.cameraY - client_.scene.visibility, 0);
    toX = std::min(my.cameraX + client_.scene.visibility, SIZE);
    toY = std::min(my.cameraY + client_.scene.visibility, SIZE);
    client_.nearModels.prepare(fromX, toX, fromY, toY);
    findTilesInView(client_, my);
    client_.lights.setCamera(my.camera.x, my.camera.y, my.camera.height);
    client_.occlusion.setCamera(my.camera.x, my.camera.y, my.camera.height);
    if (client_.scene.hasUnderwater()) {
        my.underwater = true;
        client_.scene.setUnderwater(true);
        drawAll(playerX, playerY);
        if (client_.gl.enabled) {
            client_.materials.endBottom();
            client_.atmosphere.resetFogColor();
            if (my.hasSkippedWater) {
                client_.materials.setWaterColor(my.skippedWater & 0xFFFFFF);
                client_.materials.setWaterDepth(ushr(my.skippedWater, 24) << 3);
                my.hasSkippedWater = false;
            }
            client_.lights.turnOff();
        }
        client_.scene.setUnderwater(false);
    }
    my.underwater = false;
    drawAll(playerX, playerY);
}

} // namespace rt4
