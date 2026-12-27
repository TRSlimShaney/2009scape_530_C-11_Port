#ifndef RT4_MAPLIST_H
#define RT4_MAPLIST_H

#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Client;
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
    Client& client_;


public:
    explicit MapList(Client& client);

    std::vector<MapInfo> maps;  // they stay where they are, once read
    Borrowed<Js5> archive;
    UniqueArray<Ref<SoftwareSprite>> icons;

    void init(ArrayView<const Ref<SoftwareSprite>> icons, Js5& archive);

    // null if there is none
    const MapInfo* find(const Text& group);
    const MapInfo* findAt(int x, int y);  // the first with that tile
    bool shows(const Text& group, int x, int y);

    bool isIconHidden(int icon);
    void toggleIcon(int icon);

private:
    std::vector<bool> hiddenIcons;
};

} // namespace rt4

#endif
