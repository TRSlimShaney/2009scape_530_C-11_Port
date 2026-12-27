#include "ui/WorldMap.h"

#include "cache/Js5.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "core/LocalizedText.h"
#include "core/Object.h"
#include "core/Random.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "net/ClientProt.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/MapList.h"
#include "ui/WorldMapDrawing.h"
#include "ui/WorldMapTiles.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

Ref<Component> WorldMap::component;
const MapInfo* WorldMap::current = nullptr;
int WorldMap::loadPercentage = 0;
int WorldMap::originX = 0, WorldMap::originY = 0;
int WorldMap::width = 0, WorldMap::length = 0;
int WorldMap::viewX = 0, WorldMap::viewY = 0;
float WorldMap::zoom = 0, WorldMap::targetZoom = 0;
int WorldMap::panX = -1, WorldMap::panY = -1;
int WorldMap::shownX = 0, WorldMap::shownY = 0, WorldMap::shownWidth = 0, WorldMap::shownHeight = 0;
std::vector<MapLabel> WorldMap::labels;
std::unique_ptr<WorldMapTiles> WorldMap::tiles;
WorldMapFonts WorldMap::fonts;
int WorldMap::highlightedIcon = 0, WorldMap::highlightCount = 0, WorldMap::highlightTime = 0;
Text WorldMap::s_closedMap;
Ref<Sprite> WorldMap::s_overview;
Ref<SoftwareSprite> WorldMap::s_picture;
int WorldMap::s_nextLabel = 0;

namespace {

const struct { int percent; float zoom; } ZOOMS[] = {{37, 3}, {50, 4}, {75, 6}, {100, 8}, {200, 16}};

// Of a percentage, or otherwise if it isn't one of those
float zoomOf(int percent, float otherwise) {
    for (const auto& level : ZOOMS) if (level.percent == percent) return level.zoom;
    return otherwise;
}

Buffer read(const char* file) {
    return Buffer(MapList::archive->fetchFile(WorldMap::current->group, file));
}

} // namespace

// ---- Which map ---------------------------------------------------------------------------------

void WorldMap::open(const Text& group) {
    clear(false);
    current = MapList::find(group);
}

void WorldMap::clear(bool isComingBack) {
    s_closedMap = isComingBack && current != nullptr ? current->group : Text();
    component = nullptr;
    current = nullptr;
    loadPercentage = 0;
    tiles.reset();
    labels.clear();
    fonts = WorldMapFonts();
    s_overview = nullptr;
    s_picture = nullptr;
    stopPanning();
}

void WorldMap::comeBack() {
    if (s_closedMap.isMissing()) return;
    const Text group = s_closedMap;
    open(group);
}

void WorldMap::reset() {
    clear(false);
    Client::setState(Client::LOADING_MAP);
}

// The percentages are also the steps.
void WorldMap::load() {
    enum { FETCHED = 10, STARTED = 20, GROUND = 30, LOWER = 40, UPPER = 50, LOCS = 60, LABELS = 70, FONT = 3, DONE = 100 };
    if (current == nullptr) return;
    if (loadPercentage < FETCHED) {
        if (!MapList::archive->isGroupReady(current->group)) {
            loadPercentage = MapList::archive->getPercentageComplete(current->group) / 10;
            return;
        }
        Client::clearScene();
        loadPercentage = FETCHED;
    }
    bool isLong = false;
    if (loadPercentage == FETCHED) {
        start();
        loadPercentage = STARTED;
        return;
    } else if (loadPercentage == STARTED) {
        Buffer data = read("underlay");
        tiles->readGround(data);
        loadPercentage = GROUND;
        isLong = true;
    } else if (loadPercentage == GROUND) {
        Buffer data = read("overlay");
        tiles->readOverlays(data, false);
        loadPercentage = LOWER;
    } else if (loadPercentage == LOWER) {
        Buffer data = read("overlay2");
        tiles->readOverlays(data, true);
        loadPercentage = UPPER;
    } else if (loadPercentage == UPPER) {
        Buffer data = read("loc");
        tiles->readLocs(data);
        loadPercentage = LOCS;
        isLong = true;
    } else if (loadPercentage == LOCS) {
        const Text group = current->group + "_labels";
        if (MapList::archive->getGroupId(group) != -1) {
            if (!MapList::archive->isGroupReady(group)) return;
            labels = MapLabel::load(group, *MapList::archive);
        }
        loadPercentage = LABELS;
    } else {
        const int font = (loadPercentage - LABELS) / FONT;
        fonts.load(font);
        loadPercentage = font == WorldMapFonts::COUNT - 1 ? DONE : loadPercentage + FONT;
        isLong = true;
    }
    if (isLong) ClientProt::ping(true);
    GameShell::resetTimer();
}

void WorldMap::start() {
    const MapInfo::Area& bounds = current->bounds;
    originX = bounds.minX & ~63;
    originY = bounds.minY & ~63;
    width = (bounds.maxX & ~63) + 64 - originX;
    length = (bounds.maxY & ~63) + 64 - originY;
    zoom = targetZoom = zoomOf(current->defaultZoom, 8);
    // It opens at the player (more or less), if they are on it
    const int x = theClient().camera.originX + (theClient().players.self->xFine >> 7) - originX + truncToInt(randomDouble() * 10.0) - 5;
    const int y = originY + length - 1 - theClient().camera.originY - (theClient().players.self->yFine >> 7) + truncToInt(randomDouble() * 10.0) - 5;
    if (x >= 0 && x < width && y >= 0 && y < length) moveTo(x, y);
    else moveTo(current->startX * 64 - originX, originY + length - current->startY * 64 - 1);
    tiles.reset(new WorldMapTiles(originX, originY, width, length, current->background));
}

// ---- What of it --------------------------------------------------------------------------------

void WorldMap::stopPanning() { panX = panY = -1; }

void WorldMap::keepInside() {
    const int x = ints::clamp(viewX, 0, width), y = ints::clamp(viewY, 0, length);
    if (x != viewX || y != viewY) stopPanning();
    viewX = x;
    viewY = y;
}

void WorldMap::moveTo(int x, int y) {
    stopPanning();
    viewX = x;
    viewY = y;
    keepInside();
}

void WorldMap::moveToPlaceOnOverview(int x, int y, int width, int height) {
    moveTo(divide(WorldMap::width * x, width), divide(length * y, height));
}

void WorldMap::panTo(int x, int y) {
    // So that nothing outside of the map comes into view
    const int halfWidth = truncToInt((float)component->width / zoom), halfHeight = truncToInt((float)component->height / zoom);
    const int mapX = x - originX, mapY = originY + length - y - 1;
    panX = mapX + halfWidth > width ? width - halfWidth : mapX < halfWidth ? halfWidth : mapX;
    panY = mapY + halfHeight > length ? length - halfHeight : mapY < halfHeight ? halfHeight : mapY;
}

int WorldMap::zoomPercent() {
    for (const auto& level : ZOOMS) if (level.zoom == targetZoom) return level.percent;
    return 200;
}

void WorldMap::setZoomPercent(int percent) {
    stopPanning();
    targetZoom = zoomOf(percent, targetZoom);
}

void WorldMap::update() {
    if (zoom != targetZoom) {
        const bool isGrowing = zoom < targetZoom;
        const double step = (double)zoom / 30.0;
        zoom = (float)(isGrowing ? (double)zoom + step : (double)zoom - step);
        if (isGrowing ? zoom > targetZoom : zoom < targetZoom) zoom = targetZoom;
        keepInside();
    }
    if (panX == -1 || panY == -1) return;
    const auto stepOf = [](int distance) { return distance == 2 ? 2 : distance >> 4; };
    const int dx = stepOf(panX - viewX), dy = stepOf(panY - viewY);
    viewX += dx;
    viewY += dy;
    if (dx == 0 && dy == 0) stopPanning();
    keepInside();
}

void WorldMap::highlight(int icon) {
    highlightedIcon = icon;
    highlightTime = 20;
    highlightCount = 3;
}

int WorldMap::highlightStrength() { return highlightTime > 10 ? 20 - highlightTime : highlightTime; }

// ---- Labels ------------------------------------------------------------------------------------

int WorldMap::findLabel(const Text& name) {
    if (name.length() == 0) return -1;
    for (size_t i = 0; i < labels.size(); i++) if (labels[i].oneLine() == name) return (int)i;
    return -1;
}

int WorldMap::findLabelStartingWith(const Text& start) {
    if (start.length() == 0) return -1;
    for (size_t i = 0; i < labels.size(); i++) if (labels[i].oneLine().startsWithIgnoreCase(start)) return (int)i;
    return -1;
}

int WorldMap::firstListedLabel() {
    s_nextLabel = 0;
    return nextListedLabel();
}

int WorldMap::nextListedLabel() {
    while (s_nextLabel < (int)labels.size()) {
        const int label = s_nextLabel++;
        if (labels[label].isListed()) return label;
    }
    return -1;
}

void WorldMap::panToLabel(int label) {
    if (label != -1) panTo(labels[label].x, labels[label].y);
}

// ---- Drawing -----------------------------------------------------------------------------------

namespace {

void drawLoadingBar(int x, int y, int width, int height, int percentage) {
    const int COLOR = 0x8C1111, middle = x + width / 2, top = y + height / 2 - 38, done = percentage * 3;
    Raster::fillRect(x, y, width, height, 0);
    Raster::drawRect(middle - 152, top, 304, 34, COLOR);
    Raster::drawRect(middle - 151, top + 1, 302, 32, 0);
    Raster::fillRect(middle - 150, top + 2, done, 30, COLOR);
    Raster::fillRect(middle - 150 + done, top + 2, 300 - done, 30, 0);
    Fonts::b12Full->renderCenter(LocalizedText::of(Phrase::LOADINGDOTDOTDOT), middle, top + 20, 0xFFFFFF, -1);
}

void drawStatistics(int right, int bottom) {
    const int memory = GameShell::USED_MEMORY / 1024 / 1024;
    Fonts::p12Full->renderRight("FPS: " + Text::number(truncToInt(GameShell::framesPerSecond)), right - 5, bottom - 8, 0xFFFF00, -1);
    Fonts::p12Full->renderRight("RAM: " + Text::number(memory) + " MB", right - 5, bottom - 23, memory > 95 ? 0xFF0000 : 0xFFFF00, -1);
}

} // namespace

void WorldMap::draw(int x, int y, int width, int height) {
    if (loadPercentage < 100) load();
    Raster::setClip(x, y, x + width, y + height);
    if (loadPercentage < 100) {
        drawLoadingBar(x, y, width, height, loadPercentage);
        return;
    }
    const int halfWidth = truncToInt((float)width / zoom), halfHeight = truncToInt((float)height / zoom);
    shownX = viewX - halfWidth;
    shownY = viewY - halfHeight;
    shownWidth = truncToInt((float)(width * 2) / zoom);
    shownHeight = truncToInt((float)(height * 2) / zoom);

    WorldMapDrawing::Area screen = {x, y, x + width, y + height};
    if (GlRenderer::enabled) {
        if (s_picture == nullptr || s_picture->width != width || s_picture->height != height) s_picture = makeRef<SoftwareSprite>(width, height);
        SoftwareRaster::setSize(s_picture->pixels, width, height);
        screen = WorldMapDrawing::Area{0, 0, width, height};
    }
    const WorldMapDrawing drawing(*tiles, WorldMapDrawing::Area{shownX, shownY, viewX + halfWidth, viewY + halfHeight}, screen);
    drawing.drawTiles();
    drawing.drawIcons(highlightCount > 0 ? highlightedIcon : -1, highlightStrength() * 5);
    drawing.drawLabels(labels, fonts, zoom);
    if (GlRenderer::enabled) {
        GlRaster::drawPixels(s_picture->pixels, x, y, width, height);
        SoftwareRaster::pixels = nullptr;
    }

    if (highlightCount > 0 && --highlightTime == 0) {
        highlightTime = 20;
        highlightCount--;
    }
    if (Cheat::displayFps) drawStatistics(x + width, y + height);
}

void WorldMap::drawOverview(int x, int y, int width, int height) {
    Raster::setClip(x, y, x + width, y + height);
    Raster::fillRect(x, y, width, height, 0);
    if (loadPercentage < 100) return;
    if (s_overview == nullptr || s_overview->width != width || s_overview->height != height) {
        const Ref<SoftwareSprite> drawn = makeRef<SoftwareSprite>(width, height);
        SoftwareRaster::setSize(drawn->pixels, width, height);
        WorldMapDrawing(*tiles, WorldMapDrawing::Area{0, 0, WorldMap::width, length}, WorldMapDrawing::Area{0, 0, width, height}).drawTiles();
        s_overview = Sprite::forRenderer(drawn);
        if (GlRenderer::enabled) SoftwareRaster::pixels = nullptr;
        else SoftwareRaster::frameBuffer->makeTarget();
    }
    s_overview->drawPixels(x, y);

    // The part that is shown large
    const int left = x + divide(width * shownX, WorldMap::width), top = y + divide(height * shownY, length);
    const int boxWidth = divide(width * shownWidth, WorldMap::width), boxHeight = divide(height * shownHeight, length);
    const int color = Client::game == 1 ? 0xFFFFFF : 0xFF0000;
    Raster::fillRectAlpha(left, top, boxWidth, boxHeight, color, 128);
    Raster::drawRect(left, top, boxWidth, boxHeight, color);

    if (highlightCount <= 0) return;
    for (const WorldMapTiles::Icon& icon : tiles->icons) {
        if (icon.id != highlightedIcon) continue;
        const int dotX = x + divide(width * icon.x, WorldMap::width), dotY = y + divide(height * icon.y, length);
        Raster::fillRectAlpha(dotX - 2, dotY - 2, 4, 4, 0xFFFF00, highlightStrength() * 25);
    }
}

} // namespace rt4
