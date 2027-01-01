#include "client/Archives.h"

#include <algorithm>
#include <string>

#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5Compression.h"
#include "cache/Js5CachedResourceProvider.h"
#include "cache/Js5MasterIndex.h"
#include "cache/MediaFiles.h"
#include "cache/Js5NetQueue.h"
#include "cache/UserFolder.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "config/GlobalJsonConfig.h"
#include "core/Buffer.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "net/Connection.h"
#include "platform/Net.h"

namespace rt4 {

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
const int PATIENCE = 1500;  // cycles between two tries when it goes on without the server

// What the server answers, or what went wrong
enum Response { NONE = -1, OUT_OF_DATE = 6, FULL = 7, FULL_TOO = 9, CANT_CONNECT = 1000, NO_ANSWER = 1001, BROKEN = 1002 };

bool isPlaying(Client& client) { return client.state != Client::LOADING && client.state != Client::TITLE && client.state != Client::LOADING_TITLE_MAP; }

enum Step { CONNECT, CONNECTING, GREET, WAIT, HAND_OVER };
} // namespace

struct Archives::Hidden {
    Owned<FileOnDisk> computerId, data, masterIndexFile, indexFiles[Archives::COUNT];
    Owned<Cache> masterCache, caches[Archives::COUNT];
    Owned<Js5CacheQueue> cacheQueue;
    Owned<Js5MasterIndex> masterIndex;  // and what gets each archive
    bool isWithoutServer = false;       // the list is of what the drive has
    Owned<Js5> archives[Archives::COUNT];
    // The connection until the queue has it
    Step step = CONNECT;
    Owned<Connection> connection;
    int delay = 0;  // cycles until the next
    int previousErrors = 0;
    int64_t greetTime;
};

namespace {

typedef Archives::Hidden Hidden;

void fail(Client& client, Hidden& my, int response) {
    client.archives.netQueue->errors++;
    client.archives.netQueue->response = response;
    my.connection = nullptr;
    my.step = CONNECT;
}

void connect(Client& client, Hidden& my) {
    const bool isLoading = client.state == Client::STARTING || client.state == Client::LOADING;
    try {
        if (my.step == CONNECT) {
            if (client.jsonConfig != nullptr) {
                client.gameServer.host = client.jsonConfig->ip_management;
                client.gameServer.port = client.jsonConfig->server_port + client.worldListId;
            }
            my.connection = Connection::open(client, client.gameServer.host, client.gameServer.port);
            my.step = CONNECTING;
        }
        if (my.step == CONNECTING) {
            if (my.connection->state() == Connection::FAILED) return fail(client, my, CANT_CONNECT);
            if (my.connection->state() == Connection::OPEN) my.step = GREET;
        }
        if (my.step == GREET) {
            Buffer greeting(5);
            greeting.p1(15);
            greeting.p4(REVISION);
            my.connection->write(greeting.data.data(), 5);
            my.step = WAIT;
            my.greetTime = MonotonicClock::currentTimeMillis();
        }
        if (my.step == WAIT) {
            if (isLoading || my.connection->available() > 0) {
                const int response = my.connection->read();
                if (response != 0) return fail(client, my, response);
                my.step = HAND_OVER;
            } else if (MonotonicClock::currentTimeMillis() - my.greetTime > 30000) {
                return fail(client, my, NO_ANSWER);
            }
        }
        if (my.step == HAND_OVER) {
            client.archives.netQueue->start(isPlaying(client), std::move(my.connection));
            my.step = CONNECT;
        }
    } catch (const IoError&) {
        fail(client, my, BROKEN);
    }
}

// After failures there is a pause before the next try, on the other port. After too many it is given up.
const char* checkErrors(Client& client, Hidden& my) {
    const int errors = client.archives.netQueue->errors, response = client.archives.netQueue->response;
    if (my.previousErrors < errors) {
        my.delay = std::min(250 * (errors - 1), 3000);
        client.gameServer.switchPort();
        if (errors >= 2 && response == OUT_OF_DATE) return "js5connect_outofdate";
        if (my.isWithoutServer) my.delay = PATIENCE;
        if (errors >= 4 && response == NONE) return "js5crc";
        if (!my.isWithoutServer && errors >= 4 && (client.state == Client::STARTING || client.state == Client::LOADING)) {
            if (response == FULL || response == FULL_TOO) return "js5connect_full";
            return response > 0 ? "js5connect" : "js5io";
        }
    }
    my.previousErrors = errors;
    return nullptr;
}

} // namespace

Archives::Archives(Client& client) : client_(client), hidden(new Hidden()) {}
Archives::~Archives() = default;

void Archives::openFiles(int cacheId) {
    Hidden& my = *hidden;
    const auto open = [&](const std::string& name, int64_t most) { return UserFolder::openCacheFile(cacheId, "runescape", "main_file_cache." + name, most); };
    my.cacheQueue = makeOwned<Js5CacheQueue>();
    netQueue = makeOwned<Js5NetQueue>();
    my.computerId = UserFolder::openCacheFile(cacheId, "", "random.dat", COMPUTER_ID + 1);
    my.data = open("dat2", 100 << 20);
    my.masterIndexFile = open("idx255", 1 << 20);
    for (int i = 0; i < COUNT; i++) my.indexFiles[i] = open("idx" + std::to_string(i), 1 << 20);
    my.masterCache = makeOwned<Cache>(255, my.data, my.masterIndexFile, 500000);
}

Array<int8_t> Archives::readEarly(Id archive, int group) const {
    Hidden& my = *hidden;
    if (my.data == nullptr || my.indexFiles[archive] == nullptr) return nullptr;
    try {
        const Array<int8_t> packed = Cache(archive, my.data, my.indexFiles[archive], 1000000).read(group);
        return packed == nullptr ? packed : Js5Compression::uncompress(packed);
    } catch (const Error& error) {
        reportError(error);
        return nullptr;
    }
}

bool Archives::open() {
    Hidden& my = *hidden;
    if (my.masterIndex == nullptr) my.masterIndex = makeOwned<Js5MasterIndex>(netQueue, my.cacheQueue);
    if (!my.masterIndex->isReady()) {
        // Not in the original: a console that reaches no server goes on with what its drive has, as far as that goes.
        // One try is enough where there is no network; a server has a second one, on its other port.
        if (!ConsoleProfile::isOn() || netQueue->errors < (platform::network->isMissing() ? 1 : 2) || !my.masterIndex->makeFrom(*my.masterCache, COUNT)) return false;
        my.isWithoutServer = true;
        my.delay = PATIENCE;
    }
    for (int i = 0; i < COUNT; i++) {
        if (my.data != nullptr) my.caches[i] = makeOwned<Cache>(i, my.data, my.indexFiles[i], 1000000);
        providers[i] = my.masterIndex->getResourceProvider(i, my.caches[i], my.masterCache);
        if (KINDS[i].isPrefetched) providers[i]->prefetchAll();
        my.archives[i] = makeOwned<Js5>(providers[i], !KINDS[i].keepsPacked, !KINDS[i].keepsUnpacked, ConsoleProfile::isOn());
        all[i] = my.archives[i];
        if (client_.mediaFiles.isOpen()) my.archives[i]->useMedia(client_.mediaFiles, i, mediaKind(i));
        my.archives[i]->keepsFilesByPlace = i == LOCS;
    }
    return true;
}

bool Archives::isWithoutServer() const { return hidden->isWithoutServer; }

int Archives::mediaKind(int archive) {
    return archive == MODELS ? MediaFiles::MODEL : archive == SAMPLES ? MediaFiles::SAMPLE : archive == SOUNDS ? MediaFiles::EFFECT : MediaFiles::GROUP + archive;
}

int Archives::indexPercentage() {
    int total = 0;
    for (int i = 0; i < COUNT; i++) total += providers[i]->getIndexPercentageComplete() * KINDS[i].weight / 100;
    return total;
}

const char* Archives::update() {
    Hidden& my = *hidden;
    my.cacheQueue->work();
    if (!netQueue->loop()) {
        const char* const problem = checkErrors(client_, my);
        if (problem != nullptr) return problem;
        if (my.delay > 0) my.delay--;
        else connect(client_, my);
    }
    if (my.masterIndex != nullptr) my.masterIndex->processResourceProviders();
    return nullptr;
}

void Archives::close() {
    Hidden& my = *hidden;
    if (netQueue == nullptr) return;
    netQueue->quit();
    my.cacheQueue->quit();
    for (const Owned<FileOnDisk>* const file : {&my.data, &my.masterIndexFile, &my.computerId}) if (*file != nullptr) (*file)->close();
    for (const Owned<FileOnDisk>& file : my.indexFiles) if (file != nullptr) file->close();
}

void Archives::writeComputerId(Buffer& out) {
    Hidden& my = *hidden;
    const Array<int8_t> bytes(COMPUTER_ID);
    if (my.computerId != nullptr) {
        bool isKnown = false;
        try {
            my.computerId->readFully(0, bytes.data(), COMPUTER_ID);
            isKnown = std::any_of(bytes.begin(), bytes.end(), [](int8_t byte) { return byte != 0; });
        } catch (const Error&) {
        }
        if (!isKnown) std::fill(bytes.begin(), bytes.end(), (int8_t)-1);
    }
    out.pdata(bytes, COMPUTER_ID);
}

void Archives::keepComputerId(const int8_t* bytes) {
    Hidden& my = *hidden;
    if (my.computerId != nullptr) my.computerId->write(0, bytes, COMPUTER_ID);
}

} // namespace rt4
