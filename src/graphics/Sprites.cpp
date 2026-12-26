#include "graphics/Sprites.h"

#include "cache/Js5.h"
#include "core/Arithmetic.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"

namespace rt4 {

Ref<Sprite> Sprites::compass;
Ref<Sprite> Sprites::mapflags;
UniqueArray<Ref<Sprite>> Sprites::mapdots;
UniqueArray<Ref<Sprite>> Sprites::mapmarkhints;
UniqueArray<Ref<Sprite>> Sprites::hintMapEdge;
UniqueArray<Ref<Sprite>> Sprites::mapfuncs;
UniqueArray<Ref<SoftwareSprite>> Sprites::mapfunctions;
UniqueArray<Ref<Sprite>> Sprites::hitmarks;
UniqueArray<Ref<Sprite>> Sprites::hitbars;
UniqueArray<Ref<Sprite>> Sprites::headiconPks;
UniqueArray<Ref<Sprite>> Sprites::headiconPrayers;
UniqueArray<Ref<Sprite>> Sprites::headhints;
UniqueArray<Ref<Sprite>> Sprites::crosses;
UniqueArray<Ref<IndexedSprite>> Sprites::scrollbars;
UniqueArray<Ref<IndexedSprite>> Sprites::nameIcons;
UniqueArray<Ref<SoftwareIndexedSprite>> Sprites::floorShadows;

namespace {

enum File {
    MAP_FUNCTIONS, HITMARKS, HITBARS, PK_ICONS, PRAYER_ICONS, HEAD_HINTS, MAP_HINTS, MAP_FLAG,
    CROSSES, MAP_DOTS, SCROLLBARS, NAME_ICONS, FLOOR_SHADOWS, COMPASS, MAP_EDGE, FILES
};
const char* const NAMES[FILES] = {
    "mapfunction", "hitmarks", "hitbar_default", "headicons_pk", "headicons_prayer", "hint_headicons", "hint_mapmarkers", "mapflag",
    "cross", "mapdots", "scrollbar", "name_icons", "floorshadows", "compass", "hint_mapedge",
};
int s_ids[FILES];

int randomUpTo(int most) { return truncToInt(randomDouble() * (2 * most + 1.0)) - most; }

UniqueArray<Ref<Sprite>> forRenderer(ArrayView<const Ref<SoftwareSprite>> sprites) {
    UniqueArray<Ref<Sprite>> own(sprites.length());
    for (int i = 0; i < own.length(); i++) own[i] = Sprite::forRenderer(sprites[i]);
    return own;
}

// The icons have slightly other colours each time.
void tint(ArrayView<const Ref<SoftwareSprite>> sprites) {
    const int green = randomUpTo(10), red = randomUpTo(10), blue = randomUpTo(10), all = randomUpTo(20);
    for (const Ref<SoftwareSprite>& sprite : sprites) sprite->adjustRgb(red + all, green + all, blue + all);
}

} // namespace

const int Sprites::TOTAL = FILES;

void Sprites::init(const Ref<Js5>& archive) {
    for (int i = 0; i < FILES; i++) s_ids[i] = archive->getGroupId(NAMES[i]);
}

int Sprites::getReady(const Ref<Js5>& archive) {
    int ready = 0;
    for (const int id : s_ids) ready += archive->isFileReady(id);
    return ready;
}

void Sprites::load(const Ref<Js5>& archive) {
    const auto file = [&archive](File which) { return SpriteFile(archive, s_ids[which]); };
    mapfunctions = file(MAP_FUNCTIONS).softwareSprites();
    hitmarks = file(HITMARKS).alphaSprites();
    hitbars = file(HITBARS).alphaSprites();
    headiconPks = file(PK_ICONS).alphaSprites();
    headiconPrayers = file(PRAYER_ICONS).alphaSprites();
    headhints = file(HEAD_HINTS).alphaSprites();
    mapmarkhints = file(MAP_HINTS).alphaSprites();
    mapflags = file(MAP_FLAG).sprite();
    crosses = file(CROSSES).sprites();
    mapdots = file(MAP_DOTS).sprites();
    scrollbars = file(SCROLLBARS).indexedSprites();
    nameIcons = file(NAME_ICONS).indexedSprites();
    for (const Ref<Font>& font : {Fonts::p11Full, Fonts::p12Full, Fonts::b12Full}) font->setNameIcons(nameIcons);
    if (GlRenderer::enabled) {
        floorShadows = file(FLOOR_SHADOWS).softwareIndexedSprites();
        for (const Ref<SoftwareIndexedSprite>& shadow : floorShadows) shadow->fillBox();
    }
    const Ref<SoftwareSprite> newCompass = file(COMPASS).softwareSprite();
    newCompass->fillBox();
    compass = Sprite::forRenderer(newCompass);
    const UniqueArray<Ref<SoftwareSprite>> edge = file(MAP_EDGE).softwareSprites();
    for (const Ref<SoftwareSprite>& sprite : edge) sprite->fillBox();
    hintMapEdge = forRenderer(edge);
    tint(mapfunctions);
    mapfuncs = forRenderer(mapfunctions);
}

void Sprites::clear() {
    compass = mapflags = nullptr;
    for (UniqueArray<Ref<Sprite>>* const each : {&mapdots, &mapmarkhints, &hintMapEdge, &mapfuncs, &hitmarks, &hitbars, &headiconPks, &headiconPrayers, &headhints, &crosses}) each->clear();
    mapfunctions.clear();
    scrollbars.clear();
    nameIcons.clear();
}

} // namespace rt4
