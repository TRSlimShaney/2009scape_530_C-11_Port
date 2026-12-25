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
    static jvm::Ref<LinkedList> maps;
    static jvm::Ref<JagString> DETAILS_GROUP;
    static jvm::Ref<Js5> archive;
    static jvm::JArray<jvm::Ref<SoftwareSprite> > sprites;
    static jvm::JArray<bool> visibility;

    MapList();
    virtual ~MapList();

    static void init(jvm::JArray<jvm::Ref<SoftwareSprite> > mapSprites, jvm::Ref<Js5> js5);
    static jvm::Ref<Map> get(jvm::Ref<JagString> name);
    static jvm::Ref<Map> getContainingSource(int displayX, int displayY);
    static bool isMapVisible(int index);
    static void toggleMapVisibility(int index);

    static void clinit();
};

} // namespace rt4

#endif
