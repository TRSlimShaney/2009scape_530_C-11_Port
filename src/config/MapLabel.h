#ifndef RT4_MAPLABEL_H
#define RT4_MAPLABEL_H

#include <vector>

#include "core/Text.h"

namespace rt4 {

class Js5;

// A name on the world map or the minimap
struct MapLabel {
    Text name;  // with <br> between its lines
    int x, y;   // the tile
    int color;  // or -1
    int flags;

    int size() const { return flags & 0x3; }  // 0 (small) to 2
    bool isOnMinimap() const { return (flags & 0x4) != 0; }
    bool isOnWorldMap() const { return (flags & 0x8) != 0; }
    bool isListed() const { return (flags & 0x10) == 0; }  // for the scripts
    Text oneLine() const { return name.replaceAll("<br>", " "); }

    static std::vector<MapLabel> load(const Text& group, Js5& archive);  // none if there is no such group
};

} // namespace rt4

#endif
