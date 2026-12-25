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
    static jvm::Ref<JagString> P11_FULL;
    static jvm::Ref<JagString> P12_FULL;
    static jvm::Ref<JagString> B12_FULL;
    static jvm::Ref<JagString> MAPFUNCTION;
    static jvm::Ref<JagString> HITMARKS;
    static jvm::Ref<JagString> HITBAR_DEFAULT;
    static jvm::Ref<JagString> HEADICONS_PK;
    static jvm::Ref<JagString> HEADICONS_PRAYER;
    static jvm::Ref<JagString> HINT_HEADICONS;
    static jvm::Ref<JagString> HINT_MAPMARKERS;
    static jvm::Ref<JagString> MAPFLAG;
    static jvm::Ref<JagString> CROSS;
    static jvm::Ref<JagString> MAPDOTS;
    static jvm::Ref<JagString> SCROLLBAR;
    static jvm::Ref<JagString> NAME_ICONS;
    static jvm::Ref<JagString> FLOORSHADOWS;
    static jvm::Ref<JagString> COMPASS;
    static jvm::Ref<JagString> HINT_MAPEDGE;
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
    static jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > floorShadows;
    static jvm::JArray<jvm::Ref<SoftwareSprite> > mapfunctions;
    static jvm::JArray<jvm::Ref<Sprite> > hitmarks;
    static jvm::JArray<jvm::Ref<Sprite> > hitbars;
    static jvm::JArray<jvm::Ref<Sprite> > headiconPks;
    static jvm::JArray<jvm::Ref<Sprite> > headiconPrayers;
    static jvm::JArray<jvm::Ref<Sprite> > headhints;
    static jvm::JArray<jvm::Ref<Sprite> > mapmarkhints;
    static jvm::JArray<jvm::Ref<Sprite> > crosses;
    static jvm::Ref<Sprite> mapflags;
    static jvm::JArray<jvm::Ref<Sprite> > mapdots;
    static jvm::JArray<jvm::Ref<IndexedSprite> > nameIcons;
    static jvm::JArray<jvm::Ref<IndexedSprite> > scrollbars;
    static jvm::Ref<Sprite> compass;
    static jvm::JArray<jvm::Ref<Sprite> > hintMapEdge;
    static jvm::JArray<jvm::Ref<Sprite> > mapfuncs;

    Sprites();
    virtual ~Sprites();

    static void init(jvm::Ref<Js5> archive);
    static int getReady(jvm::Ref<Js5> archive);
    static void load(jvm::Ref<Js5> archive);
    static int total();
    static void clear();

    static void clinit();
};

} // namespace rt4

#endif
