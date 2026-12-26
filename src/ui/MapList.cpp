#include "ui/MapList.h"

#include <algorithm>

#include "cache/Js5.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "graphics/SoftwareSprite.h"

namespace rt4 {

std::vector<MapInfo> MapList::maps;
Ref<Js5> MapList::archive;
UniqueArray<Ref<SoftwareSprite>> MapList::icons;
std::vector<bool> MapList::hiddenIcons;

MapInfo::MapInfo(Buffer& data) {
    group = data.gjstr();
    name = data.gjstr();
    startX = data.g2();
    startY = data.g2();
    background = data.g4();
    isUsed = data.g1() == 1;
    defaultZoom = data.g1();
    if (defaultZoom == 255) defaultZoom = 0;
    bounds = Area{12800, 12800, 0, 0};
    for (int left = data.g1(); left > 0; left--) {
        Area area;
        area.minX = data.g2();
        area.minY = data.g2();
        area.maxX = data.g2();
        area.maxY = data.g2();
        areas.push_back(area);
        bounds = Area{std::min(bounds.minX, area.minX), std::min(bounds.minY, area.minY), std::max(bounds.maxX, area.maxX), std::max(bounds.maxY, area.maxY)};
    }
}

bool MapInfo::contains(int x, int y) const {
    return std::any_of(areas.begin(), areas.end(), [x, y](const Area& area) { return area.contains(x, y); });
}

void MapList::init(ArrayView<const Ref<SoftwareSprite>> icons, const Ref<Js5>& archive) {
    MapList::archive = archive;
    MapList::icons = icons.clone();
    hiddenIcons.assign(icons.length(), false);
    maps.clear();
    const int group = archive->getGroupId("details");
    for (int file : archive->getFileIds(group)) {
        Buffer data(archive->fetchFile(group, file));
        maps.push_back(MapInfo(data));
    }
}

const MapInfo* MapList::find(const Text& group) {
    for (const MapInfo& map : maps) if (map.group == group) return &map;
    return nullptr;
}

const MapInfo* MapList::findAt(int x, int y) {
    for (const MapInfo& map : maps) if (map.isUsed && map.contains(x, y)) return &map;
    return nullptr;
}

bool MapList::shows(const Text& group, int x, int y) {
    for (const MapInfo& map : maps) if (map.isUsed && map.contains(x, y) && map.group.equalsIgnoreCase(group)) return true;
    return false;
}

bool MapList::isIconHidden(int icon) {
    return icon >= 0 && icon < (int)hiddenIcons.size() && hiddenIcons[icon];
}

void MapList::toggleIcon(int icon) {
    if (icon >= 0 && icon < (int)hiddenIcons.size()) hiddenIcons[icon] = !hiddenIcons[icon];
}

} // namespace rt4
