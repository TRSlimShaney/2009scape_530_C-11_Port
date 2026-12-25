#include "rt4/WorldList.h"

#include "rt4/AbstractWorld.h"
#include "rt4/AudioChannel.h"
#include "rt4/Buffer.h"
#include "rt4/BufferedSocket.h"
#include "rt4/GameShell.h"
#include "rt4/GlobalJsonConfig.h"
#include "rt4/JagString.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Packet.h"
#include "rt4/Player.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/ScriptRunner.h"
#include "rt4/SignLink.h"
#include "rt4/World.h"
#include "rt4/WorldInfo.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<JagString> WorldList::URL_PARAM_SETTINGS;
jvm::Ref<JagString> WorldList::HTTP_PROTOCOL;
jvm::Ref<JagString> WorldList::URL_PARAM_LANGUAGE;
jvm::Ref<JagString> WorldList::EMPTY_STRING;
jvm::Ref<JagString> WorldList::URL_PARAM_AFFILIATE;
jvm::Ref<JagString> WorldList::URL_PARAM_JAVA_FLAG;
jvm::Ref<JagString> WorldList::TRUE_STRING;
jvm::Ref<JagString> WorldList::FALSE_STRING;
jvm::Ref<JagString> WorldList::URL_PARAM_JAVASCRIPT;
jvm::Ref<JagString> WorldList::URL_PARAM_ADVERT;
jvm::Ref<JagString> WorldList::PORT_SEPARATOR;
jvm::Ref<JagString> WorldList::NO_ACTIVITY;
int WorldList::step = 0;
int64_t WorldList::openTime = INT64_C(0);
int64_t WorldList::closeTime = INT64_C(0);
bool WorldList::loaded = false;
int WorldList::bufferLen = 0;
jvm::JArray<int8_t> WorldList::buffer;
int WorldList::bufferOff = 0;
jvm::JArray<jvm::Ref<World> > WorldList::sorted;
int WorldList::size;
int WorldList::checksum;
jvm::JArray<jvm::Ref<WorldInfo> > WorldList::countries;
int WorldList::minId;
int WorldList::maxId;
jvm::JArray<jvm::Ref<World> > WorldList::worlds;
int WorldList::errors = 0;
int WorldList::worldPos = 1;

WorldList::WorldList() {
}

WorldList::~WorldList() {
}

int WorldList::fetch() {
    try {
        if (step == 0) {
            if (MonotonicClock::currentTimeMillis() - INT64_C(5000) < closeTime) {
                return 0;
            }
            if (GlobalJsonConfig::instance != nullptr) {
                client::worldListHostname = GlobalJsonConfig::instance->ip_management;
                client::worldListPort = GlobalJsonConfig::instance->wl_port;
            }
            Protocol::socketRequest = GameShell::signLink->openSocket(client::worldListHostname, client::worldListPort);
            openTime = MonotonicClock::currentTimeMillis();
            step = 1;
        }
        if (openTime + INT64_C(30000) < MonotonicClock::currentTimeMillis()) {
            return WorldList::close(1000);
        }
        int available = 0;
        int response = 0;
        if (step == 1) {
            if (Protocol::socketRequest->status == 2) {
                return WorldList::close(1001);
            }
            if (Protocol::socketRequest->status != 1) {
                return -1;
            }
            Protocol::socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::outboundBuffer->offset = 0;
            Protocol::socketRequest = nullptr;
            available = 0;
            if (loaded) {
                available = checksum;
            }
            Protocol::outboundBuffer->p1(255);
            Protocol::outboundBuffer->p4(available);
            Protocol::socket->write(Protocol::outboundBuffer->data, Protocol::outboundBuffer->offset);
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            response = Protocol::socket->read();
            if (client::musicChannel != nullptr) {
                client::musicChannel->pauseConsumptionCheck();
            }
            if (client::soundChannel != nullptr) {
                client::soundChannel->pauseConsumptionCheck();
            }
            if (response != 0) {
                return WorldList::close(response);
            }
            step = 2;
        }
        if (step == 2) {
            if (Protocol::socket->available() < 2) {
                return -1;
            }
            bufferLen = Protocol::socket->read();
            bufferLen <<= 8;
            bufferLen += Protocol::socket->read();
            step = 3;
            bufferOff = 0;
            buffer = jvm::JArray<int8_t>(bufferLen);
        }
        if (step != 3) {
            return -1;
        }
        available = Protocol::socket->available();
        if (available < 1) {
            return -1;
        }
        if (available > bufferLen - bufferOff) {
            available = bufferLen - bufferOff;
        }
        Protocol::socket->read(bufferOff, available, buffer);
        bufferOff += available;
        if (bufferOff < bufferLen) {
            return -1;
        } else if (WorldList::decode(buffer)) {
            sorted = jvm::JArray<jvm::Ref<World> >(size);
            response = 0;
            for (int worldId = minId; worldId <= maxId; worldId++) {
                jvm::Ref<World> world = ScriptRunner::getWorld(worldId);
                if (world != nullptr) {
                    sorted[response++] = world;
                }
            }
            Protocol::socket->close();
            Protocol::socket = nullptr;
            errors = 0;
            step = 0;
            buffer = nullptr;
            closeTime = MonotonicClock::currentTimeMillis();
            return 0;
        } else {
            return WorldList::close(1002);
        }
    } catch (const jvm::IOException&) {
        return WorldList::close(1003);
    }
}

int WorldList::close(int errorCode) {
    if (Protocol::socket != nullptr) {
        Protocol::socket->close();
        Protocol::socket = nullptr;
    }
    errors++;
    if (errors > 4) {
        step = 0;
        errors = 0;
        return errorCode;
    }
    step = 0;
    if (client::worldListPort == client::worldListDefaultPort) {
        client::worldListPort = client::worldListAlternatePort;
    } else {
        client::worldListPort = client::worldListDefaultPort;
    }
    return -1;
}

void WorldList::decodeWorlds(jvm::Ref<Buffer> buffer) {
    int countryCount = buffer->gsmarts();
    countries = jvm::JArray<jvm::Ref<WorldInfo> >(countryCount);
    int i = 0;
    for (i = 0; i < countryCount; i++) {
        countries[i] = jvm::jnew<WorldInfo>();
        countries[i]->flag = buffer->gsmarts();
        countries[i]->name = buffer->gjstr2();
    }
    minId = buffer->gsmarts();
    maxId = buffer->gsmarts();
    size = buffer->gsmarts();
    worlds = jvm::JArray<jvm::Ref<World> >(maxId + 1 - minId);
    for (i = 0; i < size; i++) {
        int offset = buffer->gsmarts();
        jvm::Ref<World> world = worlds[offset] = jvm::jnew<World>();
        world->country = buffer->g1();
        world->flags = buffer->g4();
        world->id = offset + minId;
        world->activity = buffer->gjstr2();
        world->hostname = buffer->gjstr2();
    }
    checksum = buffer->g4();
    loaded = true;
}

bool WorldList::decode(jvm::JArray<int8_t> data) {
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(data);
    int version = buf->g1();
    if (version != 1) {
        return false;
    }
    bool hasWorlds = buf->g1() == 1;
    if (hasWorlds) {
        decodeWorlds(buf);
    }
    decodePlayers(buf);
    return true;
}

void WorldList::decodePlayers(jvm::Ref<Buffer> buf) {
    for (int i = 0; i < size; i++) {
        int index = buf->gsmarts();
        int players = buf->g2();
        if (players == 65535) {
            players = -1;
        }
        if (worlds[index] != nullptr) {
            worlds[index]->players = players;
        }
    }
}

jvm::Ref<World> WorldList::getNextWorld() {
    return sorted.length() > worldPos ? sorted[worldPos++] : jvm::Ref<World>();
}

void WorldList::sortWorldList(int primaryField, bool primaryReverse, int secondaryField, bool secondaryReverse) {
    quicksort(primaryField, secondaryField, sorted.length() - 1, secondaryReverse, 0, primaryReverse);
}

void WorldList::quicksort(int primaryField, int secondaryField, int high, bool secondaryReverse, int low, bool primaryReverse) {
    if (high <= low) {
        return;
    }
    int mid = (high + low) / 2;
    int storeIndex = low;
    jvm::Ref<World> pivot = sorted[mid];
    sorted[mid] = sorted[high];
    sorted[high] = pivot;
    for (int i = low; i < high; i++) {
        if (compareWorlds(pivot, sorted[i], primaryField, secondaryField, secondaryReverse, primaryReverse) <= 0) {
            jvm::Ref<World> temp = sorted[i];
            sorted[i] = sorted[storeIndex];
            sorted[storeIndex++] = temp;
        }
    }
    sorted[high] = sorted[storeIndex];
    sorted[storeIndex] = pivot;
    quicksort(primaryField, secondaryField, storeIndex - 1, secondaryReverse, low, primaryReverse);
    quicksort(primaryField, secondaryField, high, secondaryReverse, storeIndex + 1, primaryReverse);
}

jvm::Ref<World> WorldList::getFirstWorld() {
    worldPos = 0;
    return getNextWorld();
}

bool WorldList::hopWorld(int worldId) {
    jvm::Ref<World> world = ScriptRunner::getWorld(worldId);
    if (world == nullptr) {
        return false;
    }
    // Java tests SignLink.clientMode == 1 || clientMode == 2 || client.modeWhere == 2 here.
    // clientMode is the constant 1, so the client always takes this branch; the other one (an
    // applet reloading its page at the world's URL through AppletContext.showDocument) never runs.
    jvm::JArray<int8_t> hostnameBytes = world->hostname->toByteArray();
    client::hostname = jvm::newStringLatin1(hostnameBytes, 0, hostnameBytes.length());
    Player::worldId = world->id;
    if (client::modeWhere != 0) {
        client::defaultPort = Player::worldId + 43594;
        client::port = client::defaultPort;
        client::alternatePort = Player::worldId + 43594;
    }
    return true;
}

int WorldList::compareWorlds(jvm::Ref<World> a, jvm::Ref<World> b, int primaryField, int secondaryField, bool secondaryReverse, bool primaryReverse) {
    int result = compareWorldField(b, secondaryField, a, primaryReverse);
    if (result != 0) {
        return primaryReverse ? -result : result;
    } else if (primaryField == -1) {
        return 0;
    } else {
        int fallback = compareWorldField(b, primaryField, a, secondaryReverse);
        return secondaryReverse ? -fallback : fallback;
    }
}

int WorldList::compareWorldField(jvm::Ref<World> a, int field, jvm::Ref<World> b, bool reverse) {
    if (field == 1) {
        int playersA = a->players;
        int playersB = b->players;
        if (!reverse) {
            if (playersB == -1) {
                playersB = 2001;
            }
            if (playersA == -1) {
                playersA = 2001;
            }
        }
        return playersA - playersB;
    } else if (field == 2) {
        return [&]() -> int { jvm::Ref<JagString> seq1 = a->getWorldInfo()->name; return seq1->compare(b->getWorldInfo()->name); }();
    } else if (field == 3) {
        if (a->activity->strEquals(NO_ACTIVITY)) {
            if (b->activity->strEquals(NO_ACTIVITY)) {
                return 0;
            } else if (reverse) {
                return -1;
            } else {
                return 1;
            }
        } else if (b->activity->strEquals(NO_ACTIVITY)) {
            return reverse ? 1 : -1;
        } else {
            return a->activity->compare(b->activity);
        }
    } else if (field == 4) {
        return a->isLootShare() ? (b->isLootShare() ? 0 : 1) : b->isLootShare() ? -1 : 0;
    } else if (field == 5) {
        return a->isQuickChat() ? (b->isQuickChat() ? 0 : 1) : (b->isQuickChat() ? -1 : 0);
    } else if (field == 6) {
        return a->isPvp() ? (b->isPvp() ? 0 : 1) : (b->isPvp() ? -1 : 0);
    } else if (field == 7) {
        return a->isMembers() ? (b->isMembers() ? 0 : 1) : (b->isMembers() ? -1 : 0);
    } else {
        return a->id - b->id;
    }
}

// static initializers, in Java's textual order
void WorldList::clinit() {
    URL_PARAM_SETTINGS = JagString::parse(jvm::String(")4p="));
    HTTP_PROTOCOL = JagString::parse(jvm::String("http:)4)4"));
    URL_PARAM_LANGUAGE = JagString::parse(jvm::String(")4l="));
    EMPTY_STRING = JagString::parse(jvm::String(""));
    URL_PARAM_AFFILIATE = JagString::parse(jvm::String(")4a="));
    URL_PARAM_JAVA_FLAG = JagString::parse(jvm::String(")4j"));
    TRUE_STRING = JagString::parse(jvm::String("1"));
    FALSE_STRING = JagString::parse(jvm::String("0"));
    URL_PARAM_JAVASCRIPT = JagString::parse(jvm::String(")1o"));
    URL_PARAM_ADVERT = JagString::parse(jvm::String(")1a2)1m"));
    PORT_SEPARATOR = JagString::parse(jvm::String(":"));
    NO_ACTIVITY = JagString::parse(jvm::String(")2"));
    sorted = jvm::JArray<jvm::Ref<World> >(0);
}

} // namespace rt4
