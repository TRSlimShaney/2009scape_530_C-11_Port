#include "world/PlayerLimit.h"

#include <algorithm>
#include <cstdlib>
#include <tuple>

#include "client/Client.h"
#include "client/MemoryMeter.h"
#include "config/ConsoleProfile.h"
#include "config/NpcTypeList.h"
#include "config/SeqTypeList.h"
#include "core/MonotonicClock.h"
#include "ui/HintArrow.h"
#include "ui/MiniMap.h"
#include "world/NpcLimit.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const int64_t MB = 1 << 20;
const int CHECK_EVERY = 250, TIDY_EVERY = 2000, GROWS_AFTER = 5000;  // milliseconds
const int KNOWN_FOR = 1500;       // cycles: half a minute
const int STAYS_WITHIN = 2 * 128;  // Who is drawn stays so until another is this much nearer.

} // namespace

bool PlayerLimit::adjust(int64_t free, int unmade, int64_t perPlayer, int64_t time) {
    if (free >= 0) {
        timesOver_ = 0;
        const int64_t spare = free - unmade * perPlayer;
        if (spare < MB / 2) limit_ = std::max(std::min(limit_, drawn_), +LEAST);
        else if (time >= growsAt_) limit_ = std::max(drawn_ + (int)(spare / 2 / perPlayer), +LEAST);  // half, as others may come at once
        return false;
    }
    // Every other time, because it takes until the next to let go of those that are left out
    if (++timesOver_ % 2 == 0) {
        limit_ = std::max(std::min(limit_, drawn_) - std::max((int)(-free / perPlayer), 1), +LEAST);
        growsAt_ = time + GROWS_AFTER;
    }
    return true;
}

void PlayerLimit::choose() {
    if (!ConsoleProfile::isOn()) return;
    const int64_t time = MonotonicClock::currentTimeMillis();
    if (time >= checkAt_) {
        checkAt_ = time + CHECK_EVERY;
        // Some is kept for what is only needed for a moment.
        const int64_t kept = ConsoleProfile::isSd() ? MB : 3 * MB, perPlayer = ConsoleProfile::isSd() ? MB / 16 : MB / 8;
        const int64_t free = MemoryMeter::room() - kept - client_.memoryMeter.now().total(), perKind = 2 * perPlayer;
        // The kinds of NPCs that wait come before more players.
        const int unmade = std::max(drawn_ - client_.playerModels.count(), 0) + client_.npcLimit.waiting() * 2;
        const bool hasFewest = drawn_ <= LEAST;
        const bool isOver = adjust(free, unmade, perPlayer, time);
        if ((free >= 0 || hasFewest) && client_.npcLimit.adjust(free, perKind, time) && time >= tidyAt_) {
            tidyAt_ = time + TIDY_EVERY;
            client_.npcTypes.removeUnused();
            client_.seqTypes.removeUnused();
            client_.memoryMeter.trimAt = 0;
        }
        if (isOver && drawn_ > LEAST) {
            client_.playerModels.removeUnused();
            if (time >= tidyAt_) {
                tidyAt_ = time + TIDY_EVERY;
                client_.memoryMeter.trimAt = 0;
            }
        }
    }
    choose(limit_);
}

void PlayerLimit::choose(int most) {
    const PlayerList& players = client_.players;
    const Player& self = *players.self;
    candidates_.clear();
    for (int i = 0; i < players.size; i++) {
        const int id = players.ids[i];
        const Ref<Player>& player = players.players.at(id);
        if (player == nullptr || !player->isVisible()) continue;
        const bool isMarked = std::any_of(client_.miniMap.arrows.begin(), client_.miniMap.arrows.end(),
                                          [id](const HintArrow& arrow) { return arrow.model != -1 && arrow.kind == HintArrow::PLAYER && arrow.target == id; });
        if (isMarked || self.faceEntity == 32768 + id || player->faceEntity == 32768 + players.selfId) knownUntil_[id] = client_.cycle + KNOWN_FOR;
        const int64_t x = player->xFine - self.xFine, y = player->yFine - self.yFine;
        int64_t distance = x * x + y * y;
        player->isKnown = client_.cycle < knownUntil_[id];
        if (player->isKnown) player->isHidden = false;
        if (player->isHidden) {  // takes no memory, but is looked for (PlayerSight)
            player->isLeftOut = player->isUnder = false;
            continue;
        }
        if (player->isKnown) distance = -1;
        else if (player->isLeftOut) distance += (int64_t)STAYS_WITHIN * STAYS_WITHIN + 2 * STAYS_WITHIN * std::max(std::abs(x), std::abs(y));  // at least, without a root
        candidates_.push_back({player.get(), id, distance});
    }

    // Of those at the same place one is enough, also while they walk: the same one as before, if none has to do with the user.
    std::sort(candidates_.begin(), candidates_.end(), [](const Candidate& a, const Candidate& b) {
        const auto order = [](const Candidate& one) { return std::make_tuple(one.player->xFine, one.player->yFine, one.distance != -1, one.player->isUnder, one.id); };
        return order(a) < order(b);
    });
    size_t kept = 0;
    for (const Candidate& each : candidates_) {
        const auto isAt = [&each](const Player& other) { return other.xFine == each.player->xFine && other.yFine == each.player->yFine && other.size == each.player->size; };
        each.player->isUnder = (kept > 0 && isAt(*candidates_[kept - 1].player)) || (each.distance != -1 && isAt(self));
        each.player->isLeftOut = false;
        if (!each.player->isUnder) candidates_[kept++] = each;
    }
    candidates_.resize(kept);

    const int known = (int)std::count_if(candidates_.begin(), candidates_.end(), [](const Candidate& one) { return one.distance == -1; });
    drawn_ = std::min(std::max(most, known), (int)kept);
    if (drawn_ == (int)kept) return;
    std::nth_element(candidates_.begin(), candidates_.begin() + drawn_, candidates_.end(),
                     [](const Candidate& a, const Candidate& b) { return a.distance != b.distance ? a.distance < b.distance : a.id < b.id; });
    for (size_t i = drawn_; i < kept; i++) candidates_[i].player->isLeftOut = true;
}

} // namespace rt4
