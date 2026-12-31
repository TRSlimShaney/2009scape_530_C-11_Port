// What the client does with the servers besides the game itself, against one held in memory: connections
// that fail, the account it asks for, and the list of the worlds and its order.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "../support/TheClient.h"
#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5CacheQueue.h"
#include "cache/Js5CacheRequest.h"
#include "core/Object.h"
#include "core/QuickExit.h"
#include "core/Errors.h"
#include "core/Base37.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"
#include "core/Packet.h"
#include "net/Connection.h"
#include "net/CreateManager.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/WebPage.h"
#include "net/WorldList.h"
#include "platform/Net.h"
#include "world/Player.h"
#include "world/User.h"

using namespace rt4;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

typedef std::vector<int> Bytes;

struct Network : public platform::Network {
    Bytes answer;    // of each connection
    Bytes received;  // by the last one
    std::vector<int> refusedPorts, ports;
    std::string opened;
    bool isBroken = false;  // sending fails
    int room = 1 << 20;     // for what is sent without waiting

    struct Socket : public platform::Socket {
        explicit Socket(Network& network) : network(network), left(network.answer) { network.received.clear(); }
        int available() override { return (int)left.size(); }
        int receive(int8_t* to, int length) override {
            const int n = std::min(length, available());
            std::copy(left.begin(), left.begin() + n, to);
            left.erase(left.begin(), left.begin() + n);
            return n;
        }
        void send(const int8_t* from, int length) override {
            if (network.isBroken) throw IoError("broken");
            for (int i = 0; i < length; i++) network.received.push_back(from[i] & 0xFF);
        }
        int sendSome(const int8_t* from, int length) override {
            const int count = std::min(length, network.room);
            send(from, count);
            return count;
        }
        Network& network;
        Bytes left;
    };

    void start(const std::function<void()>& job) override { job(); }
    std::unique_ptr<platform::Socket> connect(const std::string&, int port) override {
        ports.push_back(port);
        if (std::find(refusedPorts.begin(), refusedPorts.end(), port) != refusedPorts.end()) throw IoError("refused");
        return std::unique_ptr<platform::Socket>(new Socket(*this));
    }
    std::string hostName(int) override { return "a.name"; }
    void openBrowser(const std::string& url) override { opened = url; }
};

Network network;

void connections() {
    network.refusedPorts = {1};
    expect(Connection::open(theClient(), "host", 1)->state() == Connection::FAILED, "a refused connection has failed");
    const Owned<Connection> connection = Connection::open(theClient(), "host", 2);
    expect(connection->state() == Connection::OPEN, "another is open");
    const int8_t bytes[] = {1, 2, 3};
    for (int i = 0; i < 1000; i++) connection->write(bytes, 3);  // its other thread sends them
    connection->close();
    bool isAll = network.received.size() == 3000;
    for (size_t i = 0; i < network.received.size(); i++) isAll = isAll && network.received[i] == (int)(i % 3) + 1;
    expect(isAll, "closing sends what is left, in order");
    expect(connection->available() == 0 && connection->read() == 0, "a closed one has nothing");

    network.isBroken = true;
    const Owned<Connection> broken = Connection::open(theClient(), "host", 2);
    bool hasThrown = false;
    for (int i = 0; i < 5000 && !hasThrown; i++) {
        try {
            broken->write(bytes, 1);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        } catch (const IoError&) {
            hasThrown = true;
        }
    }
    expect(hasThrown, "a failure to send shows at a later write");
    network.isBroken = false;

    Connection::refuseNew(theClient());
    expect(Connection::open(theClient(), "host", 2)->state() == Connection::FAILED, "::breakcon refuses new ones");
    MonotonicClock::leapMillis += 6000;
    expect(Connection::open(theClient(), "host", 2)->state() == Connection::OPEN, "for a while");
    expect(HostName::find(0x7F000001)->text() == (OneThread::isOn() ? "127.0.0.1" : "a.name"), "an address has a name, unless the game would wait for it");
    WebPage::open("http://a.b/c?d=1");
    expect(network.opened == "http://a.b/c?d=1", "a web page is opened");
    WebPage::open("http://a.b/\"&calc");
    WebPage::open("file:///c:/x");
    expect(network.opened == "http://a.b/c?d=1", "nothing else is");
}

// With one thread, what doesn't fit goes later
void crowdedConnection() {
    network.room = 2;
    const Owned<Connection> connection = Connection::open(theClient(), "host", 2);
    const int8_t bytes[] = {1, 2, 3, 4, 5};
    connection->write(bytes, 5);
    expect(network.received == Bytes({1, 2}), "as much is sent as fits");
    connection->available();
    connection->check();
    expect(network.received == Bytes({1, 2, 3, 4, 5}), "the rest later, in order");
    network.room = 0;
    bool hasThrown = false;
    for (int i = 0; i < 1000 && !hasThrown; i++) {
        try {
            connection->write(bytes, 5);
        } catch (const IoError&) {
            hasThrown = true;
        }
    }
    expect(hasThrown, "a server that takes nothing is given up");
    network.room = 1 << 20;
}

// With one thread, the disk waits for work()
void diskQueue() {
    const char* const names[] = {"one-thread-data.tmp", "one-thread-index.tmp"};
    for (const char* name : names) std::remove(name);
    {
        const Owned<FileOnDisk> data = makeOwned<FileOnDisk>(names[0], FileOnDisk::READ_WRITE), index = makeOwned<FileOnDisk>(names[1], FileOnDisk::READ_WRITE);
        const Owned<Cache> cache = makeOwned<Cache>(3, data, index, 1000);
        Js5CacheQueue queue;
        Array<int8_t> bytes(700);
        for (int i = 0; i < 700; i++) bytes[i] = (int8_t)i;
        queue.write(cache, 1, bytes);
        const Ref<Js5CacheRequest> later = queue.read(cache, 1);
        expect(queue.size() == 2 && later->incomplete, "the disk isn't used at once");
        expect(queue.readSynchronous(cache, 1)->getData() == bytes, "what waits to be written can be read");
        for (int i = 0; i < 10; i++) queue.work();
        const Array<int8_t> read = later->getData();
        bool isSame = queue.size() == 0 && !later->incomplete && read != nullptr && read.length() == 700;
        for (int i = 0; isSame && i < 700; i++) isSame = read[i] == bytes[i];
        expect(isSame, "then it is written and read, in order");
    }
    for (const char* name : names) std::remove(name);
}

void run(int cycles) {
    for (int i = 0; i < cycles && theClient().accountCreation.step != 0; i++) theClient().accountCreation.loop();
}

void account() {
    theClient().gameServer.port = theClient().gameServer.defaultPort = 43594;
    theClient().gameServer.alternatePort = 443;
    network.refusedPorts.clear();
    network.answer = {2};
    theClient().accountCreation.checkInfo(1990, 77, 5, 11);
    expect(theClient().accountCreation.reply == -3, "no answer yet");
    run(5);
    expect(network.received == Bytes({147, 5, 11, 1990 >> 8, 1990 & 0xFF, 0, 77}), "a birthday and a country are asked about");
    expect(theClient().accountCreation.reply == 2 && theClient().accountCreation.step == 0 && theClient().protocol.socket == nullptr, "and the answer is kept");

    network.answer = {21, 2};
    for (const char* name : {"zezima1", "bob_x"}) {
        const int64_t bits = Text(name).toBase37();
        for (int shift = 56; shift >= 0; shift -= 8) network.answer.push_back((int)(bits >> shift & 255));
    }
    theClient().accountCreation.checkName(Text("zezima").toBase37());
    run(5);
    expect(network.received == Bytes({186, 'z', 'e', 'z', 'i', 'm', 'a', 0}), "a name is asked about");
    expect(theClient().accountCreation.reply == 21 && theClient().accountCreation.suggestedNames.size() == 2 && theClient().accountCreation.suggestedNames[0] == "zezima1" &&
               theClient().accountCreation.suggestedNames[1] == "bob_x", "and others are suggested");

    network.refusedPorts = {43594};
    network.ports.clear();
    network.answer = {2};
    theClient().accountCreation.createAccount(1, 2, 3, "secret", Text("bob").toBase37(), 1980);
    run(5);
    expect(network.ports == Bytes({43594, 443}) && theClient().accountCreation.reply == 2, "the other port is tried when one fails");
    expect(network.received.size() > 2 && network.received[0] == 36 && network.received[1] == (int)network.received.size() - 2, "a new account is asked for");
    size_t longest = 0;
    for (int i = 0; i < 200; i++) {  // the random numbers in it make some a byte longer
        network.answer = {2};
        theClient().accountCreation.createAccount(1, 2, 3, "secret", Text("bob").toBase37(), 1980);
        run(5);
        longest = std::max(longest, network.received.size());
    }
    expect(longest == 2 + 130 && theClient().accountCreation.reply == 2, "whatever its length is when encrypted: " + std::to_string(longest));
    network.refusedPorts = {43594, 443};
    theClient().accountCreation.checkInfo(1990, 77, 5, 11);
    run(5);
    expect(theClient().accountCreation.reply == -4 && theClient().accountCreation.step == 0, "but only once");
    network.refusedPorts.clear();
    network.answer = {21};
    theClient().accountCreation.checkInfo(1990, 77, 5, 11);
    run(10000);
    expect(theClient().accountCreation.reply == -5, "a server that doesn't go on is given up");
}

// A login or a change of world begins with something encrypted, too.
void login() {
    theClient().user.worldId = -1;
    int longest = 0;
    bool hasThrown = false;
    for (int i = 0; i < 200 && !hasThrown; i++) {
        try {
            theClient().login.startLogin("bob", "secret", 0);
            longest = std::max(longest, (int)theClient().protocol.outboundBuffer.offset);
        } catch (const std::exception&) {
            hasThrown = true;
        }
    }
    expect(!hasThrown && longest == 2 + 130, "a login begins whatever its length is when encrypted: " + std::to_string(longest));
}

std::string order() {
    std::string ids;
    for (const World* world = theClient().worlds.first(); world != nullptr; world = theClient().worlds.next()) ids += std::to_string(world->id) + " ";
    return ids;
}

void worlds() {
    theClient().worldListServer.port = theClient().worldListServer.defaultPort = 43595;
    theClient().worldListServer.alternatePort = 43596;
    Buffer list(1000);
    const auto text = [&](const char* s) {
        list.p1(0);
        list.pjstr(s);
    };
    list.p1(1);
    list.p1(1);
    list.p1(2);  // countries
    list.p1(7);
    text("Zed");
    list.p1(9);
    text("Abc");
    list.p1(1);  // from world 1 to 6: five
    list.p1(6);
    list.p1(5);
    const struct { int id, country, flags; const char* activity; int players; } all[] = {
        {1, 0, 1, "-", 50}, {2, 1, 0, "Trade", 65535}, {3, 0, 4, "Chat", 900}, {4, 1, 9, "-", 7}, {6, 0, 1, "Wars", 200}};
    for (const auto& world : all) {
        list.p1(world.id - 1);
        list.p1(world.country);
        list.p4(world.flags);
        text(world.activity);
        text("host");
    }
    list.p4(1234);
    for (const auto& world : all) {
        list.p1(world.id - 1);
        list.p2(world.players);
    }
    network.answer = {0, list.offset >> 8, list.offset & 0xFF};
    for (int i = 0; i < list.offset; i++) network.answer.push_back(list.data[i] & 0xFF);
    expect(theClient().worlds.fetch() == 0 && theClient().worlds.loaded && network.received == Bytes({255, 0, 0, 0, 0}), "the list of the worlds is fetched");
    expect(order() == "1 2 3 4 6 ", "by number at first: " + order());
    const World* const second = theClient().worlds.find(2);
    expect(second != nullptr && second->players == -1 && theClient().worlds.countryOf(*second).name == "Abc" && theClient().worlds.find(5) == nullptr, "a world is found");
    const auto sorted = [](int by, bool isReversed, int thenBy, bool isThenReversed) {
        theClient().worlds.sort(by, isReversed, thenBy, isThenReversed);
        return order();
    };
    expect(sorted(WorldList::BY_PLAYERS, false, -1, false) == "4 1 6 3 2 ", "by players: " + order());
    expect(sorted(WorldList::BY_PLAYERS, true, -1, false) == "3 6 1 4 2 ", "and the other way, those that are off still last: " + order());
    expect(sorted(WorldList::BY_COUNTRY, false, WorldList::BY_ID, true) == "4 2 6 3 1 ", "by country and then number: " + order());
    expect(sorted(WorldList::BY_ACTIVITY, false, WorldList::BY_ID, false) == "3 2 6 1 4 ", "by activity: " + order());
    expect(sorted(WorldList::BY_ACTIVITY, true, WorldList::BY_ID, false) == "6 2 3 1 4 ", "and the other way, those without still last: " + order());
    expect(sorted(WorldList::BY_MEMBERS, true, WorldList::BY_PLAYERS, false) == "4 1 6 3 2 ", "those for members first: " + order());
    expect(sorted(WorldList::BY_ID, false, -1, false) == "1 2 3 4 6 ", "by number again");
    expect(theClient().worlds.hopWorld(3) && theClient().user.worldId == 3 && theClient().gameServer.host == "host" && !theClient().worlds.hopWorld(5), "one is chosen");

    expect(theClient().worlds.fetch() == 0, "it isn't fetched again at once");
    MonotonicClock::leapMillis += 6000;
    network.answer = {0, 0, 2 + 15, 1, 0};
    for (const auto& world : all) network.answer.insert(network.answer.end(), {world.id - 1, 0, world.id});
    expect(theClient().worlds.fetch() == 0 && network.received == Bytes({255, 0, 0, 1234 >> 8, 1234 & 0xFF}) && theClient().worlds.find(6)->players == 6, "later only the players");
    MonotonicClock::leapMillis += 6000;
    network.refusedPorts = {43595, 43596};
    int result = -1, tries = 0;
    for (; result == -1 && tries < 20; tries++) result = theClient().worlds.fetch();
    expect(result == 1001 && tries == 5, "five failures are too many");
}

} // namespace

int main() {
    setUpClient();
    platform::network = &network;
    try {
        connections();
        account();
        login();
        worlds();
        OneThread::turn(true);
        connections();
        crowdedConnection();
        diskQueue();
    } catch (const std::exception& t) {
        expect(false, t.what());
    }
    std::printf(failures ? "%d FAILED\n" : "PASS\n", failures);
    std::fflush(stdout);
    quickExit(failures ? 1 : 0);
}
