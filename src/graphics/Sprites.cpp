#include <algorithm>
#include "graphics/Sprites.h"

#include "cache/Js5.h"
#include "core/Text.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteLoader.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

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
Array<Ref<SoftwareIndexedSprite>> Sprites::floorShadows;
Array<Ref<SoftwareSprite>> Sprites::mapfunctions;
Array<Ref<Sprite>> Sprites::hitmarks;
Array<Ref<Sprite>> Sprites::hitbars;
Array<Ref<Sprite>> Sprites::headiconPks;
Array<Ref<Sprite>> Sprites::headiconPrayers;
Array<Ref<Sprite>> Sprites::headhints;
Array<Ref<Sprite>> Sprites::mapmarkhints;
Array<Ref<Sprite>> Sprites::crosses;
Ref<Sprite> Sprites::mapflags;
Array<Ref<Sprite>> Sprites::mapdots;
Array<Ref<IndexedSprite>> Sprites::nameIcons;
Array<Ref<IndexedSprite>> Sprites::scrollbars;
Ref<Sprite> Sprites::compass;
Array<Ref<Sprite>> Sprites::hintMapEdge;
Array<Ref<Sprite>> Sprites::mapfuncs;

void Sprites::init(Ref<Js5> archive) {
    p11FullId = archive->getGroupId("p11_full");
    p12FullId = archive->getGroupId("p12_full");
    b12FullId = archive->getGroupId("b12_full");
    mapfunctionId = archive->getGroupId("mapfunction");
    hitmarksId = archive->getGroupId("hitmarks");
    hitbarId = archive->getGroupId("hitbar_default");
    headiconsPkId = archive->getGroupId("headicons_pk");
    headiconsPrayerId = archive->getGroupId("headicons_prayer");
    hintHeadId = archive->getGroupId("hint_headicons");
    hintMapMarkId = archive->getGroupId("hint_mapmarkers");
    mapflagId = archive->getGroupId("mapflag");
    crossId = archive->getGroupId("cross");
    mapdotsId = archive->getGroupId("mapdots");
    scrollbarId = archive->getGroupId("scrollbar");
    nameIconsId = archive->getGroupId("name_icons");
    floorShadowsId = archive->getGroupId("floorshadows");
    compassId = archive->getGroupId("compass");
    hintMapEdgeId = archive->getGroupId("hint_mapedge");
}

int Sprites::getReady(Ref<Js5> archive) {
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

void Sprites::load(Ref<Js5> archive) {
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
    Fonts::p11Full->setNameIcons(nameIcons, Array<int>());
    Fonts::p12Full->setNameIcons(nameIcons, Array<int>());
    Fonts::b12Full->setNameIcons(nameIcons, Array<int>());
    if (GlRenderer::enabled) {
        floorShadows = SpriteLoader::loadSoftwareIndexedSprites(floorShadowsId, archive);
        for (int i = 0; i < floorShadows.length(); i++) {
            floorShadows[i]->trim();
        }
    }
    Ref<SoftwareSprite> newCompass = SpriteLoader::loadSoftwareSprite(0, archive, compassId);
    newCompass->trim();
    if (GlRenderer::enabled) {
        compass = makeRef<GlSprite>(newCompass);
    } else {
        compass = newCompass;
    }
    Array<Ref<SoftwareSprite>> edgeSprites = SpriteLoader::loadSoftwareSprites(hintMapEdgeId, archive);
    int i;
    for (i = 0; i < edgeSprites.length(); i++) {
        edgeSprites[i]->trim();
    }
    if (GlRenderer::enabled) {
        hintMapEdge = Array<Ref<Sprite>>(edgeSprites.length());
        for (i = 0; i < edgeSprites.length(); i++) {
            hintMapEdge[i] = makeRef<GlSprite>(edgeSprites[i]);
        }
    } else {
        hintMapEdge = Array<Ref<Sprite>>(edgeSprites.length());
        std::copy(edgeSprites.begin(), edgeSprites.end(), hintMapEdge.begin());
    }
    int redOffset = truncToInt((double)21 * randomDouble()) - 10;
    i = truncToInt(randomDouble() * 21.0) - 10;
    int blueOffset = truncToInt(randomDouble() * 21.0) - 10;
    int baseOffset = truncToInt(randomDouble() * 41.0) - 20;
    int j;
    for (j = 0; j < mapfunctions.length(); j++) {
        mapfunctions[j]->adjustRgb(i + baseOffset, baseOffset + redOffset, baseOffset + blueOffset);
    }
    if (GlRenderer::enabled) {
        mapfuncs = Array<Ref<Sprite>>(mapfunctions.length());
        for (j = 0; j < mapfunctions.length(); j++) {
            mapfuncs[j] = makeRef<GlSprite>(mapfunctions[j]);
        }
    } else {
        mapfuncs = Array<Ref<Sprite>>(mapfunctions.length());
        std::copy(mapfunctions.begin(), mapfunctions.end(), mapfuncs.begin());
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

} // namespace rt4
