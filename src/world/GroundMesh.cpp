#include "world/GroundMesh.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <vector>

#include "config/FloType.h"
#include "config/FloTypeList.h"
#include "config/FluType.h"
#include "config/FluTypeList.h"
#include "config/LocType.h"
#include "core/Arithmetic.h"
#include "core/ColorUtils.h"
#include "graphics/GlTile.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "world/Light.h"
#include "world/LightingManager.h"
#include "world/LightMesh.h"
#include "world/MapLocs.h"
#include "world/SceneGraph.h"

namespace rt4 {

namespace {

const int SIZE = GroundLevel::SIZE;

struct Point { int x, y; };  // in a tile, from 0 to 128
typedef std::vector<Point> Polygon;

// The part of a tile that its overlay covers, by the tile's shape, and what is left of it
const Polygon OVERLAY[] = {
    {{0, 128}, {0, 0}, {128, 0}, {128, 128}},
    {{0, 128}, {0, 0}, {128, 0}},
    {{0, 0}, {64, 128}, {0, 128}},
    {{128, 128}, {64, 128}, {128, 0}},
    {{0, 0}, {128, 0}, {128, 128}, {64, 128}},
    {{0, 128}, {0, 0}, {128, 0}, {64, 128}},
    {{64, 128}, {0, 128}, {0, 0}, {64, 0}},
    {{0, 0}, {64, 0}, {0, 64}},
    {{128, 0}, {128, 128}, {0, 128}, {0, 64}, {64, 0}},
    {{0, 128}, {0, 0}, {32, 64}, {64, 96}, {128, 128}},
    {{0, 0}, {128, 0}, {128, 128}, {64, 96}, {32, 64}},
    {{0, 0}, {128, 0}, {96, 32}, {32, 32}},
};
const Polygon UNDERLAY[] = {
    {},
    {{128, 0}, {128, 128}, {0, 128}},
    {{0, 0}, {128, 0}, {128, 128}, {64, 128}},
    {{0, 128}, {0, 0}, {128, 0}, {64, 128}},
    {{0, 0}, {64, 128}, {0, 128}},
    {{128, 128}, {64, 128}, {128, 0}},
    {{64, 0}, {128, 0}, {128, 128}, {64, 128}},
    {{128, 0}, {128, 128}, {0, 128}, {0, 64}, {64, 0}},
    {{0, 0}, {64, 0}, {0, 64}},
    {{0, 0}, {128, 0}, {128, 128}, {64, 96}, {32, 64}},
    {{0, 128}, {0, 0}, {32, 64}, {64, 96}, {128, 128}},
    {{0, 128}, {0, 0}, {32, 32}, {96, 32}, {128, 0}, {128, 128}},
};
// Which corners of UNDERLAY touch the overlay. Those are on the shore, not under water.
const std::vector<bool> UNDERLAY_TOUCHES[] = {
    {},
    {true, false, true},
    {true, false, false, true},
    {false, false, true, true},
    {true, true, false},
    {false, true, true},
    {true, false, false, true},
    {false, false, false, true, true},
    {false, true, true},
    {true, false, true, true, true},
    {false, true, true, true, true},
    {false, true, true, true, true, false},
};
// Where an overlay fades out over the underlay: more points, and triangles of those (letters) and OVERLAY's
struct Fade {
    Polygon points;
    const char* triangles;
};
const Fade FADES[] = {
    {{}, ""},
    {{{64, 128}, {128, 64}}, "BA2A02"},
    {{{128, 128}, {64, 0}}, "0BAA10"},
    {{{0, 128}, {64, 0}}, "21AAB2"},
    {{{0, 128}}, "3A0"},
    {{{128, 128}}, "2A3"},
    {{{128, 0}, {128, 128}}, "3ABB03"},
    {{{0, 128}, {128, 0}}, "1BAA21"},
    {{{0, 0}}, "3A4"},
    {{{128, 64}, {96, 32}, {64, 0}}, "BA4B43B32B21B1C"},
    {{{0, 128}}, "2A33A44A0"},
    {{{0, 64}, {128, 64}}, "3A032A2BA21B"},
};

// How much of a side of a tile its overlay leaves free: at the side's first corner going anticlockwise, at
// the other, and in the middle if there is a corner of the overlay
struct Edge {
    bool first, last, hasMiddle, middle;
};
const Edge EDGES[] = {
    {true, true, true, true}, {false, false, false, false}, {false, true, false, false}, {true, false, false, false},
    {false, true, true, true}, {true, false, true, true}, {false, true, true, false}, {true, false, true, false},
};
// Of each shape, before it is turned: north, west, south, east
const uint8_t SHAPE_EDGES[][4] = {
    {1, 1, 1, 1}, {4, 1, 1, 5}, {6, 1, 5, 0}, {7, 0, 4, 1}, {7, 2, 1, 1}, {6, 1, 1, 3},
    {6, 1, 7, 0}, {0, 6, 7, 0}, {1, 7, 6, 1}, {1, 1, 5, 4}, {3, 2, 1, 1}, {0, 4, 1, 5},
};

struct Normal { float x, y, z; };

Normal between(const Normal& a, const Normal& b, float part) {
    return {a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part, a.z + (b.z - a.z) * part};
}

Point turned(Point point, int rotation) {
    switch (rotation) {
        case 1: return {point.y, 128 - point.x};
        case 2: return {128 - point.x, 128 - point.y};
        case 3: return {128 - point.y, point.x};
        default: return point;
    }
}

int heightAt(const Array<Array<int>>& heights, int x, int y, Point at) {
    const int south = (at.x * heights[x + 1][y] + (128 - at.x) * heights[x][y]) >> 7;
    const int north = (at.x * heights[x + 1][y + 1] + (128 - at.x) * heights[x][y + 1]) >> 7;
    return (south * (128 - at.y) + north * at.y) >> 7;
}

// Between two colours, part in 128ths, by the pairs of their channels
uint32_t mix(uint32_t a, uint32_t b, uint32_t part) {
    if (a == b) return a;
    const uint32_t rest = 128 - part;
    const uint32_t high = (part * (b >> 7 & 0x1FE01FE) + rest * (a >> 7 & 0x1FE01FE)) & 0xFF00FF00;
    const uint32_t low = (part * (b & 0xFF00FF) + rest * (a & 0xFF00FF)) & 0xFF00FF00;
    return high + (low >> 7);
}

// Clockwise from the south-west, as 0xRRGGBBAA
struct CornerColors { uint32_t southWest, southEast, northEast, northWest; };

uint32_t colorAt(const CornerColors& colors, Point at) {
    if (at.x % 128 == 0 && at.y % 128 == 0) {
        return at.y == 0 ? (at.x == 0 ? colors.southWest : colors.southEast) : at.x == 0 ? colors.northWest : colors.northEast;
    }
    return mix(mix(colors.southWest, colors.southEast, at.x), mix(colors.northWest, colors.northEast, at.x), at.y);
}

// The colour of a floor, 0xRRGGBB, where some textures have their own light and dark
int rgbOf(int texture, int hsl, int light) {
    uint32_t rgb = (uint32_t)Rasteriser::palette[colors::shade(hsl, light)];
    if (texture <= 0) return (int)rgb;
    const uint32_t grayness = (uint32_t)Rasteriser::textures->info(texture & 0xFFFF).grayness;
    if (grayness != 0) {
        const uint32_t gray = (uint32_t)ints::clamp(light, 0, 127) * 0x20202 + (light > 127 ? 0x10101 : 0), rest = 256 - grayness;
        rgb = grayness == 256 ? gray
                              : ((((gray & 0xFF00) * grayness + (rgb & 0xFF00) * rest) & 0xFF0000) + (((gray & 0xFF00FF) * grayness + (rgb & 0xFF00FF) * rest) & 0xFF00FF00)) >> 8;
    }
    if (const int extra = Rasteriser::textures->info(texture & 0xFFFF).light) {
        const auto lit = [&](int shift) { return (uint32_t)std::min((int)(rgb >> shift & 0xFF) * (extra + 256), 0xFFFF) >> 8; };
        rgb = lit(16) << 16 | lit(8) << 8 | lit(0);
    }
    return (int)rgb;
}

class Builder {
public:
    Builder(GroundLevel& ground, const GroundColors& colors, int level, bool underwater)
        : ground(ground), colors(colors), level(level), underwater(underwater), heights(SceneGraph::tileHeights[level]) {
        for (int x = 1; x < SIZE; x++) {
            for (int y = 1; y < SIZE; y++) {
                const int slopeX = heights[x + 1][y] - heights[x - 1][y], slopeZ = heights[x][y + 1] - heights[x][y - 1];
                const float length = (float)std::sqrt((double)(slopeX * slopeX + slopeZ * slopeZ + 65536));
                normals[x][y] = {(float)slopeX / length, -256.0f / length, (float)slopeZ / length};
            }
        }
    }

    void addUnderlays();
    void addOverlays();
    std::vector<Ref<GlTile>> takeMeshes();
    void lightUp(Light& light) const;

private:
    typedef std::map<int64_t, Ref<GlTile>> Meshes;  // in the order in which they are drawn

    GroundLevel& ground;
    const GroundColors& colors;
    const int level;
    const bool underwater;
    const Array<Array<int>>& heights;
    Normal normals[SIZE + 1][SIZE + 1] = {};
    Meshes meshes;

    Normal normalAt(int x, int y, Point at) const {
        if (at.x % 128 == 0 && at.y % 128 == 0) return normals[x + at.x / 128][y + at.y / 128];
        const float partX = (float)at.x / 128.0f, partY = (float)at.y / 128.0f;
        return between(between(normals[x][y], normals[x + 1][y], partX), between(normals[x][y + 1], normals[x + 1][y + 1], partX), partY);
    }
    CornerColors colorsOf(const FloType& type, int x, int y) const {
        const auto at = [&](int cornerX, int cornerY) { return (uint32_t)rgbOf(type.texture, type.baseColor, colors.light[cornerX][cornerY]) << 8 | 0xFF; };
        return {at(x, y), at(x + 1, y), at(x + 1, y + 1), at(x, y + 1)};
    }
    GlTile& meshOf(const FloType& type) {
        const int64_t key = (((int64_t)type.texture + 1) << 16) + type.textureScale + ((int64_t)type.textureBrightness << 56) + ((int64_t)type.waterColor << 32);
        Ref<GlTile>& mesh = meshes[key];
        if (mesh == nullptr) mesh = makeRef<GlTile>(type.texture, (float)type.textureScale, true, false, type.waterColor);
        return *mesh;
    }
    int addPoint(GlTile& mesh, int x, int y, Point at, const CornerColors& corners, bool clear) const {
        const Normal normal = normalAt(x, y, at);
        const uint32_t color = colorAt(corners, at);
        return mesh.addVertex((x << 7) + at.x, heightAt(heights, x, y, at), (y << 7) + at.y, normal.x, normal.y, normal.z, (int)(clear ? color & ~0xFFu : color), 0.0f);
    }

    void splitUnderlay(int x, int y);
    void addUnderlay(int x, int y, const std::vector<std::vector<int>>& materials);
    void addOverlay(int x, int y);
    void addFadingNeighbors(int x, int y);
    int polygonsLitAt(const Light& light, int x, int y, const Polygon* (&polygons)[2], int& rotation) const;
};

// Splits it from one corner to the other so that fewer different grounds are across
void Builder::splitUnderlay(int x, int y) {
    const auto same = [&](int dx, int dy) { return ground.underlay[x + dx][y + dy] == ground.underlay[x][y] ? 1 : -1; };
    const int south = same(0, -1), east = same(1, 0), north = same(0, 1), west = same(-1, 0);
    const int southWest = same(-1, -1) + south + west, southEast = same(1, -1) + south + east;
    const int northEast = same(1, 1) + north + east, northWest = same(-1, 1) + north + west;
    ground.rotation[x][y] = std::abs(southEast - northWest) <= std::abs(southWest - northEast) ? 0 : 1;
}

void Builder::addUnderlays() {
    // Of each corner of the tiles: the texture and its scale, in one number
    std::vector<std::vector<int>> materials(SIZE + 1, std::vector<int>(SIZE + 1));
    for (int x = 1; x < SIZE; x++) {
        for (int y = 1; y < SIZE; y++) {
            for (const uint8_t id : {ground.underlay[x][y], ground.underlay[x - 1][y], ground.underlay[x][y - 1], ground.underlay[x - 1][y - 1]}) {
                if (id == 0) continue;
                const Ref<FluType> type = FluTypeList::get(id - 1);
                materials[x][y] = ((type->texture + 1) << 16) + type->textureScale;
                break;
            }
        }
    }
    for (int x = 1; x < SIZE - 1; x++) {
        for (int y = 1; y < SIZE - 1; y++) {
            if (ground.underlay[x][y] != 0) addUnderlay(x, y, materials);
        }
    }
}

void Builder::addUnderlay(int x, int y, const std::vector<std::vector<int>>& materials) {
    const bool isWhole = ground.overlay[x][y] == 0;
    const int shape = ground.shape[x][y];
    const Polygon& polygon = isWhole ? OVERLAY[0] : UNDERLAY[shape];
    if (polygon.empty()) return;
    if (isWhole) splitUnderlay(x, y);
    const int water = underwater ? SceneGraph::tileWaterData[x][y] : 0;
    const float clearDepth = (float)(underwater ? ushr(water, 24) << 3 : 128);  // how deep one can see

    // Each texture is drawn over all of the tile, but only seen at its own corners, and at those after it.
    const int material[] = {materials[x][y], materials[x + 1][y], materials[x + 1][y + 1], materials[x][y + 1]};
    const int cornerX[] = {x, x + 1, x + 1, x}, cornerY[] = {y, y, y + 1, y + 1};
    for (int i = 0; i < 4; i++) {
        if (std::find(material, material + i, material[i]) != material + i) continue;
        const int texture = (material[i] >> 16) - 1;
        Ref<GlTile>& mesh = meshes[(int64_t)material[i] << 32 | (water & 0xFFFFFF)];
        if (mesh == nullptr) mesh = makeRef<GlTile>(texture, (float)(material[i] & 0xFFFF), false, underwater, water & 0xFFFFFF);
        uint32_t corner[4];
        for (int j = 0; j < 4; j++) {
            const int rgb = rgbOf(texture, colors.underlay[cornerX[j]][cornerY[j]], colors.light[cornerX[j]][cornerY[j]]);
            corner[j] = (uint32_t)rgb << 8 | (material[i] <= material[j] ? 0xFF : 0);
        }
        const CornerColors corners = {corner[0], corner[1], corner[2], corner[3]};
        Array<int> indices((int)polygon.size());
        for (int j = 0; j < indices.length(); j++) {
            const Point at = turned(polygon[j], ground.rotation[x][y]);
            const bool isOnShore = underwater && !isWhole && UNDERLAY_TOUCHES[shape][j];
            const int surface = underwater ? heightAt(SceneGraph::surfaceTileHeights[0], x, y, at) : 0;
            const int height = isOnShore ? surface : heightAt(heights, x, y, at);
            const Normal normal = normalAt(x, y, at);
            indices[j] = mesh->addVertex((x << 7) + at.x, height, (y << 7) + at.y, normal.x, normal.y, normal.z, (int)colorAt(corners, at),
                                         underwater ? (float)(height - surface) / clearDepth : 0.0f);
        }
        mesh->addFace(SceneGraph::getRenderLevel(y, x, level), x, y, indices, nullptr, false);
    }
}

void Builder::addOverlays() {
    for (int x = 1; x < SIZE - 1; x++) {
        for (int y = 1; y < SIZE - 1; y++) {
            const int overlay = ground.overlay[x][y];
            if (overlay != 0) {
                if (FloTypeList::get(overlay - 1)->baseColor == -1) continue;
                addOverlay(x, y);
            }
            if (ground.underlay[x][y] != 0 || (overlay != 0 && ground.shape[x][y] == 0)) addFadingNeighbors(x, y);
        }
    }
}

void Builder::addOverlay(int x, int y) {
    const Ref<FloType> type = FloTypeList::get(ground.overlay[x][y] - 1);
    const int shape = ground.shape[x][y], rotation = ground.rotation[x][y];
    GlTile& mesh = meshOf(*type);
    const CornerColors corners = colorsOf(*type, x, y);
    Array<int> indices((int)OVERLAY[shape].size());
    for (int i = 0; i < indices.length(); i++) indices[i] = addPoint(mesh, x, y, turned(OVERLAY[shape][i], rotation), corners, false);
    Array<int> fading;
    if (ground.underlay[x][y] != 0 && type->blendTexture && shape != 0) {
        const Fade& fade = FADES[shape];
        int points[3];
        for (size_t i = 0; i < fade.points.size(); i++) points[i] = addPoint(mesh, x, y, turned(fade.points[i], rotation), corners, true);
        fading = Array<int>((int)std::strlen(fade.triangles));
        for (int i = 0; i < fading.length(); i++) {
            const char at = fade.triangles[i];
            fading[i] = at >= 'A' ? points[at - 'A'] : indices[at - '0'];
        }
    }
    mesh.addFace(SceneGraph::getRenderLevel(y, x, level), x, y, indices, fading, false);
}

// Some overlays go on a little over the tiles next to them.
void Builder::addFadingNeighbors(int x, int y) {
    const int own = ground.overlay[x][y];
    std::vector<int> found;
    // Its overlay if that can go on over this tile, or 0
    const auto fadingAt = [&](int atX, int atY) {
        const int id = ground.overlay[atX][atY];
        if (id == 0 || id == own) return 0;
        const Ref<FloType> type = FloTypeList::get(id - 1);
        return type->blendTexture && type->baseColor != -1 ? id : 0;
    };
    const auto add = [&](int id) {
        if (id != 0 && std::find(found.begin(), found.end(), id) == found.end()) found.push_back(id);
    };
    // side: 0 for the neighbour's north side, and on to the west, south and east
    const auto edgeAt = [&](int atX, int atY, int side) { return SHAPE_EDGES[ground.shape[atX][atY]][(ground.rotation[atX][atY] + side) & 3]; };
    enum { ITS_NORTH, ITS_WEST, ITS_SOUTH, ITS_EAST };

    // A tile that only touches a corner, unless its overlay doesn't get there
    const auto diagonal = [&](int atX, int atY, int endsThere, int startsThere) {
        const int id = fadingAt(atX, atY);
        if (id == 0 || (EDGES[edgeAt(atX, atY, endsThere)].last && EDGES[edgeAt(atX, atY, startsThere)].first)) return 0;
        add(id);
        return id;
    };
    const int northWest = diagonal(x - 1, y + 1, ITS_EAST, ITS_SOUTH), southWest = diagonal(x - 1, y - 1, ITS_NORTH, ITS_EAST);
    const int southEast = diagonal(x + 1, y - 1, ITS_WEST, ITS_NORTH), northEast = diagonal(x + 1, y + 1, ITS_SOUTH, ITS_WEST);

    struct Next { int id, edge; };
    const auto next = [&](int atX, int atY, int side) {
        const Next there = {fadingAt(atX, atY), edgeAt(atX, atY, side)};
        add(there.id);
        return there;
    };
    const Next north = next(x, y + 1, ITS_SOUTH), west = next(x - 1, y, ITS_EAST), south = next(x, y - 1, ITS_NORTH), east = next(x + 1, y, ITS_WEST);

    for (const int id : found) {
        const Ref<FloType> type = FloTypeList::get(id - 1);
        GlTile& mesh = meshOf(*type);
        const CornerColors corners = colorsOf(*type, x, y);
        const auto point = [&](int atX, int atY, bool clear) { return addPoint(mesh, x, y, {atX, atY}, corners, clear); };
        const Edge& atNorth = EDGES[north.id == id ? north.edge : 0];
        const Edge& atWest = EDGES[west.id == id ? west.edge : 0];
        const Edge& atSouth = EDGES[south.id == id ? south.edge : 0];
        const Edge& atEast = EDGES[east.id == id ? east.edge : 0];

        // A fan of triangles around the middle, where nothing of it is left
        std::vector<int> fan = {point(64, 64, true)};
        const int atNorthWest = point(0, 128, id != northWest && atWest.first && atNorth.last);
        const int atNorthEast = point(128, 128, id != northEast && atNorth.first && atEast.last);
        const int atSouthWest = point(0, 0, id != southWest && atSouth.first && atWest.last);
        const int atSouthEast = point(128, 0, id != southEast && atEast.first && atSouth.last);
        fan.push_back(atNorthEast);
        if (atNorth.hasMiddle) fan.push_back(point(64, 128, atNorth.middle));
        fan.push_back(atNorthWest);
        if (atWest.hasMiddle) fan.push_back(point(0, 64, atWest.middle));
        fan.push_back(atSouthWest);
        if (atSouth.hasMiddle) fan.push_back(point(64, 0, atSouth.middle));
        fan.push_back(atSouthEast);
        if (atEast.hasMiddle) fan.push_back(point(128, 64, atEast.middle));
        fan.push_back(atNorthEast);
        Array<int> indices((int)fan.size());
        std::copy(fan.begin(), fan.end(), indices.begin());
        mesh.addFace(SceneGraph::getRenderLevel(y, x, level), x, y, indices, nullptr, true);
    }
}

std::vector<Ref<GlTile>> Builder::takeMeshes() {
    std::vector<Ref<GlTile>> result;
    for (const Meshes::value_type& mesh : meshes) {
        mesh.second->upload();
        result.push_back(mesh.second);
    }
    meshes.clear();
    return result;
}

// The parts of a tile that a lamp shines on, and which way they are turned. Gives their number.
int Builder::polygonsLitAt(const Light& light, int x, int y, const Polygon* (&polygons)[2], int& rotation) const {
    const int underlay = ground.underlay[x][y], overlay = ground.overlay[x][y], shape = ground.shape[x][y];
    rotation = ground.rotation[x][y];
    if (underlay == 0 && overlay == 0) return 0;
    const bool isOverlayDrawn = overlay != 0 && FloTypeList::get(overlay - 1)->baseColor != -1;
    if (underlay == 0) {
        if (!isOverlayDrawn) return 0;
        if (shape != 0) {
            polygons[0] = &OVERLAY[shape];
            return 1;
        }
    } else if (overlay != 0 && !isOverlayDrawn) {
        polygons[0] = &UNDERLAY[shape];
        return 1;
    }
    const int64_t scenery = SceneGraph::getKey(level, MapLocs::SCENERY, x, y);
    if (scenery != 0 && ((int)(scenery >> 14) & 63) == LocType::WALL_DIAGONAL) {
        // Only the side of the wall that the light gets to
        const auto isLit = [&](int atX, int atY) {
            const int row = atY - (light.y >> 7) + light.radius;
            if (atY < 0 || atY >= SIZE || row < 0 || row > light.radius * 2) return false;
            const int first = (light.x >> 7) - light.radius + (light.spanProfile[row] >> 8), end = first + (light.spanProfile[row] & 0xFF);
            return atY == y ? atX >= std::max(first, 0) && atX < std::min(end, (int)SIZE) : atX > first && atX < end;
        };
        const int step = ((int)(scenery >> 20) & 1) == 0 ? 1 : -1;  // north of the wall's west side, or south
        const bool west = isLit(x - 1, y) || isLit(x, y + step), east = isLit(x + 1, y) || isLit(x, y - step);
        if (!west && !east) return 0;
        polygons[0] = &OVERLAY[west && east ? 0 : 1];
        if (!west || !east) rotation = step == 1 ? (west ? 1 : 3) : (west ? 0 : 2);
        return 1;
    }
    if (underlay != 0 && overlay != 0 && shape != 0) {
        polygons[0] = &UNDERLAY[shape];
        polygons[1] = &OVERLAY[shape];
        return 2;
    }
    polygons[0] = &OVERLAY[0];
    return 1;
}

void Builder::lightUp(Light& light) const {
    const Ref<LightMesh> mesh = makeRef<LightMesh>();
    const int firstX = (light.x >> 7) - light.radius, firstY = (light.y >> 7) - light.radius;
    for (int row = std::max(-firstY, 0); row <= light.radius * 2 && firstY + row < SIZE; row++) {
        const int y = firstY + row, from = firstX + (light.spanProfile[row] >> 8), end = from + (light.spanProfile[row] & 0xFF);
        for (int x = std::max(from, 0); x < std::min(end, (int)SIZE); x++) {
            const Polygon* polygons[2];
            int rotation;
            const int count = polygonsLitAt(light, x, y, polygons, rotation);
            for (int i = 0; i < count; i++) {
                std::vector<int> indices;
                for (const Point& point : *polygons[i]) {
                    const Point at = turned(point, rotation);
                    const Normal normal = normalAt(x, y, at);
                    indices.push_back(mesh->addVertex(light, (x << 7) + at.x, heightAt(heights, x, y, at), (y << 7) + at.y, normal.x, normal.y, normal.z));
                }
                mesh->addFan(indices);
            }
        }
    }
    if (mesh->isEmpty()) return;
    mesh->upload();
    light.mesh = mesh;
}

} // namespace

void buildGroundMeshes(GroundLevel& ground, const GroundColors& colors, int level, bool underwater) {
    const std::unique_ptr<Builder> builder(new Builder(ground, colors, level, underwater));
    builder->addUnderlays();
    std::vector<Ref<GlTile>> meshes = builder->takeMeshes();
    if (!underwater) {
        builder->addOverlays();
        const std::vector<Ref<GlTile>> overlays = builder->takeMeshes();
        meshes.insert(meshes.end(), overlays.begin(), overlays.end());
    }
    Array<Ref<GlTile>>& to = SceneGraph::meshes[level];
    to = Array<Ref<GlTile>>((int)meshes.size());
    std::copy(meshes.begin(), meshes.end(), to.begin());
    if (underwater) return;
    for (int i = 0; i < LightingManager::lightCount; i++) {
        Light& light = *LightingManager::lights[i];
        if (light.level == level) builder->lightUp(light);
    }
}

} // namespace rt4
