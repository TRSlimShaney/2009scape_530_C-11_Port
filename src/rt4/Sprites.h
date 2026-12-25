#ifndef RT4_SPRITES_H
#define RT4_SPRITES_H

#include "jvm/jvm.h"

namespace rt4 {

class IndexedSprite;
class JagString;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

class Sprites : public jvm::JObject {
public:
    static Ref<JagString> P11_FULL;
    static Ref<JagString> P12_FULL;
    static Ref<JagString> B12_FULL;
    static Ref<JagString> MAPFUNCTION;
    static Ref<JagString> HITMARKS;
    static Ref<JagString> HITBAR_DEFAULT;
    static Ref<JagString> HEADICONS_PK;
    static Ref<JagString> HEADICONS_PRAYER;
    static Ref<JagString> HINT_HEADICONS;
    static Ref<JagString> HINT_MAPMARKERS;
    static Ref<JagString> MAPFLAG;
    static Ref<JagString> CROSS;
    static Ref<JagString> MAPDOTS;
    static Ref<JagString> SCROLLBAR;
    static Ref<JagString> NAME_ICONS;
    static Ref<JagString> FLOORSHADOWS;
    static Ref<JagString> COMPASS;
    static Ref<JagString> HINT_MAPEDGE;
    static int p11FullId;
    static int p12FullId;
    static int b12FullId;
    static int mapfunctionId;
    static int hitmarksId;
    static int hitbarId;
    static int headiconsPkId;
    static int headiconsPrayerId;
    static int hintHeadId;
    static int hintMapMarkId;
    static int mapflagId;
    static int crossId;
    static int mapdotsId;
    static int scrollbarId;
    static int nameIconsId;
    static int floorShadowsId;
    static int compassId;
    static int hintMapEdgeId;
    static JArray<Ref<SoftwareIndexedSprite>> floorShadows;
    static JArray<Ref<SoftwareSprite>> mapfunctions;
    static JArray<Ref<Sprite>> hitmarks;
    static JArray<Ref<Sprite>> hitbars;
    static JArray<Ref<Sprite>> headiconPks;
    static JArray<Ref<Sprite>> headiconPrayers;
    static JArray<Ref<Sprite>> headhints;
    static JArray<Ref<Sprite>> mapmarkhints;
    static JArray<Ref<Sprite>> crosses;
    static Ref<Sprite> mapflags;
    static JArray<Ref<Sprite>> mapdots;
    static JArray<Ref<IndexedSprite>> nameIcons;
    static JArray<Ref<IndexedSprite>> scrollbars;
    static Ref<Sprite> compass;
    static JArray<Ref<Sprite>> hintMapEdge;
    static JArray<Ref<Sprite>> mapfuncs;

    Sprites();
    virtual ~Sprites();

    static void init(Ref<Js5> archive);
    static int getReady(Ref<Js5> archive);
    static void load(Ref<Js5> archive);
    static int total();
    static void clear();

    static void clinit();
};

} // namespace rt4

#endif
