// rt4/Sprites.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Sprites.h"

#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/IndexedSprite.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareFont.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Sprites ---------------------------------------------------------------

jvm::Ref<JagString> Sprites::P11_FULL;
jvm::Ref<JagString> Sprites::P12_FULL;
jvm::Ref<JagString> Sprites::B12_FULL;
jvm::Ref<JagString> Sprites::MAPFUNCTION;
jvm::Ref<JagString> Sprites::HITMARKS;
jvm::Ref<JagString> Sprites::HITBAR_DEFAULT;
jvm::Ref<JagString> Sprites::HEADICONS_PK;
jvm::Ref<JagString> Sprites::HEADICONS_PRAYER;
jvm::Ref<JagString> Sprites::HINT_HEADICONS;
jvm::Ref<JagString> Sprites::HINT_MAPMARKERS;
jvm::Ref<JagString> Sprites::MAPFLAG;
jvm::Ref<JagString> Sprites::CROSS;
jvm::Ref<JagString> Sprites::MAPDOTS;
jvm::Ref<JagString> Sprites::SCROLLBAR;
jvm::Ref<JagString> Sprites::NAME_ICONS;
jvm::Ref<JagString> Sprites::FLOORSHADOWS;
jvm::Ref<JagString> Sprites::COMPASS;
jvm::Ref<JagString> Sprites::HINT_MAPEDGE;
jint Sprites::p11FullId;
jint Sprites::p12FullId;
jint Sprites::b12FullId;
jint Sprites::mapfunctionId;
jint Sprites::hitmarksId;
jint Sprites::hitbarId;
jint Sprites::headiconsPkId;
jint Sprites::headiconsPrayerId;
jint Sprites::hintHeadId;
jint Sprites::hintMapMarkId;
jint Sprites::mapflagId;
jint Sprites::crossId;
jint Sprites::mapdotsId;
jint Sprites::scrollbarId;
jint Sprites::nameIconsId;
jint Sprites::floorShadowsId;
jint Sprites::compassId;
jint Sprites::hintMapEdgeId;
jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > Sprites::floorShadows;
jvm::JArray<jvm::Ref<SoftwareSprite> > Sprites::mapfunctions;
jvm::JArray<jvm::Ref<Sprite> > Sprites::hitmarks;
jvm::JArray<jvm::Ref<Sprite> > Sprites::hitbars;
jvm::JArray<jvm::Ref<Sprite> > Sprites::headiconPks;
jvm::JArray<jvm::Ref<Sprite> > Sprites::headiconPrayers;
jvm::JArray<jvm::Ref<Sprite> > Sprites::headhints;
jvm::JArray<jvm::Ref<Sprite> > Sprites::mapmarkhints;
jvm::JArray<jvm::Ref<Sprite> > Sprites::crosses;
jvm::Ref<Sprite> Sprites::mapflags;
jvm::JArray<jvm::Ref<Sprite> > Sprites::mapdots;
jvm::JArray<jvm::Ref<IndexedSprite> > Sprites::nameIcons;
jvm::JArray<jvm::Ref<IndexedSprite> > Sprites::scrollbars;
jvm::Ref<Sprite> Sprites::compass;
jvm::JArray<jvm::Ref<Sprite> > Sprites::hintMapEdge;
jvm::JArray<jvm::Ref<Sprite> > Sprites::mapfuncs;

Sprites::Sprites() {
}

Sprites::~Sprites() {
}

// client!g.a (ILclient!ve;)V
void Sprites::init(jvm::Ref<Js5> archive) {
    Sprites::p11FullId = archive->getGroupId(Sprites::P11_FULL);
    Sprites::p12FullId = archive->getGroupId(Sprites::P12_FULL);
    Sprites::b12FullId = archive->getGroupId(Sprites::B12_FULL);
    Sprites::mapfunctionId = archive->getGroupId(Sprites::MAPFUNCTION);
    Sprites::hitmarksId = archive->getGroupId(Sprites::HITMARKS);
    Sprites::hitbarId = archive->getGroupId(Sprites::HITBAR_DEFAULT);
    Sprites::headiconsPkId = archive->getGroupId(Sprites::HEADICONS_PK);
    Sprites::headiconsPrayerId = archive->getGroupId(Sprites::HEADICONS_PRAYER);
    Sprites::hintHeadId = archive->getGroupId(Sprites::HINT_HEADICONS);
    Sprites::hintMapMarkId = archive->getGroupId(Sprites::HINT_MAPMARKERS);
    Sprites::mapflagId = archive->getGroupId(Sprites::MAPFLAG);
    Sprites::crossId = archive->getGroupId(Sprites::CROSS);
    Sprites::mapdotsId = archive->getGroupId(Sprites::MAPDOTS);
    Sprites::scrollbarId = archive->getGroupId(Sprites::SCROLLBAR);
    Sprites::nameIconsId = archive->getGroupId(Sprites::NAME_ICONS);
    Sprites::floorShadowsId = archive->getGroupId(Sprites::FLOORSHADOWS);
    Sprites::compassId = archive->getGroupId(Sprites::COMPASS);
    Sprites::hintMapEdgeId = archive->getGroupId(Sprites::HINT_MAPEDGE);
}

// client!cd.a (Lclient!ve;B)I
jint Sprites::getReady(jvm::Ref<Js5> archive) {
    jint ready = 0;
    if (archive->isFileReady(Sprites::mapfunctionId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::hitmarksId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::hitbarId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::headiconsPkId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::headiconsPrayerId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::hintHeadId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::hintMapMarkId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::mapflagId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::crossId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::mapdotsId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::scrollbarId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::nameIconsId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::floorShadowsId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::compassId)) {
        ready++;
    }
    if (archive->isFileReady(Sprites::hintMapEdgeId)) {
        ready++;
    }
    return ready;
}

// client!cg.a (ILclient!ve;)V
void Sprites::load(jvm::Ref<Js5> archive) {
    RT4_NOT_PORTED("Sprites.load(Js5)");
    /* Java:
    {
        mapfunctions = SpriteLoader.loadSoftwareSprites(mapfunctionId, archive);
        hitmarks = SpriteLoader.loadAlphaSprites(hitmarksId, archive);
        hitbars = SpriteLoader.loadAlphaSprites(hitbarId, archive);
        headiconPks = SpriteLoader.loadAlphaSprites(headiconsPkId, archive);
        headiconPrayers = SpriteLoader.loadAlphaSprites(headiconsPrayerId, archive);
        headhints = SpriteLoader.loadAlphaSprites(hintHeadId, archive);
        mapmarkhints = SpriteLoader.loadAlphaSprites(hintMapMarkId, archive);
        mapflags = SpriteLoader.loadSprites(mapflagId, archive);
        crosses = SpriteLoader.loadOpaqueSprites(crossId, archive);
        mapdots = SpriteLoader.loadOpaqueSprites(mapdotsId, archive);
        scrollbars = SpriteLoader.loadIndexedSprites(archive, scrollbarId);
        nameIcons = SpriteLoader.loadIndexedSprites(archive, nameIconsId);
        Fonts.p11Full.setNameIcons(nameIcons, null);
        Fonts.p12Full.setNameIcons(nameIcons, null);
        Fonts.b12Full.setNameIcons(nameIcons, null);
        if (GlRenderer.enabled) {
            floorShadows = SpriteLoader.loadSoftwareIndexedSprites(floorShadowsId, archive);
            for (int i = 0; i < floorShadows.length; i++) {
                floorShadows[i].trim();
            }
        }
        SoftwareSprite newCompass = SpriteLoader.loadSoftwareSprite(0, archive, compassId);
        newCompass.trim();
        if (GlRenderer.enabled) {
            compass = new GlSprite(newCompass);
        } else {
            compass = newCompass;
        }
        SoftwareSprite[] edgeSprites = SpriteLoader.loadSoftwareSprites(hintMapEdgeId, archive);
        int i;
        for (i = 0; i < edgeSprites.length; i++) {
            edgeSprites[i].trim();
        }
        if (GlRenderer.enabled) {
            hintMapEdge = new Sprite[edgeSprites.length];
            for (i = 0; i < edgeSprites.length; i++) {
                hintMapEdge[i] = new GlSprite(edgeSprites[i]);
            }
        } else {
            hintMapEdge = edgeSprites;
        }
        int redOffset = (int) ((double) 21 * Math.random()) - 10;
        i = (int) (Math.random() * 21.0D) - 10;
        int blueOffset = (int) (Math.random() * 21.0D) - 10;
        int baseOffset = (int) (Math.random() * 41.0D) - 20;
        int j;
        for (j = 0; j < mapfunctions.length; j++) {
            mapfunctions[j].adjustRgb(i + baseOffset, baseOffset + redOffset, baseOffset + blueOffset);
        }
        if (GlRenderer.enabled) {
            mapfuncs = new Sprite[mapfunctions.length];
            for (j = 0; j < mapfunctions.length; j++) {
                mapfuncs[j] = new GlSprite(mapfunctions[j]);
            }
        } else {
            mapfuncs = mapfunctions;
        }
    }
    */
}

// client!f.h (I)I
jint Sprites::total() {
    return 15;
}

// client!ja.a (Z)V
void Sprites::clear() {
    Fonts::p12Full = nullptr;
    Sprites::hitmarks = nullptr;
    Sprites::crosses = nullptr;
    Sprites::nameIcons = nullptr;
    Fonts::p11FullSoftware = nullptr;
    Sprites::mapfunctions = nullptr;
    Sprites::mapfuncs = nullptr;
    Sprites::mapmarkhints = nullptr;
    Sprites::headiconPrayers = nullptr;
    Fonts::b12Full = nullptr;
    Sprites::compass = nullptr;
    Sprites::mapdots = nullptr;
    Fonts::p11Full = nullptr;
    Sprites::mapflags = nullptr;
    Sprites::hitbars = nullptr;
    Sprites::hintMapEdge = nullptr;
    Sprites::headhints = nullptr;
    Sprites::headiconPks = nullptr;
    Sprites::scrollbars = nullptr;
}

// static initializers, in Java's textual order
void Sprites::clinit() {
    P11_FULL = JagString::parse(jvm::String("p11_full"));
    P12_FULL = JagString::parse(jvm::String("p12_full"));
    B12_FULL = JagString::parse(jvm::String("b12_full"));
    MAPFUNCTION = JagString::parse(jvm::String("mapfunction"));
    HITMARKS = JagString::parse(jvm::String("hitmarks"));
    HITBAR_DEFAULT = JagString::parse(jvm::String("hitbar_default"));
    HEADICONS_PK = JagString::parse(jvm::String("headicons_pk"));
    HEADICONS_PRAYER = JagString::parse(jvm::String("headicons_prayer"));
    HINT_HEADICONS = JagString::parse(jvm::String("hint_headicons"));
    HINT_MAPMARKERS = JagString::parse(jvm::String("hint_mapmarkers"));
    MAPFLAG = JagString::parse(jvm::String("mapflag"));
    CROSS = JagString::parse(jvm::String("cross"));
    MAPDOTS = JagString::parse(jvm::String("mapdots"));
    SCROLLBAR = JagString::parse(jvm::String("scrollbar"));
    NAME_ICONS = JagString::parse(jvm::String("name_icons"));
    FLOORSHADOWS = JagString::parse(jvm::String("floorshadows"));
    COMPASS = JagString::parse(jvm::String("compass"));
    HINT_MAPEDGE = JagString::parse(jvm::String("hint_mapedge"));
}


} // namespace rt4
