// The linker has the client call these __wrap functions in place of its own (--wrap in build.sh), so nothing of the client is
// changed for the clocks.
#include "Clocks.h"

#include <algorithm>

#include "core/Array.h"
#include "core/Owned.h"
#include "graphics/AnimFrameset.h"
#include "graphics/Model.h"
#include "world/SceneRenderer.h"

#ifdef _EE
#include <kernel.h>
#include <timer.h>
#else
#include <chrono>
#endif

namespace clocks {

namespace {
volatile Part s_now = FRAME;
uint32_t s_since = 0;

void count(uint32_t now) {
    all[phase].parts[s_now] += now - s_since;
    s_since = now;
}
} // namespace

Times all[PHASES] = {};
Phase phase = START;

#ifdef _EE
uint32_t ticks() { return cpu_ticks(); }
uint32_t ticksPerMillisecond() { return 294912; }
#else
uint32_t ticks() { return (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count(); }
uint32_t ticksPerMillisecond() { return (uint32_t)(std::chrono::steady_clock::period::den / std::chrono::steady_clock::period::num / 1000); }
#endif

Part current() { return s_now; }
void restart() { s_since = ticks(); }

Scope::Scope(Part part) : before_(s_now), start_(ticks()), part_(part) {
    count(start_);
    s_now = part;
    all[phase].calls[part]++;
}

Scope::~Scope() {
    const uint32_t now = ticks();
    count(now);
    s_now = before_;
    Times& times = all[phase];
    if (part_ == STEP) {
        times.steps++;
        times.worstStep = std::max(times.worstStep, now - start_);
    } else if (part_ == FRAME) {
        times.frames++;
        times.worstFrame = std::max(times.worstFrame, now - start_);
    }
}

} // namespace clocks

#ifdef _EE  // on the PC the linker may not know --wrap, and the times would tell nothing

using namespace rt4;
using clocks::Scope;

#define TIMED(part, name) \
    extern "C" void __real_##name(void* self); \
    extern "C" void __wrap_##name(void* self) { \
        const Scope scope(clocks::part); \
        __real_##name(self); \
    }

TIMED(STEP, _ZN3rt48GameLoop6updateEv)
TIMED(FRAME, _ZN3rt48GameLoop4drawEv)
TIMED(PLAYERS, _ZN3rt410PlayerList6updateEv)
TIMED(NPCS, _ZN3rt47NpcList6updateEv)
TIMED(SCRIPTS, _ZN3rt414InterfaceInput5beginEv)
TIMED(SCRIPTS, _ZN3rt414InterfaceInput6updateEv)
TIMED(SCRIPTS, _ZN3rt414InterfaceInput10runScriptsEv)
TIMED(HUD, _ZN3rt416InterfaceDrawing4drawEv)
TIMED(TRIANGLES, _ZN3rt410Rasteriser7ListingD1Ev)

extern "C" bool __real__ZN3rt48Protocol10readPacketEv(void* self);
extern "C" bool __wrap__ZN3rt48Protocol10readPacketEv(void* self) {
    const Scope scope(clocks::PACKETS);
    return __real__ZN3rt48Protocol10readPacketEv(self);
}
extern "C" void __real__ZN3rt418InterfaceAnimation6updateERNS_6ClientEi(Client& client, int id);
extern "C" void __wrap__ZN3rt418InterfaceAnimation6updateERNS_6ClientEi(Client& client, int id) {
    const Scope scope(clocks::HUD);
    __real__ZN3rt418InterfaceAnimation6updateERNS_6ClientEi(client, id);
}
extern "C" void __real__ZN3rt47MiniMap4drawERKNS_9ComponentEii(void* self, const void* component, int x, int y);
extern "C" void __wrap__ZN3rt47MiniMap4drawERKNS_9ComponentEii(void* self, const void* component, int x, int y) {
    const Scope scope(clocks::MINIMAP);
    __real__ZN3rt47MiniMap4drawERKNS_9ComponentEii(self, component, x, y);
}
extern "C" void __real__ZN3rt48GameView4drawEiiiib(void* self, int left, int top, int width, int height, bool isWithoutPeople);
extern "C" void __wrap__ZN3rt48GameView4drawEiiiib(void* self, int left, int top, int width, int height, bool isWithoutPeople) {
    const Scope scope(clocks::SCENE);
    __real__ZN3rt48GameView4drawEiiiib(self, left, top, width, height, isWithoutPeople);
}
extern "C" Ref<Model> __real__ZN3rt416PlayerAppearance12getBodyModelERNS_6ClientERKNS_8BodyPoseE(void* self, Client& client, const void* pose);
extern "C" Ref<Model> __wrap__ZN3rt416PlayerAppearance12getBodyModelERNS_6ClientERKNS_8BodyPoseE(void* self, Client& client, const void* pose) {
    const Scope scope(clocks::MODELS);
    return __real__ZN3rt416PlayerAppearance12getBodyModelERNS_6ClientERKNS_8BodyPoseE(self, client, pose);
}
extern "C" Ref<Model> __real__ZN3rt47NpcType12getBodyModelERNS_6ClientERKNS_8BodyPoseE(void* self, Client& client, const void* pose);
extern "C" Ref<Model> __wrap__ZN3rt47NpcType12getBodyModelERNS_6ClientERKNS_8BodyPoseE(void* self, Client& client, const void* pose) {
    const Scope scope(clocks::MODELS);
    return __real__ZN3rt47NpcType12getBodyModelERNS_6ClientERKNS_8BodyPoseE(self, client, pose);
}
// Of a whole animation: for each of its changes the clock would take a good part of the time that it shows.
extern "C" void __real__ZN3rt45Model14applyAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiib(void* self, Client& client, const Ref<AnimFrameset>& a, int frameA, const Ref<AnimFrameset>& b, int frameB, int time, int duration, bool turnNormals);
extern "C" void __wrap__ZN3rt45Model14applyAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiib(void* self, Client& client, const Ref<AnimFrameset>& a, int frameA, const Ref<AnimFrameset>& b, int frameB, int time, int duration, bool turnNormals) {
    const Scope scope(clocks::POSING);
    __real__ZN3rt45Model14applyAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiib(self, client, a, frameA, b, frameB, time, duration, turnNormals);
}
extern "C" void __real__ZN3rt45Model20applyMaskedAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiiibNS_9ArrayViewIKiEE(void* self, Client& client, const Ref<AnimFrameset>& a, int frameA, const Ref<AnimFrameset>& b, int frameB, int time, int duration, int partMask, bool turnNormals, ArrayView<const int> matrix);
extern "C" void __wrap__ZN3rt45Model20applyMaskedAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiiibNS_9ArrayViewIKiEE(void* self, Client& client, const Ref<AnimFrameset>& a, int frameA, const Ref<AnimFrameset>& b, int frameB, int time, int duration, int partMask, bool turnNormals, ArrayView<const int> matrix) {
    const Scope scope(clocks::POSING);
    __real__ZN3rt45Model20applyMaskedAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiiibNS_9ArrayViewIKiEE(self, client, a, frameA, b, frameB, time, duration, partMask, turnNormals, matrix);
}
extern "C" void __real__ZN3rt45Model18applyDualAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiiS7_iS7_iiiNS_9ArrayViewIKbEEb(void* self, Client& client, const Ref<AnimFrameset>& a, int frameA, const Ref<AnimFrameset>& b, int frameB, int timeA, int durationA, const Ref<AnimFrameset>& c, int frameC, const Ref<AnimFrameset>& d, int frameD, int timeB, int durationB, ArrayView<const bool> second, bool turnNormals);
extern "C" void __wrap__ZN3rt45Model18applyDualAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiiS7_iS7_iiiNS_9ArrayViewIKbEEb(void* self, Client& client, const Ref<AnimFrameset>& a, int frameA, const Ref<AnimFrameset>& b, int frameB, int timeA, int durationA, const Ref<AnimFrameset>& c, int frameC, const Ref<AnimFrameset>& d, int frameD, int timeB, int durationB, ArrayView<const bool> second, bool turnNormals) {
    const Scope scope(clocks::POSING);
    __real__ZN3rt45Model18applyDualAnimationERNS_6ClientERKNS_3RefINS_12AnimFramesetEEEiS7_iiiS7_iS7_iiiNS_9ArrayViewIKbEEb(self, client, a, frameA, b, frameB, timeA, durationA, c, frameC, d, frameD, timeB, durationB, second, turnNormals);
}

#endif
