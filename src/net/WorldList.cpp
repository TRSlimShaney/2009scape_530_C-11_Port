#include "net/WorldList.h"

#include <algorithm>
#include <cstdint>
#include <map>

#include "client/Client.h"
#include "config/GlobalJsonConfig.h"
#include "core/Array.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "core/Packet.h"
#include "net/Connection.h"
#include "net/Protocol.h"
#include "world/Player.h"
#include "world/User.h"

namespace rt4 {

namespace {

enum Step { IDLE, ASK, READ_LENGTH, READ_LIST };
enum { NOT_YET = -1, DONE = 0, TIMED_OUT = 1000, NO_CONNECTION, UNREADABLE, BROKEN };

const int REFRESH_TIME = 5000, MAX_TIME = 30000;  // milliseconds
const int MAX_ERRORS = 4;

} // namespace

struct WorldList::Hidden {
    std::map<int, World> worlds;  // by id
    int size = 0;                 // of the list as it was sent
    size_t next = 1;              // for next()
    int64_t start = 0, end = 0;
    int errors = 0;
    int length = 0;
    Array<int8_t> bytes;  // of the list
};

namespace {

typedef WorldList::Hidden Hidden;

int fail(Hidden& my, int error) {
    theClient().protocol.close();
    theClient().worlds.step = IDLE;
    if (++my.errors > MAX_ERRORS) {
        my.errors = 0;
        return error;
    }
    theClient().worldListServer.switchPort();
    return NOT_YET;
}

void readWorlds(Hidden& my, Buffer& in) {
    theClient().worlds.countries.assign(in.gsmarts(), WorldList::Country());
    for (WorldList::Country& country : theClient().worlds.countries) {
        country.flag = in.gsmarts();
        country.name = in.gjstr2();
    }
    theClient().worlds.minId = in.gsmarts();
    theClient().worlds.maxId = in.gsmarts();
    my.size = in.gsmarts();
    theClient().worlds.sorted.clear();
    my.worlds.clear();
    for (int i = 0; i < my.size; i++) {
        const int id = theClient().worlds.minId + in.gsmarts();
        World& world = my.worlds[id];
        world.id = id;
        world.country = in.g1();
        world.flags = in.g4();
        world.activity = in.gjstr2();
        world.hostname = in.gjstr2();
    }
    theClient().worlds.checksum = in.g4();
    theClient().worlds.loaded = true;
}

// The worlds are only in it if they have changed.
bool readList(Hidden& my, Buffer& in) {
    if (in.g1() != 1) return false;
    if (in.g1() == 1) readWorlds(my, in);
    for (int i = 0; i < my.size; i++) {
        const auto world = my.worlds.find(theClient().worlds.minId + in.gsmarts());
        const int players = in.g2();
        if (world != my.worlds.end()) world->second.players = players == 65535 ? -1 : players;
    }
    theClient().worlds.sorted.clear();
    for (const auto& world : my.worlds) theClient().worlds.sorted.push_back(&world.second);
    return true;
}

int advance(Hidden& my) {
    if (theClient().worlds.step == IDLE) {
        if (MonotonicClock::currentTimeMillis() - REFRESH_TIME < my.end) return DONE;
        if (theClient().jsonConfig != nullptr) {
            theClient().worldListServer.host = theClient().jsonConfig->ip_management;
            theClient().worldListServer.port = theClient().jsonConfig->wl_port;
        }
        theClient().protocol.socket = Connection::open(theClient().worldListServer.host, theClient().worldListServer.port);
        my.start = MonotonicClock::currentTimeMillis();
        theClient().worlds.step = ASK;
    }
    if (my.start + MAX_TIME < MonotonicClock::currentTimeMillis()) return fail(my, TIMED_OUT);
    if (theClient().worlds.step == ASK) {
        if (theClient().protocol.socket->state() == Connection::FAILED) return fail(my, NO_CONNECTION);
        if (theClient().protocol.socket->state() != Connection::OPEN) return NOT_YET;
        Packet& out = theClient().protocol.outboundBuffer;
        out.offset = 0;
        out.p1(255);
        out.p4(theClient().worlds.loaded ? theClient().worlds.checksum : 0);
        const int answer = theClient().protocol.ask(out);
        if (answer != 0) return fail(my, answer);
        theClient().worlds.step = READ_LENGTH;
    }
    if (theClient().worlds.step == READ_LENGTH) {
        if (theClient().protocol.socket->available() < 2) return NOT_YET;
        const int high = theClient().protocol.socket->read();
        my.bytes = Array<int8_t>(high << 8 | theClient().protocol.socket->read());
        my.length = 0;
        theClient().worlds.step = READ_LIST;
    }
    const int available = std::min(theClient().protocol.socket->available(), my.bytes.length() - my.length);
    theClient().protocol.socket->read(my.bytes.data() + my.length, available);
    my.length += available;
    if (available == 0 || my.length < my.bytes.length()) return NOT_YET;
    Buffer in(my.bytes);
    if (!readList(my, in)) return fail(my, UNREADABLE);
    theClient().protocol.close();
    my.bytes = nullptr;
    my.errors = 0;
    my.end = MonotonicClock::currentTimeMillis();
    theClient().worlds.step = IDLE;
    return DONE;
}

// Less than 0 if a comes first
int compare(const World& a, const World& b, int order, bool isReversed) {
    const auto byFlag = [&](World::Flag flag) { return (int)a.has(flag) - (int)b.has(flag); };
    int result = 0;
    switch (order) {
        case WorldList::BY_PLAYERS: {
            // Those that are offline are at the end, either way.
            const auto playersOf = [=](const World& world) { return world.players == -1 && !isReversed ? 2001 : world.players; };
            result = playersOf(a) - playersOf(b);
            break;
        }
        case WorldList::BY_COUNTRY:
            result = theClient().worlds.countryOf(a).name.compareAlphabetically(theClient().worlds.countryOf(b).name);
            break;
        case WorldList::BY_ACTIVITY: {
            // And so are those with nothing special.
            const bool aHas = !(a.activity == "-"), bHas = !(b.activity == "-");
            if (aHas != bHas) return aHas ? -1 : 1;
            result = aHas ? a.activity.compareAlphabetically(b.activity) : 0;
            break;
        }
        case WorldList::BY_LOOT_SHARE:
            result = byFlag(World::LOOT_SHARE);
            break;
        case WorldList::BY_QUICK_CHAT:
            result = byFlag(World::QUICK_CHAT);
            break;
        case WorldList::BY_PVP:
            result = byFlag(World::PVP);
            break;
        case WorldList::BY_MEMBERS:
            result = byFlag(World::MEMBERS);
            break;
        default:
            result = a.id - b.id;
    }
    return isReversed ? -result : result;
}

// Quicksort, as the original does it: which of two equal worlds is first depends on that.
template <typename IsAfter>
void sortPart(int low, int high, const IsAfter& isAfter) {
    if (high <= low) return;
    std::vector<const World*>& worlds = theClient().worlds.sorted;
    const World* const middle = worlds[(low + high) / 2];
    std::swap(worlds[(low + high) / 2], worlds[high]);
    int place = low;
    for (int i = low; i < high; i++) {
        if (!isAfter(*worlds[i], *middle)) std::swap(worlds[i], worlds[place++]);
    }
    std::swap(worlds[high], worlds[place]);
    sortPart(low, place - 1, isAfter);
    sortPart(place + 1, high, isAfter);
}

} // namespace

WorldList::WorldList() : hidden(new Hidden()) {}
WorldList::~WorldList() = default;

int WorldList::fetch() {
    Hidden& my = *hidden;
    try {
        return advance(my);
    } catch (const IoError&) {
        return fail(my, BROKEN);
    }
}

const World* WorldList::find(int id) {
    Hidden& my = *hidden;
    const auto world = my.worlds.find(id);
    return world == my.worlds.end() ? nullptr : &world->second;
}

const WorldList::Country& WorldList::countryOf(const World& world) {
    static const Country NONE = {};
    return world.country < (int)countries.size() ? countries[world.country] : NONE;
}

const World* WorldList::first() {
    Hidden& my = *hidden;
    my.next = 0;
    return next();
}

const World* WorldList::next() { Hidden& my = *hidden; return my.next < sorted.size() ? sorted[my.next++] : nullptr; }

bool WorldList::hopWorld(int id) {
    const World* const world = find(id);
    if (world == nullptr) return false;
    theClient().gameServer.host = world->hostname.toUtf8();
    theClient().user.worldId = id;
    if (theClient().modeWhere != 0) theClient().gameServer.port = theClient().gameServer.defaultPort = theClient().gameServer.alternatePort = id + 43594;
    return true;
}

void WorldList::sort(int order, bool isReversed, int thenBy, bool isThenReversed) {
    sortPart(0, (int)sorted.size() - 1, [=](const World& a, const World& b) {
        const int first = compare(a, b, order, isReversed);
        return (first != 0 || thenBy == -1 ? first : compare(a, b, thenBy, isThenReversed)) > 0;
    });
}

} // namespace rt4
