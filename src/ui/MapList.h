#ifndef RT4_MAPLIST_H
#define RT4_MAPLIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Js5;
template <typename T> class LinkedList;
class Map;
class SoftwareSprite;

class MapList {
public:
    static Ref<LinkedList<Map>> maps;
    static Ref<Js5> archive;
    static Array<Ref<SoftwareSprite>> sprites;
    static Array<bool> visibility;

    static void init(Array<Ref<SoftwareSprite>> mapSprites, Ref<Js5> js5);
    static Ref<Map> get(Text name);
    static Ref<Map> getContainingSource(int displayX, int displayY);
    static bool shows(const Text& group, int displayX, int displayY);  // one of those maps has that tile
    static bool isMapVisible(int index);
    static void toggleMapVisibility(int index);
};

} // namespace rt4

#endif
