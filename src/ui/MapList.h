#ifndef RT4_MAPLIST_H
#define RT4_MAPLIST_H

#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Buffer;
class Js5;
class SoftwareSprite;

// One of the maps that the world map can show: a part of the world, or several
struct MapInfo {
    struct Area {
        int minX, minY, maxX, maxY;  // tiles

        bool contains(int x, int y) const { return x >= minX && x <= maxX && y >= minY && y <= maxY; }
    };

    Text group;  // its name in the cache
    Text name;
    int startX, startY;  // the square of 64 by 64 tiles that it opens at
    int background;      // or -1
    bool isUsed;
    int defaultZoom;  // percent
    std::vector<Area> areas;
    Area bounds;  // all of them

    explicit MapInfo(Buffer& data);

    bool contains(int x, int y) const;
};

class MapList {
public:
    static std::vector<MapInfo> maps;  // they stay where they are, once read
    static Ref<Js5> archive;
    static UniqueArray<Ref<SoftwareSprite>> icons;

    static void init(ArrayView<const Ref<SoftwareSprite>> icons, const Ref<Js5>& archive);

    // null if there is none
    static const MapInfo* find(const Text& group);
    static const MapInfo* findAt(int x, int y);  // the first with that tile
    static bool shows(const Text& group, int x, int y);

    static bool isIconHidden(int icon);
    static void toggleIcon(int icon);

private:
    static std::vector<bool> hiddenIcons;
};

} // namespace rt4

#endif
