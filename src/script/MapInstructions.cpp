// The instructions about the world map and the camera.
#include <algorithm>

#include "config/MapElementList.h"
#include "script/ScriptRun.h"
#include "ui/Map.h"
#include "ui/MapList.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"

namespace rt4 {

namespace {

// Of a tile's number
int tileX(int tile) { return (tile >> 14) & 0x3FFF; }
int tileY(int tile) { return tile & 0x3FFF; }

// ---- The world map -----------------------------------------------------------------------------

void pushPair(ScriptRun& s, int first, int second) {
    s.push(first);
    s.push(second);
}

void pushLabel(ScriptRun& s, int label) {
    const bool isThere = label != -1;
    s.push(isThere ? WorldMap::labels->names[label].replaceAll("<br>", " ") : Text(""));
    s.push(isThere ? WorldMap::labels->getLabelSize(label) : 0);
}

const ScriptInstruction WORLD_MAP[] = {
    {5200, [](ScriptRun& s) { WorldMap::setTargetZoom(s.number()); }},
    {5201, [](ScriptRun& s) { s.push(WorldMap::getTargetZoom()); }},
    {5202, [](ScriptRun& s) { WorldMap::highlightMapElement(s.number()); }},
    {5203, [](ScriptRun& s) { WorldMap::panToLabelByPrefix(s.text()); }},
    {5204, [](ScriptRun& s) { s.push(WorldMap::getLabelTextByPrefix(s.text())); }},
    {5205, [](ScriptRun& s) { WorldMap::switchMap(s.text()); }},
    {5206, [](ScriptRun& s) {
        const int tile = s.number();
        const Ref<Map> map = MapList::getContainingSource(tileX(tile), tileY(tile));
        s.push(map == nullptr ? Text("") : map->group);
    }},
    {5207, [](ScriptRun& s) {
        const Ref<Map> map = MapList::get(s.text());
        s.push(map != nullptr && map->name != nullptr ? map->name : Text(""));
    }},
    {5208, [](ScriptRun& s) { pushPair(s, WorldMap::viewportWidth, WorldMap::viewportHeight); }},
    {5209, [](ScriptRun& s) { pushPair(s, WorldMap::originX + WorldMap::viewX, WorldMap::originY + WorldMap::length - WorldMap::viewY - 1); }},
    {5210, [](ScriptRun& s) {
        const Ref<Map> map = WorldMap::getCurrentMap();
        if (map == nullptr) pushPair(s, 0, 0);
        else pushPair(s, map->originX * 64, map->originY * 64);
    }},
    {5211, [](ScriptRun& s) {
        const Ref<Map> map = WorldMap::getCurrentMap();
        if (map == nullptr) pushPair(s, 0, 0);
        else pushPair(s, map->displayMaxZ - map->displayMinX, map->displayMinZ - map->displayMaxX);
    }},
    {5212, [](ScriptRun& s) { pushLabel(s, WorldMap::getFirstVisibleLabel()); }},
    {5213, [](ScriptRun& s) { pushLabel(s, WorldMap::getNextVisibleLabel()); }},
    {5214, [](ScriptRun& s) {
        const int tile = s.number();
        WorldMap::panToCoords(tileX(tile), tileY(tile));
    }},
    {5215, [](ScriptRun& s) {
        const int tile = s.number();
        s.pushFlag(MapList::shows(s.text(), tileX(tile), tileY(tile)));
    }},
    {5216, [](ScriptRun& s) { MapList::toggleMapVisibility(s.number()); }},
    {5217, [](ScriptRun& s) { s.pushFlag(MapList::isMapVisible(s.number())); }},
    {5218, [](ScriptRun& s) {
        const Ref<Map> map = WorldMap::getCurrentMap();
        s.push(map == nullptr ? -1 : map->defaultZoom);
    }},
    {5219, [](ScriptRun& s) { WorldMap::panToLabelByExactName(s.text()); }},
    {5220, [](ScriptRun& s) { s.pushFlag(WorldMap::loadPercentage == 100); }},
};

// ---- The camera --------------------------------------------------------------------------------

bool isPath(int index) { return index == 0 || index == 1; }

// A path is made of places to be at and to look at, by turns.
Camera::PathPoint pathPoint(int tile, int height) { return {tileX(tile) * 128, height, tileY(tile) * 128}; }

Camera::Goal goal(const int* n) { return {tileX(n[0]) - Camera::originX, tileY(n[0]) - Camera::originY, n[1], n[2], n[3]}; }

const ScriptInstruction CAMERA[] = {
    {5405, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        if (isPath(n[0])) Camera::paths[n[0]].assign(std::max(n[1], 0) * 2, Camera::PathPoint());
    }},
    {5406, [](ScriptRun& s) {
        const int* const n = s.numbers(7);  // (the last has no use)
        if (!isPath(n[0])) return;
        std::vector<Camera::PathPoint>& path = Camera::paths[n[0]];
        const int at = n[1] << 1;
        if (at < 0 || at >= (int)path.size()) return;
        path[at] = pathPoint(n[2], n[3]);
        path[at + 1] = pathPoint(n[4], n[5]);
    }},
    {5407, [](ScriptRun& s) {
        const int path = s.number();
        s.push(isPath(path) ? (int)Camera::paths[path].size() / 2 : 0);
    }},
    {5500, [](ScriptRun& s) { Camera::goTo(goal(s.numbers(4)), false); }},
    {5501, [](ScriptRun& s) { Camera::lookAt(goal(s.numbers(4))); }},
    {5502, [](ScriptRun& s) {
        const int* const n = s.numbers(6);
        if (!Camera::followPath(n[0], n[1], n[4], n[5], n[2], n[3])) throw jvm::RuntimeException();
    }},
    {5503, [](ScriptRun&) { Camera::release(); }},
    {5504, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        Camera::setAngles(n[0], n[1]);
    }},
    {5505, [](ScriptRun& s) { s.push(truncToInt(Camera::pitch)); }},
    {5506, [](ScriptRun& s) { s.push(truncToInt(Camera::yaw)); }},
};

} // namespace

void addMapInstructions(ScriptInstructions& to) {
    to.add(WORLD_MAP);
    to.add(CAMERA);
}

} // namespace rt4
