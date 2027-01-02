#include "client/MemoryMeter.h"

#include <algorithm>
#include <cstdio>

#include "cache/MediaFiles.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "core/MemoryUse.h"
#include "core/MonotonicClock.h"
#include "graphics/GlCleaner.h"
#include "graphics/Rasteriser.h"
#include "world/NpcLimit.h"
#include "world/PlayerLimit.h"
#include "world/PlayerList.h"
#include "world/PlayerSight.h"

namespace rt4 {

int64_t MemoryMeter::room() { return MemoryUse::heapSize() != 0 ? MemoryUse::heapSize() : (int64_t)(ConsoleProfile::memory() - ConsoleProfile::system()) << 20; }

bool MemoryMeter::hasRoomForModel() {
    if (!ConsoleProfile::isOn() || !MemoryUse::isCounted() || room() - now().total() >= kept() * 2 / 3) return true;
    waited_++;
    return false;
}

bool MemoryMeter::hasRoomToKeep(int bytes) const { return !MemoryUse::isCounted() || room() - now().total() - bytes >= kept() * 8 / 3; }

bool MemoryMeter::isAlmostFull() const { return MemoryUse::isCounted() && room() - now().total() < kept() * 4 / 3; }

int64_t MemoryMeter::kept() { return ConsoleProfile::isSd() ? 3 << 19 : 3 << 20; }

MemoryMeter::Use MemoryMeter::now() const {
    Use use;
    use.own = MemoryUse::bytes();
    use.textures = (int64_t)client_.glCleaner.onCardTexture + client_.glCleaner.onCard2d;
    use.geometry = client_.glCleaner.onCardGeometry;
    if (!ConsoleProfile::isSd()) use.screen = (int64_t)client_.frameWidth * client_.frameHeight * 4 * 3;
    return use;
}

void MemoryMeter::frame() {
    if (!MemoryUse::isCounted()) return;
    if (client_.mediaFiles.places.keptBytes() > 0 && !hasRoomToKeep(0)) client_.mediaFiles.places.forgetKept();
    const Use use = now();
    if (room() - use.total() < kept() * 2) client_.mediaFiles.keepLess();
    peak = std::max(peak, use.total() - use.own + std::max(use.own, MemoryUse::takePeak()));
    const int64_t time = MonotonicClock::currentTimeMillis();
    if (time < reportAt_) return;
    reportAt_ = time + 10000;
    const auto mb = [](int64_t bytes) { return (double)bytes / (1 << 20); };
    std::printf("memory: own %.1f, textures %.1f, geometry %.1f, screen %.1f, total %.1f MB (peak %.1f, room %.0f), %d of %d other players drawn, %d in view hidden by others or things, %d at the place of another, %d left out for lack of memory (limit %d)\n", mb(use.own), mb(use.textures), mb(use.geometry),
                mb(use.screen), mb(use.total()), mb(peak), mb(room()), client_.playerLimit.drawn(), client_.players.size, client_.playerSight.hidden(),
                client_.playerLimit.under(), client_.playerLimit.leftOut(), client_.playerLimit.limit());
    std::printf("kinds of NPCs: %d drawn, %d waiting for their turn; %d times no room for a model\n", client_.npcLimit.drawn(), client_.npcLimit.waiting(), waited_);
    waited_ = 0;
    if (client_.rasteriser.usesList) {
        const Rasteriser::Counts& counts = client_.rasteriser.counts;
        std::printf("triangles: %d (%d of one colour, %d shaded, %d with a texture; %d see-through; %d more left out), %d KB in %d lists with %d textures\n", counts.triangles(), counts.flat,
                    counts.shaded, counts.textured, counts.seeThrough, counts.leftOut, (counts.bytes + 1023) / 1024, counts.lists, counts.textures);
        if (client_.rasteriser.usesDepth) std::printf("handed over as a whole: %d models with %d triangles drawn, %d KB copied; %d models with see-through parts\n", counts.models, counts.modelTriangles, counts.copied >> 10, counts.withSeeThrough);
        if (client_.rasteriser.fillsAsChip) std::printf("as the chip fills them: %d pixels, %d triangles cut\n", counts.chipPixels, counts.chipCut);
    }
    std::fflush(stdout);
}

} // namespace rt4
