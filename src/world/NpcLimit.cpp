#include "world/NpcLimit.h"

#include <algorithm>

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "config/NpcType.h"
#include "core/MonotonicClock.h"
#include "ui/HintArrow.h"
#include "ui/MiniMap.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const int KNOWN_FOR = 1500;  // cycles: half a minute
const int CHANGES_EVERY = 1000, GROWS_AFTER = 8000;  // milliseconds

} // namespace

bool NpcLimit::adjust(int64_t free, int64_t perKind, int64_t time) {
    if (free < 0) {
        // It takes until the next check to let go of those that are left out.
        if (time >= changesAt_) {
            changesAt_ = time + CHANGES_EVERY;
            limit_ = std::max(std::min(limit_, drawn_) - std::max((int)(-free / perKind), 1), +LEAST);
        }
        growsAt_ = time + GROWS_AFTER;
        return true;
    }
    if (limit_ == NO_LIMIT || time < growsAt_ || free < 2 * perKind) return false;
    growsAt_ = time + CHANGES_EVERY;
    limit_ = waiting_ == 0 ? +NO_LIMIT : limit_ + 1;
    return false;
}

void NpcLimit::choose() {
    if (ConsoleProfile::isOn()) choose(limit_, MonotonicClock::currentTimeMillis());
}

void NpcLimit::choose(int most, int64_t time) {
    const Player& self = *client_.players.self;
    const auto kindOf = [this](const Npc& npc) {
        const Ref<NpcType> now = npc.type->variants ? npc.type->getVariant(client_) : npc.type;
        return now == nullptr ? -1 : now->id;
    };
    kinds_.clear();
    for (int i = 0; i < client_.npcs.size; i++) {
        const int id = client_.npcs.ids[i];
        const Ref<Npc>& npc = client_.npcs.npcs.at(id);
        if (npc == nullptr || !npc->isVisible()) continue;
        npc->isLeftOut = false;
        const int kind = kindOf(*npc);
        if (kind == -1) continue;
        const bool isMarked = std::any_of(client_.miniMap.arrows.begin(), client_.miniMap.arrows.end(),
                                          [id](const HintArrow& arrow) { return arrow.model != -1 && arrow.kind == HintArrow::NPC && arrow.target == id; });
        if (isMarked || self.faceEntity == id || npc->faceEntity == 32768 + client_.players.selfId) knownUntil_.at(id) = client_.cycle + KNOWN_FOR;
        const int64_t x = npc->xFine - self.xFine, y = npc->yFine - self.yFine;
        npc->isKnown = client_.cycle < knownUntil_.at(id);
        const int64_t distance = npc->isKnown ? -1 : x * x + y * y;
        const auto same = std::find_if(kinds_.begin(), kinds_.end(), [kind](const Kind& one) { return one.id == kind; });
        if (same == kinds_.end()) kinds_.push_back({kind, distance, 0, true});
        else same->distance = std::min(same->distance, distance);
    }
    drawn_ = (int)kinds_.size();
    waiting_ = 0;
    if (drawn_ <= most) {
        lastDrawn_.clear();
        turn_.clear();
        return;
    }

    std::sort(kinds_.begin(), kinds_.end(), [](const Kind& a, const Kind& b) { return a.distance != b.distance ? a.distance < b.distance : a.id < b.id; });
    const int known = (int)std::count_if(kinds_.begin(), kinds_.end(), [](const Kind& one) { return one.distance == -1; });
    const int always = std::min(known + std::max(most - known + 1, 0) / 2, drawn_);  // half of the other places are for the nearest
    const int turns = std::max(most - always, 0);
    // Who is new here comes first, then who has waited longest.
    std::vector<Kind*> others;
    for (int i = always; i < (int)kinds_.size(); i++) {
        Kind& one = kinds_[i];
        const auto last = lastDrawn_.find(one.id);
        one.since = last == lastDrawn_.end() ? 0 : last->second;
        one.isDrawn = false;
        others.push_back(&one);
    }
    const bool isOver = time >= turnEndsAt_;
    if (isOver) turnEndsAt_ = time + TURN;
    const auto hasTurn = [&](const Kind& one) { return !isOver && std::find(turn_.begin(), turn_.end(), one.id) != turn_.end(); };
    std::stable_sort(others.begin(), others.end(), [&](const Kind* a, const Kind* b) { return hasTurn(*a) != hasTurn(*b) ? hasTurn(*a) : a->since < b->since; });
    std::vector<int> next;
    for (int i = 0; i < std::min(turns, (int)others.size()); i++) {
        others[i]->isDrawn = true;
        next.push_back(others[i]->id);
    }
    turn_.swap(next);

    std::map<int, int64_t> lastDrawn;
    drawn_ = 0;
    for (const Kind& one : kinds_) {
        lastDrawn[one.id] = one.isDrawn ? time : one.since;
        (one.isDrawn ? drawn_ : waiting_)++;
    }
    lastDrawn_.swap(lastDrawn);
    for (int i = 0; i < client_.npcs.size; i++) {
        const Ref<Npc>& npc = client_.npcs.npcs.at(client_.npcs.ids[i]);
        if (npc == nullptr || !npc->isVisible()) continue;
        const int kind = kindOf(*npc);
        const auto one = std::find_if(kinds_.begin(), kinds_.end(), [kind](const Kind& each) { return each.id == kind; });
        npc->isLeftOut = one != kinds_.end() && !one->isDrawn;
    }
}

} // namespace rt4
