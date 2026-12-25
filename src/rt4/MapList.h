#ifndef RT4_MAPLIST_H
#define RT4_MAPLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5;
class LinkedList;
class Map;
class SoftwareSprite;

class MapList : public jvm::JObject {
public:
    static Ref<LinkedList> maps;
    static Ref<JagString> DETAILS_GROUP;
    static Ref<Js5> archive;
    static JArray<Ref<SoftwareSprite>> sprites;
    static JArray<bool> visibility;

    MapList();
    virtual ~MapList();

    static void init(JArray<Ref<SoftwareSprite>> mapSprites, Ref<Js5> js5);
    static Ref<Map> get(Ref<JagString> name);
    static Ref<Map> getContainingSource(int displayX, int displayY);
    static bool isMapVisible(int index);
    static void toggleMapVisibility(int index);

    static void clinit();
};

} // namespace rt4

#endif
