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
int Sprites::p11FullId;
int Sprites::p12FullId;
int Sprites::b12FullId;
int Sprites::mapfunctionId;
int Sprites::hitmarksId;
int Sprites::hitbarId;
int Sprites::headiconsPkId;
int Sprites::headiconsPrayerId;
int Sprites::hintHeadId;
int Sprites::hintMapMarkId;
int Sprites::mapflagId;
int Sprites::crossId;
int Sprites::mapdotsId;
int Sprites::scrollbarId;
int Sprites::nameIconsId;
int Sprites::floorShadowsId;
int Sprites::compassId;
int Sprites::hintMapEdgeId;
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

void Sprites::init(jvm::Ref<Js5> archive) {
    p11FullId = archive->getGroupId(P11_FULL);
    p12FullId = archive->getGroupId(P12_FULL);
    b12FullId = archive->getGroupId(B12_FULL);
    mapfunctionId = archive->getGroupId(MAPFUNCTION);
    hitmarksId = archive->getGroupId(HITMARKS);
    hitbarId = archive->getGroupId(HITBAR_DEFAULT);
    headiconsPkId = archive->getGroupId(HEADICONS_PK);
    headiconsPrayerId = archive->getGroupId(HEADICONS_PRAYER);
    hintHeadId = archive->getGroupId(HINT_HEADICONS);
    hintMapMarkId = archive->getGroupId(HINT_MAPMARKERS);
    mapflagId = archive->getGroupId(MAPFLAG);
    crossId = archive->getGroupId(CROSS);
    mapdotsId = archive->getGroupId(MAPDOTS);
    scrollbarId = archive->getGroupId(SCROLLBAR);
    nameIconsId = archive->getGroupId(NAME_ICONS);
    floorShadowsId = archive->getGroupId(FLOORSHADOWS);
    compassId = archive->getGroupId(COMPASS);
    hintMapEdgeId = archive->getGroupId(HINT_MAPEDGE);
}

int Sprites::getReady(jvm::Ref<Js5> archive) {
    int ready = 0;
    if (archive->isFileReady(mapfunctionId)) {
        ready++;
    }
    if (archive->isFileReady(hitmarksId)) {
        ready++;
    }
    if (archive->isFileReady(hitbarId)) {
        ready++;
    }
    if (archive->isFileReady(headiconsPkId)) {
        ready++;
    }
    if (archive->isFileReady(headiconsPrayerId)) {
        ready++;
    }
    if (archive->isFileReady(hintHeadId)) {
        ready++;
    }
    if (archive->isFileReady(hintMapMarkId)) {
        ready++;
    }
    if (archive->isFileReady(mapflagId)) {
        ready++;
    }
    if (archive->isFileReady(crossId)) {
        ready++;
    }
    if (archive->isFileReady(mapdotsId)) {
        ready++;
    }
    if (archive->isFileReady(scrollbarId)) {
        ready++;
    }
    if (archive->isFileReady(nameIconsId)) {
        ready++;
    }
    if (archive->isFileReady(floorShadowsId)) {
        ready++;
    }
    if (archive->isFileReady(compassId)) {
        ready++;
    }
    if (archive->isFileReady(hintMapEdgeId)) {
        ready++;
    }
    return ready;
}

void Sprites::load(jvm::Ref<Js5> archive) {
    mapfunctions = SpriteLoader::loadSoftwareSprites(mapfunctionId, archive);
    hitmarks = SpriteLoader::loadAlphaSprites(hitmarksId, archive);
    hitbars = SpriteLoader::loadAlphaSprites(hitbarId, archive);
    headiconPks = SpriteLoader::loadAlphaSprites(headiconsPkId, archive);
    headiconPrayers = SpriteLoader::loadAlphaSprites(headiconsPrayerId, archive);
    headhints = SpriteLoader::loadAlphaSprites(hintHeadId, archive);
    mapmarkhints = SpriteLoader::loadAlphaSprites(hintMapMarkId, archive);
    mapflags = SpriteLoader::loadSprites(mapflagId, archive);
    crosses = SpriteLoader::loadOpaqueSprites(crossId, archive);
    mapdots = SpriteLoader::loadOpaqueSprites(mapdotsId, archive);
    scrollbars = SpriteLoader::loadIndexedSprites(archive, scrollbarId);
    nameIcons = SpriteLoader::loadIndexedSprites(archive, nameIconsId);
    Fonts::p11Full->setNameIcons(nameIcons, JArray<int>());
    Fonts::p12Full->setNameIcons(nameIcons, JArray<int>());
    Fonts::b12Full->setNameIcons(nameIcons, JArray<int>());
    if (GlRenderer::enabled) {
        floorShadows = SpriteLoader::loadSoftwareIndexedSprites(floorShadowsId, archive);
        for (int i = 0; i < floorShadows.length(); i++) {
            floorShadows[i]->trim();
        }
    }
    Ref<SoftwareSprite> newCompass = SpriteLoader::loadSoftwareSprite(0, archive, compassId);
    newCompass->trim();
    if (GlRenderer::enabled) {
        compass = jnew<GlSprite>(newCompass);
    } else {
        compass = newCompass;
    }
    JArray<Ref<SoftwareSprite> > edgeSprites = SpriteLoader::loadSoftwareSprites(hintMapEdgeId, archive);
    int i;
    for (i = 0; i < edgeSprites.length(); i++) {
        edgeSprites[i]->trim();
    }
    if (GlRenderer::enabled) {
        hintMapEdge = JArray<Ref<Sprite> >(edgeSprites.length());
        for (i = 0; i < edgeSprites.length(); i++) {
            hintMapEdge[i] = jnew<GlSprite>(edgeSprites[i]);
        }
    } else {
        // Java: hintMapEdge = edgeSprites (a SoftwareSprite[] seen as a Sprite[]). The copy holds the
        // same sprites, and neither array is written to afterwards.
        hintMapEdge = jvm::upcastArray<Sprite>(edgeSprites);
    }
    int redOffset = jvm::d2i((double)21 * jvm::mathRandom()) - 10;
    i = jvm::d2i(jvm::mathRandom() * 21.0) - 10;
    int blueOffset = jvm::d2i(jvm::mathRandom() * 21.0) - 10;
    int baseOffset = jvm::d2i(jvm::mathRandom() * 41.0) - 20;
    int j;
    for (j = 0; j < mapfunctions.length(); j++) {
        mapfunctions[j]->adjustRgb(i + baseOffset, baseOffset + redOffset, baseOffset + blueOffset);
    }
    if (GlRenderer::enabled) {
        mapfuncs = JArray<Ref<Sprite> >(mapfunctions.length());
        for (j = 0; j < mapfunctions.length(); j++) {
            mapfuncs[j] = jnew<GlSprite>(mapfunctions[j]);
        }
    } else {
        mapfuncs = jvm::upcastArray<Sprite>(mapfunctions);  // Java: mapfuncs = mapfunctions (see above)
    }
}

int Sprites::total() {
    return 15;
}

void Sprites::clear() {
    Fonts::p12Full = nullptr;
    hitmarks = nullptr;
    crosses = nullptr;
    nameIcons = nullptr;
    Fonts::p11FullSoftware = nullptr;
    mapfunctions = nullptr;
    mapfuncs = nullptr;
    mapmarkhints = nullptr;
    headiconPrayers = nullptr;
    Fonts::b12Full = nullptr;
    compass = nullptr;
    mapdots = nullptr;
    Fonts::p11Full = nullptr;
    mapflags = nullptr;
    hitbars = nullptr;
    hintMapEdge = nullptr;
    headhints = nullptr;
    headiconPks = nullptr;
    scrollbars = nullptr;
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
