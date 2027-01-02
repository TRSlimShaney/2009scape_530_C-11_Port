#include "ui/WorldMap.h"

#include <algorithm>
#include <cmath>

#include "cache/ByteReader.h"
#include "cache/Js5.h"
#include "cache/Js5GroupReader.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "client/MemoryMeter.h"
#include "core/Arithmetic.h"
#include "core/IntUtils.h"
#include "core/LocalizedText.h"
#include "core/MemoryUse.h"
#include "core/Object.h"
#include "core/Random.h"
#include "graphics/ChipPainter.h"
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
#include "world/SmoothMotion.h"

namespace rt4 {


namespace {

const struct { int percent; float zoom; } ZOOMS[] = {{37, 3}, {50, 4}, {75, 6}, {100, 8}, {200, 16}};

// Of a percentage, or otherwise if it isn't one of those
float zoomOf(int percent, float otherwise) {
    for (const auto& level : ZOOMS) if (level.percent == percent) return level.zoom;
    return otherwise;
}

} // namespace

// ---- Which map ---------------------------------------------------------------------------------

WorldMap::WorldMap(Client& client) : client_(client) {}
WorldMap::~WorldMap() = default;

void WorldMap::open(const Text& group) {
    clear(false);
    current = client_.maps.find(group);
}

void WorldMap::clear(bool isComingBack) {
    s_closedMap = isComingBack && current != nullptr ? current->group : Text();
    component = nullptr;
    current = nullptr;
    loadPercentage = 0;
    tiles.reset();
    s_files.reset();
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
    client_.setState(Client::LOADING_MAP);
}

void WorldMap::read(const char* file, void (*use)(WorldMapTiles& tiles, ByteReader& data)) {
    Js5& archive = *client_.maps.archive;
    if (s_files != nullptr) {
        s_files->open(archive.getFileId(archive.getGroupId(current->group), file));
        use(*tiles, *s_files);
    } else {
        ByteReader data(archive.fetchFile(current->group, file));
        use(*tiles, data);
    }
}

// The percentages are also the steps.
void WorldMap::load() {
    enum { FETCHED = 10, STARTED = 20, GROUND = 30, LOWER = 40, UPPER = 50, LOCS = 60, LABELS = 70, FONT = 3, DONE = 100 };
    if (current == nullptr) return;
    if (loadPercentage < FETCHED) {
        if (!client_.maps.archive->isGroupReady(current->group)) {
            loadPercentage = client_.maps.archive->getPercentageComplete(current->group) / 10;
            return;
        }
        client_.clearScene();
        loadPercentage = FETCHED;
    }
    bool isLong = false;
    if (loadPercentage == FETCHED) {
        start();
        s_files = client_.maps.archive->readerOf(client_.maps.archive->getGroupId(current->group));
        loadPercentage = STARTED;
        return;
    } else if (loadPercentage == STARTED) {
        read("underlay", [](WorldMapTiles& to, ByteReader& data) { to.readGround(data); });
        loadPercentage = GROUND;
        isLong = true;
    } else if (loadPercentage == GROUND) {
        read("overlay", [](WorldMapTiles& to, ByteReader& data) { to.readOverlays(data, false); });
        loadPercentage = LOWER;
    } else if (loadPercentage == LOWER) {
        read("overlay2", [](WorldMapTiles& to, ByteReader& data) { to.readOverlays(data, true); });
        loadPercentage = UPPER;
    } else if (loadPercentage == UPPER) {
        read("loc", [](WorldMapTiles& to, ByteReader& data) { to.readLocs(data); });
        s_files.reset();
        loadPercentage = LOCS;
        isLong = true;
    } else if (loadPercentage == LOCS) {
        const Text group = current->group + "_labels";
        if (client_.maps.archive->getGroupId(group) != -1) {
            if (!client_.maps.archive->isGroupReady(group)) return;
            labels = MapLabel::load(group, *client_.maps.archive);
        }
        loadPercentage = LABELS;
    } else {
        const int font = (loadPercentage - LABELS) / FONT;
        fonts.load(font);
        loadPercentage = font == WorldMapFonts::COUNT - 1 ? DONE : loadPercentage + FONT;
        isLong = true;
    }
    if (isLong) ClientProt::ping(client_, true);
    client_.resetTimer();
}

void WorldMap::start() {
    const MapInfo::Area& bounds = current->bounds;
    originX = bounds.minX & ~63;
    originY = bounds.minY & ~63;
    width = (bounds.maxX & ~63) + 64 - originX;
    length = (bounds.maxY & ~63) + 64 - originY;
    zoom = targetZoom = zoomOf(current->defaultZoom, 8);
    // It opens at the player (more or less), if they are on it
    const int x = client_.camera.originX + (client_.players.self->xFine >> 7) - originX + truncToInt(randomDouble() * 10.0) - 5;
    const int y = originY + length - 1 - client_.camera.originY - (client_.players.self->yFine >> 7) + truncToInt(randomDouble() * 10.0) - 5;
    if (x >= 0 && x < width && y >= 0 && y < length) moveTo(x, y);
    else moveTo(current->startX * 64 - originX, originY + length - current->startY * 64 - 1);
    tiles.reset(new WorldMapTiles(client_, originX, originY, width, length, current->background));
}

// ---- What of it --------------------------------------------------------------------------------

void WorldMap::stopPanning() { panX = panY = -1; }

void WorldMap::keepInside() {
    const int x = ints::clamp(viewX, 0, width), y = ints::clamp(viewY, 0, length);
    if (x != viewX || y != viewY) stopPanning();
    viewX = x;
    viewY = y;
    if (viewX == width) partX = 0;
    if (viewY == length) partY = 0;
}

void WorldMap::moveTo(int x, int y) {
    stopPanning();
    viewX = x;
    viewY = y;
    partX = partY = 0;
    keepInside();
}

void WorldMap::moveExactly(double x, double y) {
    const double insideX = std::min(std::max(x, 0.0), (double)width), insideY = std::min(std::max(y, 0.0), (double)length);
    moveTo((int)insideX, (int)insideY);
    partX = insideX - viewX;
    partY = insideY - viewY;
}

void WorldMap::moveAtOnce(double byX, double byY) {
    const double fromX = exactX(), fromY = exactY();
    moveExactly(fromX + byX, fromY + byY);
    beforeX += exactX() - fromX;
    beforeY += exactY() - fromY;
}

void WorldMap::beforeStep() {
    beforeX = exactX();
    beforeY = exactY();
}

bool WorldMap::placeOf(double x, double y, int& onMapX, int& onMapY) const {
    if (loadPercentage < 100 || scaleX == 0) return false;
    onMapX = (int)std::floor((x - originX - shownX) * scaleX + 0.5) - shiftX;
    onMapY = (int)std::floor((originY + length - y - shownY) * scaleY + 0.5) - shiftY;
    return true;
}

void WorldMap::moveToPlaceOnOverview(int x, int y, int width, int height) {
    moveTo(divide(client_.worldMap.width * x, width), divide(length * y, height));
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

void drawLoadingBar(Client& client, int x, int y, int width, int height, int percentage) {
    const int COLOR = 0x8C1111, middle = x + width / 2, top = y + height / 2 - 38, done = percentage * 3;
    Raster::fillRect(client, x, y, width, height, 0);
    Raster::drawRect(client, middle - 152, top, 304, 34, COLOR);
    Raster::drawRect(client, middle - 151, top + 1, 302, 32, 0);
    Raster::fillRect(client, middle - 150, top + 2, done, 30, COLOR);
    Raster::fillRect(client, middle - 150 + done, top + 2, 300 - done, 30, 0);
    client.fonts.b12Full->renderCenter(client, LocalizedText::of(Phrase::LOADINGDOTDOTDOT), middle, top + 20, 0xFFFFFF, -1);
}

void drawStatistics(Client& client, int right, int bottom) {
    const bool isCounted = MemoryUse::isCounted();  // not in the original: what a console would need
    const int64_t used = isCounted ? client.memoryMeter.now().total() : GameShell::USED_MEMORY;
    const int memory = (int)(used >> 20);
    const bool isHigh = isCounted ? used > MemoryMeter::room() : memory > 95;
    client.fonts.p12Full->renderRight(client, "FPS: " + Text::number(truncToInt(client.framesPerSecond)), right - 5, bottom - 8, 0xFFFF00, -1);
    client.fonts.p12Full->renderRight(client, "RAM: " + Text::number(memory) + " MB", right - 5, bottom - 23, isHigh ? 0xFF0000 : 0xFFFF00, -1);
}

} // namespace

void WorldMap::draw(int x, int y, int width, int height) {
    if (loadPercentage < 100) load();
    Raster::setClip(client_, x, y, x + width, y + height);
    if (loadPercentage < 100) {
        drawLoadingBar(client_, x, y, width, height, loadPercentage);
        return;
    }
    const int halfWidth = truncToInt((float)width / zoom), halfHeight = truncToInt((float)height / zoom);
    int middleX = viewX, middleY = viewY;
    shiftX = shiftY = 0;
    scaleX = (double)width / (halfWidth * 2);
    scaleY = (double)height / (halfHeight * 2);
    if (client_.smoothMotion.isOn()) {
        const double nowX = client_.smoothMotion.between(beforeX, exactX()), nowY = client_.smoothMotion.between(beforeY, exactY());
        middleX = (int)std::floor(nowX);
        middleY = (int)std::floor(nowY);
        shiftX = (int)((nowX - middleX) * scaleX + 0.5);
        shiftY = (int)((nowY - middleY) * scaleY + 0.5);
    }
    shownX = middleX - halfWidth;
    shownY = middleY - halfHeight;
    shownWidth = truncToInt((float)(width * 2) / zoom);
    shownHeight = truncToInt((float)(height * 2) / zoom);

    WorldMapDrawing::Area screen = {x, y, x + width, y + height};
    ChipPainter* const chip = client_.raster.chip();  // not in the original
    if (client_.gl.enabled || chip != nullptr) {
        if (s_picture == nullptr || s_picture->width != width || s_picture->height != height) s_picture = makeRef<SoftwareSprite>(width, height);
        if (chip == nullptr) client_.raster.setSize(s_picture->pixels, width, height);
        screen = WorldMapDrawing::Area{0, 0, width, height};
    }
    screen = WorldMapDrawing::Area{screen.left - shiftX, screen.top - shiftY, screen.right - shiftX, screen.bottom - shiftY};
    const auto drawMap = [&] {
        const WorldMapDrawing drawing(client_, *tiles, WorldMapDrawing::Area{shownX, shownY, middleX + halfWidth, middleY + halfHeight}, screen, shiftX > 0, shiftY > 0);
        drawing.drawTiles();
        drawing.drawIcons(highlightCount > 0 ? highlightedIcon : -1, highlightStrength() * 5);
        drawing.drawLabels(labels, fonts, zoom);
    };
    if (chip != nullptr) {
        {
            const SoftwareRaster::SavedTarget saved(client_.raster);
            s_picture->makeTarget(client_);
            drawMap();
        }
        s_picture->changed();
        s_picture->drawPixels(client_, x, y);
    } else {
        drawMap();
    }
    if (client_.gl.enabled) {
        client_.glRaster.drawPixels(s_picture->pixels, x, y, width, height);
        client_.raster.pixels = nullptr;
    }

    if (highlightCount > 0 && --highlightTime == 0) {
        highlightTime = 20;
        highlightCount--;
    }
    if (client_.cheats.displayFps) drawStatistics(client_, x + width, y + height);
}

void WorldMap::drawOverview(int x, int y, int width, int height) {
    Raster::setClip(client_, x, y, x + width, y + height);
    Raster::fillRect(client_, x, y, width, height, 0);
    if (loadPercentage < 100) return;
    if (s_overview == nullptr || s_overview->width != width || s_overview->height != height) {
        const Ref<SoftwareSprite> drawn = makeRef<SoftwareSprite>(width, height);
        client_.raster.setSize(drawn->pixels, width, height);
        WorldMapDrawing(client_, *tiles, WorldMapDrawing::Area{0, 0, client_.worldMap.width, length}, WorldMapDrawing::Area{0, 0, width, height}).drawTiles();
        s_overview = Sprite::forRenderer(client_, drawn);
        if (client_.gl.enabled) client_.raster.pixels = nullptr;
        else client_.raster.frameBuffer->makeTarget();
    }
    s_overview->drawPixels(client_, x, y);

    // The part that is shown large
    const int left = x + divide(width * shownX, client_.worldMap.width), top = y + divide(height * shownY, length);
    const int boxWidth = divide(width * shownWidth, client_.worldMap.width), boxHeight = divide(height * shownHeight, length);
    const int color = client_.game == 1 ? 0xFFFFFF : 0xFF0000;
    Raster::fillRectAlpha(client_, left, top, boxWidth, boxHeight, color, 128);
    Raster::drawRect(client_, left, top, boxWidth, boxHeight, color);

    if (highlightCount <= 0) return;
    for (const WorldMapTiles::Icon& icon : tiles->icons) {
        if (icon.id != highlightedIcon) continue;
        const int dotX = x + divide(width * icon.x, client_.worldMap.width), dotY = y + divide(height * icon.y, length);
        Raster::fillRectAlpha(client_, dotX - 2, dotY - 2, 4, 4, 0xFFFF00, highlightStrength() * 25);
    }
}

} // namespace rt4
