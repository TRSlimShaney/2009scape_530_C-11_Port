// rt4/WorldList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- WorldList -------------------------------------------------------------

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
jint WorldList::step = 0;
jlong WorldList::openTime = INT64_C(0);
jlong WorldList::closeTime = INT64_C(0);
jboolean WorldList::loaded = false;
jint WorldList::bufferLen = 0;
jvm::JArray<jbyte> WorldList::buffer;
jint WorldList::bufferOff = 0;
jvm::JArray<jvm::Ref<World> > WorldList::sorted;
jint WorldList::size;
jint WorldList::checksum;
jvm::JArray<jvm::Ref<WorldInfo> > WorldList::countries;
jint WorldList::minId;
jint WorldList::maxId;
jvm::JArray<jvm::Ref<World> > WorldList::worlds;
jint WorldList::errors = 0;
jint WorldList::worldPos = 1;

WorldList::WorldList() {
}

WorldList::~WorldList() {
}

// client!ql.b (I)I
jint WorldList::fetch() {
    try {
        if (WorldList::step == 0) {
            if (MonotonicClock::currentTimeMillis() - INT64_C(5000) < WorldList::closeTime) {
                return 0;
            }
            if (GlobalJsonConfig::instance != nullptr) {
                client::worldListHostname = GlobalJsonConfig::instance->ip_management;
                client::worldListPort = GlobalJsonConfig::instance->wl_port;
            }
            Protocol::socketRequest = GameShell::signLink->openSocket(client::worldListHostname, client::worldListPort);
            WorldList::openTime = MonotonicClock::currentTimeMillis();
            WorldList::step = 1;
        }
        if (WorldList::openTime + INT64_C(30000) < MonotonicClock::currentTimeMillis()) {
            return WorldList::close(1000);
        }
        jint available = 0;
        jint response = 0;
        if (WorldList::step == 1) {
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
            if (WorldList::loaded) {
                available = WorldList::checksum;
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
            WorldList::step = 2;
        }
        if (WorldList::step == 2) {
            if (Protocol::socket->available() < 2) {
                return -1;
            }
            WorldList::bufferLen = Protocol::socket->read();
            WorldList::bufferLen <<= 8;
            WorldList::bufferLen += Protocol::socket->read();
            WorldList::step = 3;
            WorldList::bufferOff = 0;
            WorldList::buffer = jvm::JArray<jbyte>(WorldList::bufferLen);
        }
        if (WorldList::step != 3) {
            return -1;
        }
        available = Protocol::socket->available();
        if (available < 1) {
            return -1;
        }
        if (available > WorldList::bufferLen - WorldList::bufferOff) {
            available = WorldList::bufferLen - WorldList::bufferOff;
        }
        Protocol::socket->read(WorldList::bufferOff, available, WorldList::buffer);
        WorldList::bufferOff += available;
        if (WorldList::bufferOff < WorldList::bufferLen) {
            return -1;
        } else if (WorldList::decode(WorldList::buffer)) {
            WorldList::sorted = jvm::JArray<jvm::Ref<World> >(WorldList::size);
            response = 0;
            for (jint worldId = WorldList::minId; worldId <= WorldList::maxId; worldId++) {
                jvm::Ref<World> world = ScriptRunner::getWorld(worldId);
                if (world != nullptr) {
                    WorldList::sorted[response++] = world;
                }
            }
            Protocol::socket->close();
            Protocol::socket = nullptr;
            WorldList::errors = 0;
            WorldList::step = 0;
            WorldList::buffer = nullptr;
            WorldList::closeTime = MonotonicClock::currentTimeMillis();
            return 0;
        } else {
            return WorldList::close(1002);
        }
    } catch (const jvm::IOException&) {
        return WorldList::close(1003);
    }
}

// client!an.a (BI)I
jint WorldList::close(jint errorCode) {
    if (Protocol::socket != nullptr) {
        Protocol::socket->close();
        Protocol::socket = nullptr;
    }
    WorldList::errors++;
    if (WorldList::errors > 4) {
        WorldList::step = 0;
        WorldList::errors = 0;
        return errorCode;
    }
    WorldList::step = 0;
    if (client::worldListPort == client::worldListDefaultPort) {
        client::worldListPort = client::worldListAlternatePort;
    } else {
        client::worldListPort = client::worldListDefaultPort;
    }
    return -1;
}

// client!hi.a (Lclient!wa;I)V
void WorldList::decodeWorlds(jvm::Ref<Buffer> buffer) {
    jint countryCount = buffer->gsmarts();
    WorldList::countries = jvm::JArray<jvm::Ref<WorldInfo> >(countryCount);
    jint i = 0;
    for (i = 0; i < countryCount; i++) {
        WorldList::countries[i] = jvm::jnew<WorldInfo>();
        WorldList::countries[i]->flag = buffer->gsmarts();
        WorldList::countries[i]->name = buffer->gjstr2();
    }
    WorldList::minId = buffer->gsmarts();
    WorldList::maxId = buffer->gsmarts();
    WorldList::size = buffer->gsmarts();
    WorldList::worlds = jvm::JArray<jvm::Ref<World> >(WorldList::maxId + 1 - WorldList::minId);
    for (i = 0; i < WorldList::size; i++) {
        jint offset = buffer->gsmarts();
        jvm::Ref<World> world = WorldList::worlds[offset] = jvm::jnew<World>();
        world->country = buffer->g1();
        world->flags = buffer->g4();
        world->id = offset + WorldList::minId;
        world->activity = buffer->gjstr2();
        world->hostname = buffer->gjstr2();
    }
    WorldList::checksum = buffer->g4();
    WorldList::loaded = true;
}

// client!nh.a (I[B)Z
jboolean WorldList::decode(jvm::JArray<jbyte> data) {
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(data);
    jint version = buf->g1();
    if (version != 1) {
        return false;
    }
    jboolean hasWorlds = buf->g1() == 1;
    if (hasWorlds) {
        WorldList::decodeWorlds(buf);
    }
    WorldList::decodePlayers(buf);
    return true;
}

// client!fh.a (Lclient!wa;I)V
void WorldList::decodePlayers(jvm::Ref<Buffer> buf) {
    for (jint i = 0; i < WorldList::size; i++) {
        jint index = buf->gsmarts();
        jint players = buf->g2();
        if (players == 65535) {
            players = -1;
        }
        if (WorldList::worlds[index] != nullptr) {
            WorldList::worlds[index]->players = players;
        }
    }
}

// client!h.a (I)Lclient!ba;
jvm::Ref<World> WorldList::getNextWorld() {
    return WorldList::sorted.length() > WorldList::worldPos ? WorldList::sorted[WorldList::worldPos++] : jvm::Ref<World>();
}

// client!sh.a (IZBIZ)V
void WorldList::sortWorldList(jint primaryField, jboolean primaryReverse, jint secondaryField, jboolean secondaryReverse) {
    WorldList::quicksort(primaryField, secondaryField, WorldList::sorted.length() - 1, secondaryReverse, 0, primaryReverse);
}

// client!ge.a (IIIZIZZ)V
void WorldList::quicksort(jint primaryField, jint secondaryField, jint high, jboolean secondaryReverse, jint low, jboolean primaryReverse) {
    if (high <= low) {
        return;
    }
    jint mid = (high + low) / 2;
    jint storeIndex = low;
    jvm::Ref<World> pivot = WorldList::sorted[mid];
    WorldList::sorted[mid] = WorldList::sorted[high];
    WorldList::sorted[high] = pivot;
    for (jint i = low; i < high; i++) {
        if (WorldList::compareWorlds(pivot, WorldList::sorted[i], primaryField, secondaryField, secondaryReverse, primaryReverse) <= 0) {
            jvm::Ref<World> temp = WorldList::sorted[i];
            WorldList::sorted[i] = WorldList::sorted[storeIndex];
            WorldList::sorted[storeIndex++] = temp;
        }
    }
    WorldList::sorted[high] = WorldList::sorted[storeIndex];
    WorldList::sorted[storeIndex] = pivot;
    WorldList::quicksort(primaryField, secondaryField, storeIndex - 1, secondaryReverse, low, primaryReverse);
    WorldList::quicksort(primaryField, secondaryField, high, secondaryReverse, storeIndex + 1, primaryReverse);
}

// client!bh.a (B)Lclient!ba;
jvm::Ref<World> WorldList::getFirstWorld() {
    WorldList::worldPos = 0;
    return WorldList::getNextWorld();
}

// client!ob.a (IB)Z
jboolean WorldList::hopWorld(jint worldId) {
    RT4_NOT_PORTED("WorldList.hopWorld(int)");
    /* Java:
    {
        World world = ScriptRunner.getWorld(worldId);
        if (world == null) {
            return false;
        } else if (SignLink.clientMode == 1 || SignLink.clientMode == 2 || client.modeWhere == 2) {
            byte[] hostnameBytes = world.hostname.toByteArray();
            client.hostname = new String(hostnameBytes, 0, hostnameBytes.length);
            Player.worldId = world.id;
            if (client.modeWhere != 0) {
                client.defaultPort = Player.worldId + 43594; // 40000;
                client.port = client.defaultPort;
                client.alternatePort = Player.worldId + 43594; // 50000;
            }
            return true;
        } else {
            JagString portStr = EMPTY_STRING;
            if (client.modeWhere != 0) {
                portStr = JagString.concatenate(new JagString[]{PORT_SEPARATOR, JagString.parseInt(world.id + 7000)});
            }
            JagString settingsStr = EMPTY_STRING;
            if (client.settings != null) {
                settingsStr = JagString.concatenate(new JagString[]{URL_PARAM_SETTINGS, client.settings});
            }
            JagString url = JagString.concatenate(new JagString[]{HTTP_PROTOCOL, world.hostname, portStr, URL_PARAM_LANGUAGE, JagString.parseInt(client.language), URL_PARAM_AFFILIATE, JagString.parseInt(client.affiliate), settingsStr, URL_PARAM_JAVA_FLAG, client.objectTag ? TRUE_STRING : FALSE_STRING, URL_PARAM_JAVASCRIPT, client.javaScript ? TRUE_STRING : FALSE_STRING, URL_PARAM_ADVERT, client.advertSuppressed ? TRUE_STRING : FALSE_STRING});
            try {
                client.instance.getAppletContext().showDocument(url.toUrl(), "_self");
                return true;
            } catch (Exception ex) {
                return false;
            }
        }
    }
    */
}

// client!na.a (Lclient!ba;Lclient!ba;IIIZZ)I
jint WorldList::compareWorlds(jvm::Ref<World> a, jvm::Ref<World> b, jint primaryField, jint secondaryField, jboolean secondaryReverse, jboolean primaryReverse) {
    jint result = WorldList::compareWorldField(b, secondaryField, a, primaryReverse);
    if (result != 0) {
        return primaryReverse ? -result : result;
    } else if (primaryField == -1) {
        return 0;
    } else {
        jint fallback = WorldList::compareWorldField(b, primaryField, a, secondaryReverse);
        return secondaryReverse ? -fallback : fallback;
    }
}

// client!wb.a (Lclient!ba;IILclient!ba;Z)I
jint WorldList::compareWorldField(jvm::Ref<World> a, jint field, jvm::Ref<World> b, jboolean reverse) {
    if (field == 1) {
        jint playersA = a->players;
        jint playersB = b->players;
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
        return [&]() -> jint { jvm::Ref<JagString> seq1 = a->getWorldInfo()->name; return seq1->compare(b->getWorldInfo()->name); }();
    } else if (field == 3) {
        if (a->activity->strEquals(WorldList::NO_ACTIVITY)) {
            if (b->activity->strEquals(WorldList::NO_ACTIVITY)) {
                return 0;
            } else if (reverse) {
                return -1;
            } else {
                return 1;
            }
        } else if (b->activity->strEquals(WorldList::NO_ACTIVITY)) {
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
