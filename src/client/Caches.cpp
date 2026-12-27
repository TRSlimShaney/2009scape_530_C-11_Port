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

namespace rt4 {

namespace {

struct Kind {
    void (*age)();
    void (*removeOld)();
    void (*clear)();
};

template <typename Keeper>
constexpr Kind of() { return {Keeper::clean, Keeper::removeOld, Keeper::clear}; }

const Kind KINDS[] = {of<FloTypeList>(),      of<FluTypeList>(),    of<IdkTypeList>(),    of<LocTypeList>(), of<NpcTypeList>(),   of<ObjTypeList>(),
                      of<SeqTypeList>(),      of<SpotAnimTypeList>(), of<VarbitTypeList>(), of<VarpTypeList>(), of<BasTypeList>(),   of<MsiTypeList>(),
                      of<LightTypeList>(),    of<CursorTypeList>(), of<PlayerAppearance>(), of<Component>(), of<HintArrows>(), of<CharacterShadow>()};

} // namespace

void Caches::age() {
    for (const Kind& kind : KINDS) kind.age();
    HitBarList::hitBars.clean(5);
    FontMetricsList::fontMetrics.clean(5);
}

void Caches::removeOld() {
    for (const Kind& kind : KINDS) kind.removeOld();
    HitBarList::hitBars.removeOld();
    FontMetricsList::fontMetrics.removeOld();
}

void Caches::clear() {
    for (const Kind& kind : KINDS) kind.clear();
    HitBarList::hitBars.clear();
    FontMetricsList::fontMetrics.clear();
    if (!GlRenderer::enabled) Rasteriser::textures->clear();
    theClient().scripts.scripts.clear();
    using A = Archives;
    for (A::Id id : {A::SKELETONS, A::BASES, A::INTERFACES, A::SOUNDS, A::MAPS, A::MUSIC, A::MODELS, A::SPRITES, A::BINARY, A::JINGLES, A::SCRIPTS}) theClient().archives.all[id]->discardUnpacked();
}

} // namespace rt4
