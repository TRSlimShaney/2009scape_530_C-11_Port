#include "client/Caches.h"

#include "client/Client.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "config/BasTypeList.h"
#include "config/CursorTypeList.h"
#include "config/FloTypeList.h"
#include "config/FluTypeList.h"
#include "config/HitBarList.h"
#include "config/IdkTypeList.h"
#include "config/LightTypeList.h"
#include "config/LocTypeList.h"
#include "config/MsiTypeList.h"
#include "config/NpcTypeList.h"
#include "config/ObjTypeList.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "config/VarbitTypeList.h"
#include "config/VarpTypeList.h"
#include "graphics/Font.h"
#include "graphics/FontMetricsList.h"
#include "graphics/GlRenderer.h"
#include "graphics/Rasteriser.h"
#include "graphics/Textures.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "ui/Component.h"
#include "world/CharacterShadow.h"
#include "world/HintArrows.h"
#include "world/PlayerAppearance.h"
#include "ui/ComponentAssets.h"

namespace rt4 {

namespace {

struct Clean {
    template <typename List> void operator()(List& list) const { list.clean(); }
};
struct RemoveOld {
    template <typename List> void operator()(List& list) const { list.removeOld(); }
};
struct Clear {
    template <typename List> void operator()(List& list) const { list.clear(); }
};

template <typename Do> void forEachList(Client& client, Do act) {
    act(client.floTypes);
    act(client.fluTypes);
    act(client.idkTypes);
    act(client.locTypes);
    act(client.npcTypes);
    act(client.objTypes);
    act(client.seqTypes);
    act(client.spotAnimTypes);
    act(client.varbitTypes);
    act(client.varpTypes);
    act(client.basTypes);
    act(client.msiTypes);
    act(client.lightTypes);
    act(client.cursorTypes);
    act(client.componentAssets);
    act(client.playerModels);
    act(client.hintArrows);
    act(client.characterShadow);
}

} // namespace

void Caches::age() {
    forEachList(theClient(), Clean());
    theClient().healthBars.hitBars.clean(5);
    theClient().fontMetrics.fontMetrics.clean(5);
}

void Caches::removeOld() {
    forEachList(theClient(), RemoveOld());
    theClient().healthBars.hitBars.removeOld();
    theClient().fontMetrics.fontMetrics.removeOld();
}

void Caches::clear() {
    forEachList(theClient(), Clear());
    theClient().healthBars.hitBars.clear();
    theClient().fontMetrics.fontMetrics.clear();
    if (!theClient().gl.enabled) theClient().rasteriser.textures->clear();
    theClient().scripts.scripts.clear();
    using A = Archives;
    for (A::Id id : {A::SKELETONS, A::BASES, A::INTERFACES, A::SOUNDS, A::MAPS, A::MUSIC, A::MODELS, A::SPRITES, A::BINARY, A::JINGLES, A::SCRIPTS}) theClient().archives.all[id]->discardUnpacked();
}

} // namespace rt4
