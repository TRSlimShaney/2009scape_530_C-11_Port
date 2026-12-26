#include "client/Archives.h"

#include <algorithm>
#include <string>

#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5CachedResourceProvider.h"
#include "cache/Js5MasterIndex.h"
#include "cache/Js5NetQueue.h"
#include "cache/UserFolder.h"
#include "client/Client.h"
#include "config/GlobalJsonConfig.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "net/Connection.h"

namespace rt4 {

Borrowed<Js5> Archives::all[COUNT];
Borrowed<Js5CachedResourceProvider> Archives::providers[COUNT];
Owned<Js5NetQueue> Archives::netQueue;

namespace {

const struct {
    int weight;  // in percent, of its index
    bool keepsPacked, isPrefetched, keepsUnpacked;
} KINDS[Archives::COUNT] = {
    {4, true, true, false}, {4, true, true, false}, {1, false, true, true},   {2, true, true, false},  {6, true, true, false},  {4, false, true, false}, {2, false, false, false},
    {49, true, true, false}, {2, true, true, false}, {2, true, true, false},   {2, true, true, false},  {2, true, true, false},  {2, true, true, false},  {2, true, true, false},
    {2, true, false, false}, {2, true, true, false}, {1, true, true, false},   {1, true, true, false},  {1, true, true, false},  {1, true, true, false},  {1, true, true, false},
    {1, true, true, false},  {1, true, true, false}, {1, false, true, false},  {1, true, true, false},  {1, true, true, false},  {1, false, true, false}, {1, true, true, false}};
const int COMPUTER_ID = 24;  // bytes
const int REVISION = 530;

// What the server answers, or what went wrong
enum Response { NONE = -1, OUT_OF_DATE = 6, FULL = 7, FULL_TOO = 9, CANT_CONNECT = 1000, NO_ANSWER = 1001, BROKEN = 1002 };

Owned<FileOnDisk> s_computerId, s_data, s_masterIndexFile, s_indexFiles[Archives::COUNT];
Owned<Cache> s_masterCache, s_caches[Archives::COUNT];
Owned<Js5CacheQueue> s_cacheQueue;
Owned<Js5MasterIndex> s_masterIndex;  // and what gets each archive
Owned<Js5> s_archives[Archives::COUNT];

// The connection until the queue has it
enum { CONNECT, CONNECTING, GREET, WAIT, HAND_OVER } s_step = CONNECT;
Owned<Connection> s_connection;
int s_delay = 0;  // cycles until the next
int s_previousErrors = 0;
int64_t s_greetTime;

bool isPlaying() { return Client::state != Client::LOADING && Client::state != Client::TITLE && Client::state != Client::LOADING_TITLE_MAP; }

void fail(int response) {
    Archives::netQueue->errors++;
    Archives::netQueue->response = response;
    s_connection = nullptr;
    s_step = CONNECT;
}

void connect() {
    const bool isLoading = Client::state == Client::STARTING || Client::state == Client::LOADING;
    try {
        if (s_step == CONNECT) {
            if (GlobalJsonConfig::instance != nullptr) {
                Client::gameServer.host = GlobalJsonConfig::instance->ip_management;
                Client::gameServer.port = GlobalJsonConfig::instance->server_port + Client::worldListId;
            }
            s_connection = Connection::open(Client::gameServer.host, Client::gameServer.port);
            s_step = CONNECTING;
        }
        if (s_step == CONNECTING) {
            if (s_connection->state() == Connection::FAILED) return fail(CANT_CONNECT);
            if (s_connection->state() == Connection::OPEN) s_step = GREET;
        }
        if (s_step == GREET) {
            Buffer greeting(5);
            greeting.p1(15);
            greeting.p4(REVISION);
            s_connection->write(greeting.data.data(), 5);
            s_step = WAIT;
            s_greetTime = MonotonicClock::currentTimeMillis();
        }
        if (s_step == WAIT) {
            if (isLoading || s_connection->available() > 0) {
                const int response = s_connection->read();
                if (response != 0) return fail(response);
                s_step = HAND_OVER;
            } else if (MonotonicClock::currentTimeMillis() - s_greetTime > 30000) {
                return fail(NO_ANSWER);
            }
        }
        if (s_step == HAND_OVER) {
            Archives::netQueue->start(isPlaying(), std::move(s_connection));
            s_step = CONNECT;
        }
    } catch (const IoError&) {
        fail(BROKEN);
    }
}

// After failures there is a pause before the next try, on the other port. After too many it is given up.
const char* checkErrors() {
    const int errors = Archives::netQueue->errors, response = Archives::netQueue->response;
    if (s_previousErrors < errors) {
        s_delay = std::min(250 * (errors - 1), 3000);
        Client::gameServer.switchPort();
        if (errors >= 2 && response == OUT_OF_DATE) return "js5connect_outofdate";
        if (errors >= 4 && response == NONE) return "js5crc";
        if (errors >= 4 && (Client::state == Client::STARTING || Client::state == Client::LOADING)) {
            if (response == FULL || response == FULL_TOO) return "js5connect_full";
            return response > 0 ? "js5connect" : "js5io";
        }
    }
    s_previousErrors = errors;
    return nullptr;
}

} // namespace

void Archives::openFiles(int cacheId) {
    const auto open = [&](const std::string& name, int64_t most) { return UserFolder::openCacheFile(cacheId, "runescape", "main_file_cache." + name, most); };
    s_cacheQueue = makeOwned<Js5CacheQueue>();
    netQueue = makeOwned<Js5NetQueue>();
    s_computerId = UserFolder::openCacheFile(cacheId, "", "random.dat", COMPUTER_ID + 1);
    s_data = open("dat2", 100 << 20);
    s_masterIndexFile = open("idx255", 1 << 20);
    for (int i = 0; i < COUNT; i++) s_indexFiles[i] = open("idx" + std::to_string(i), 1 << 20);
    s_masterCache = makeOwned<Cache>(255, s_data, s_masterIndexFile, 500000);
}

bool Archives::open() {
    if (s_masterIndex == nullptr) s_masterIndex = makeOwned<Js5MasterIndex>(netQueue, s_cacheQueue);
    if (!s_masterIndex->isReady()) return false;
    for (int i = 0; i < COUNT; i++) {
        if (s_data != nullptr) s_caches[i] = makeOwned<Cache>(i, s_data, s_indexFiles[i], 1000000);
        providers[i] = s_masterIndex->getResourceProvider(i, s_caches[i], s_masterCache);
        if (KINDS[i].isPrefetched) providers[i]->prefetchAll();
        s_archives[i] = makeOwned<Js5>(providers[i], !KINDS[i].keepsPacked, !KINDS[i].keepsUnpacked);
        all[i] = s_archives[i];
    }
    return true;
}

int Archives::indexPercentage() {
    int total = 0;
    for (int i = 0; i < COUNT; i++) total += providers[i]->getIndexPercentageComplete() * KINDS[i].weight / 100;
    return total;
}

const char* Archives::update() {
    if (!netQueue->loop()) {
        const char* const problem = checkErrors();
        if (problem != nullptr) return problem;
        if (s_delay > 0) s_delay--;
        else connect();
    }
    if (s_masterIndex != nullptr) s_masterIndex->processResourceProviders();
    return nullptr;
}

void Archives::close() {
    if (netQueue == nullptr) return;
    netQueue->quit();
    s_cacheQueue->quit();
    for (const Owned<FileOnDisk>* const file : {&s_data, &s_masterIndexFile, &s_computerId}) if (*file != nullptr) (*file)->close();
    for (const Owned<FileOnDisk>& file : s_indexFiles) if (file != nullptr) file->close();
}

void Archives::writeComputerId(Buffer& out) {
    const Array<int8_t> bytes(COMPUTER_ID);
    if (s_computerId != nullptr) {
        bool isKnown = false;
        try {
            s_computerId->readFully(0, bytes.data(), COMPUTER_ID);
            isKnown = std::any_of(bytes.begin(), bytes.end(), [](int8_t byte) { return byte != 0; });
        } catch (const Error&) {
        }
        if (!isKnown) std::fill(bytes.begin(), bytes.end(), (int8_t)-1);
    }
    out.pdata(bytes, COMPUTER_ID);
}

void Archives::keepComputerId(const int8_t* bytes) {
    if (s_computerId != nullptr) s_computerId->write(0, bytes, COMPUTER_ID);
}

} // namespace rt4
