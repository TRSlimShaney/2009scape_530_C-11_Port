#include "graphics/Sprites.h"

#include "client/Client.h"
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

namespace {

enum File {
    MAP_FUNCTIONS, HITMARKS, HITBARS, PK_ICONS, PRAYER_ICONS, HEAD_HINTS, MAP_HINTS, MAP_FLAG,
    CROSSES, MAP_DOTS, SCROLLBARS, NAME_ICONS, FLOOR_SHADOWS, COMPASS, MAP_EDGE, FILES
};
const char* const NAMES[FILES] = {
    "mapfunction", "hitmarks", "hitbar_default", "headicons_pk", "headicons_prayer", "hint_headicons", "hint_mapmarkers", "mapflag",
    "cross", "mapdots", "scrollbar", "name_icons", "floorshadows", "compass", "hint_mapedge",
};

int randomUpTo(int most) { return truncToInt(randomDouble() * (2 * most + 1.0)) - most; }

UniqueArray<Ref<Sprite>> forRenderer(Client& client, ArrayView<const Ref<SoftwareSprite>> sprites) {
    UniqueArray<Ref<Sprite>> own(sprites.length());
    for (int i = 0; i < own.length(); i++) own[i] = Sprite::forRenderer(client, sprites[i]);
    return own;
}

// The icons have slightly other colours each time.
void tint(ArrayView<const Ref<SoftwareSprite>> sprites) {
    const int green = randomUpTo(10), red = randomUpTo(10), blue = randomUpTo(10), all = randomUpTo(20);
    for (const Ref<SoftwareSprite>& sprite : sprites) sprite->adjustRgb(red + all, green + all, blue + all);
}

} // namespace

const int Sprites::TOTAL = FILES;

struct Sprites::Hidden {
    int ids[FILES];
};

namespace {

typedef Sprites::Hidden Hidden;

} // namespace

Sprites::Sprites(Client& client) : client_(client), hidden(new Hidden()) {}
Sprites::~Sprites() = default;

void Sprites::init(Js5& archive) {
    Hidden& my = *hidden;
    for (int i = 0; i < FILES; i++) my.ids[i] = archive.getGroupId(NAMES[i]);
}

int Sprites::getReady(Js5& archive) {
    Hidden& my = *hidden;
    int ready = 0;
    for (const int id : my.ids) ready += archive.isFileReady(id);
    return ready;
}

void Sprites::load(Js5& archive) {
    Hidden& my = *hidden;
    const auto file = [&archive, &my](File which) { return SpriteFile(archive, my.ids[which]); };
    mapfunctions = file(MAP_FUNCTIONS).softwareSprites();
    hitmarks = file(HITMARKS).alphaSprites(client_);
    hitbars = file(HITBARS).alphaSprites(client_);
    headiconPks = file(PK_ICONS).alphaSprites(client_);
    headiconPrayers = file(PRAYER_ICONS).alphaSprites(client_);
    headhints = file(HEAD_HINTS).alphaSprites(client_);
    mapmarkhints = file(MAP_HINTS).alphaSprites(client_);
    mapflags = file(MAP_FLAG).sprite(client_);
    crosses = file(CROSSES).sprites(client_);
    mapdots = file(MAP_DOTS).sprites(client_);
    scrollbars = file(SCROLLBARS).indexedSprites(client_);
    nameIcons = file(NAME_ICONS).indexedSprites(client_);
    for (const Ref<Font>& font : {client_.fonts.p11Full, client_.fonts.p12Full, client_.fonts.b12Full}) need(font).setNameIcons(nameIcons);
    if (client_.gl.enabled) {
        floorShadows = file(FLOOR_SHADOWS).softwareIndexedSprites();
        for (const Ref<SoftwareIndexedSprite>& shadow : floorShadows) shadow->fillBox();
    }
    const Ref<SoftwareSprite> newCompass = file(COMPASS).softwareSprite();
    need(newCompass).fillBox();
    compass = Sprite::forRenderer(client_, newCompass);
    const UniqueArray<Ref<SoftwareSprite>> edge = file(MAP_EDGE).softwareSprites();
    for (const Ref<SoftwareSprite>& sprite : edge) sprite->fillBox();
    hintMapEdge = forRenderer(client_, edge);
    tint(mapfunctions);
    mapfuncs = forRenderer(client_, mapfunctions);
}

void Sprites::clear() {
    compass = mapflags = nullptr;
    for (UniqueArray<Ref<Sprite>>* const each : {&mapdots, &mapmarkhints, &hintMapEdge, &mapfuncs, &hitmarks, &hitbars, &headiconPks, &headiconPrayers, &headhints, &crosses}) each->clear();
    mapfunctions.clear();
    scrollbars.clear();
    nameIcons.clear();
}

} // namespace rt4
