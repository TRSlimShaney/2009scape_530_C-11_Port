// The instructions about the world map and the camera.
#include <algorithm>
#include <vector>

#include "core/Arithmetic.h"
#include "client/Client.h"
#include "script/ScriptRun.h"
#include "core/Errors.h"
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
    s.push(isThere ? theClient().worldMap.labels[label].oneLine() : Text(""));
    s.push(isThere ? theClient().worldMap.labels[label].size() : 0);
}

const ScriptInstruction WORLD_MAP[] = {
    {5200, [](ScriptRun& s) { theClient().worldMap.setZoomPercent(s.number()); }},
    {5201, [](ScriptRun& s) { s.push(theClient().worldMap.zoomPercent()); }},
    {5202, [](ScriptRun& s) { theClient().worldMap.highlight(s.number()); }},
    {5203, [](ScriptRun& s) { theClient().worldMap.panToLabel(theClient().worldMap.findLabelStartingWith(s.text())); }},
    {5204, [](ScriptRun& s) {
        const int label = theClient().worldMap.findLabelStartingWith(s.text());
        s.push(label == -1 ? Text("") : theClient().worldMap.labels[label].oneLine());
    }},
    {5205, [](ScriptRun& s) { theClient().worldMap.open(s.text()); }},
    {5206, [](ScriptRun& s) {
        const int tile = s.number();
        const MapInfo* const map = theClient().maps.findAt(tileX(tile), tileY(tile));
        s.push(map == nullptr ? Text("") : map->group);
    }},
    {5207, [](ScriptRun& s) {
        const MapInfo* const map = theClient().maps.find(s.text());
        s.push(map != nullptr && map->name != nullptr ? map->name : Text(""));
    }},
    {5208, [](ScriptRun& s) { pushPair(s, theClient().worldMap.shownWidth, theClient().worldMap.shownHeight); }},
    {5209, [](ScriptRun& s) { pushPair(s, theClient().worldMap.originX + theClient().worldMap.viewX, theClient().worldMap.originY + theClient().worldMap.length - theClient().worldMap.viewY - 1); }},
    {5210, [](ScriptRun& s) {
        const MapInfo* const map = theClient().worldMap.current;
        if (map == nullptr) pushPair(s, 0, 0);
        else pushPair(s, map->startX * 64, map->startY * 64);
    }},
    {5211, [](ScriptRun& s) {
        const MapInfo* const map = theClient().worldMap.current;
        if (map == nullptr) pushPair(s, 0, 0);
        else pushPair(s, map->bounds.maxX - map->bounds.minX, map->bounds.maxY - map->bounds.minY);
    }},
    {5212, [](ScriptRun& s) { pushLabel(s, theClient().worldMap.firstListedLabel()); }},
    {5213, [](ScriptRun& s) { pushLabel(s, theClient().worldMap.nextListedLabel()); }},
    {5214, [](ScriptRun& s) {
        const int tile = s.number();
        theClient().worldMap.panTo(tileX(tile), tileY(tile));
    }},
    {5215, [](ScriptRun& s) {
        const int tile = s.number();
        s.pushFlag(theClient().maps.shows(s.text(), tileX(tile), tileY(tile)));
    }},
    {5216, [](ScriptRun& s) { theClient().maps.toggleIcon(s.number()); }},
    {5217, [](ScriptRun& s) { s.pushFlag(theClient().maps.isIconHidden(s.number())); }},
    {5218, [](ScriptRun& s) {
        const MapInfo* const map = theClient().worldMap.current;
        s.push(map == nullptr ? -1 : map->defaultZoom);
    }},
    {5219, [](ScriptRun& s) { theClient().worldMap.panToLabel(theClient().worldMap.findLabel(s.text())); }},
    {5220, [](ScriptRun& s) { s.pushFlag(theClient().worldMap.loadPercentage == 100); }},
};

// ---- The camera --------------------------------------------------------------------------------

bool isPath(int index) { return index == 0 || index == 1; }

// A path is made of places to be at and to look at, by turns.
Camera::PathPoint pathPoint(int tile, int height) { return {tileX(tile) * 128, height, tileY(tile) * 128}; }

Camera::Goal goal(const int* n) { return {tileX(n[0]) - theClient().camera.originX, tileY(n[0]) - theClient().camera.originY, n[1], n[2], n[3]}; }

const ScriptInstruction CAMERA[] = {
    {5405, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        if (isPath(n[0])) theClient().camera.paths[n[0]].assign(std::max(n[1], 0) * 2, Camera::PathPoint());
    }},
    {5406, [](ScriptRun& s) {
        const int* const n = s.numbers(7);  // (the last has no use)
        if (!isPath(n[0])) return;
        std::vector<Camera::PathPoint>& path = theClient().camera.paths[n[0]];
        const int at = n[1] << 1;
        if (at < 0 || at >= (int)path.size()) return;
        path[at] = pathPoint(n[2], n[3]);
        path[at + 1] = pathPoint(n[4], n[5]);
    }},
    {5407, [](ScriptRun& s) {
        const int path = s.number();
        s.push(isPath(path) ? (int)theClient().camera.paths[path].size() / 2 : 0);
    }},
    {5500, [](ScriptRun& s) { theClient().camera.goTo(goal(s.numbers(4)), false); }},
    {5501, [](ScriptRun& s) { theClient().camera.lookAt(goal(s.numbers(4))); }},
    {5502, [](ScriptRun& s) {
        const int* const n = s.numbers(6);
        if (!theClient().camera.followPath(n[0], n[1], n[4], n[5], n[2], n[3])) throw Error();
    }},
    {5503, [](ScriptRun&) { theClient().camera.release(); }},
    {5504, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        theClient().camera.setAngles(n[0], n[1]);
    }},
    {5505, [](ScriptRun& s) { s.push(truncToInt(theClient().camera.pitch)); }},
    {5506, [](ScriptRun& s) { s.push(truncToInt(theClient().camera.yaw)); }},
};

} // namespace

void addMapInstructions(ScriptInstructions& to) {
    to.add(WORLD_MAP);
    to.add(CAMERA);
}

} // namespace rt4
