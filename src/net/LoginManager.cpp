#include "net/LoginManager.h"

#include <algorithm>

#include "audio/AreaSoundManager.h"
#include "audio/MidiPlayer.h"
#include "audio/MusicPlayer.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/Caches.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "config/GlobalConfig.h"
#include "config/GlobalJsonConfig.h"
#include "config/Inv.h"
#include "config/LocTypeList.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Errors.h"
#include "core/Packet.h"
#include "core/Random.h"
#include "net/ClientProt.h"
#include "net/Connection.h"
#include "net/Protocol.h"
#include "net/ServerPackets.h"
#include "net/WorldList.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/MouseRecorder.h"
#include "ui/WorldMap.h"
#include "ui/ScreenAreas.h"
#include "ui/TitleScreen.h"
#include "world/Camera.h"
#include "world/GroundItems.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {


namespace {

// LoginManager::step. The numbers are also in the results that tests expect.
enum Step { IDLE, CONNECT, GREET, SEND, READ_REPLY, DELAYED, CONTINUE, READ_HOP_TIME, READ_PLAYER, READ_MAP, READ_REFUSAL };
enum HopStep { HOP_CONNECT = 1, HOP_ASK, HOP_READ_WORLD };

// What the server replies
enum Reply { OK = 2, WAIT = 1, RECONNECTED = 15, HOPPING = 21, TRY_AGAIN = 23, REFUSED = 29 };
// and LoginManager::reply besides
enum { NOT_ENTERED = 3, NO_WORLD = 6, NONE_YET = -3, FAILED = -4, TIMED_OUT = -5 };

const int MAX_CYCLES = 2000, MAX_HOP_CYCLES = 1500;
const int REVISION = 530;

int randomNumber(double limit) { return truncToInt(randomDouble() * limit); }

void finish(Client& client, int newReply) {
    client.login.reply = newReply;
    client.login.step = IDLE;
    client.protocol.close();
}

// Once, on the other port. False if that has happened.
bool retry(Client& client, int failure) {
    if (client.login.errors >= 1) {
        finish(client, failure);
        return false;
    }
    client.protocol.close();
    client.login.errors++;
    client.login.loops = 0;
    client.login.step = CONNECT;
    client.gameServer.switchPort();
    return true;
}

void greet(Client& client) {
    client.user.name37 = client.user.usernameInput.toBase37();
    Packet& out = client.protocol.outboundBuffer;
    out.offset = 0;
    out.p1(14);
    out.p1((int)(client.user.name37 >> 16 & 31));
    const int answer = client.protocol.ask(out);
    if (answer == 0) client.login.step = SEND;
    else finish(client, answer);
}

void writeArchiveChecksums(Client& client, Buffer& out) {
    const Borrowed<Js5> archives[] = {
        client.archives.all[Archives::SKELETONS],  client.archives.all[Archives::BASES],  client.archives.all[Archives::CONFIG],  client.archives.all[Archives::INTERFACES],  client.archives.all[Archives::SOUNDS],  client.archives.all[Archives::MAPS],  client.archives.all[Archives::MUSIC],
        client.archives.all[Archives::MODELS],  client.archives.all[Archives::SPRITES],  client.archives.all[Archives::TEXTURE_OPS],  client.archives.all[Archives::BINARY], client.archives.all[Archives::JINGLES], client.archives.all[Archives::SCRIPTS], client.archives.all[Archives::FONTS],
        client.archives.all[Archives::SAMPLES], client.archives.all[Archives::INSTRUMENTS], client.archives.all[Archives::LOCS], client.archives.all[Archives::ENUMS], client.archives.all[Archives::NPCS], client.archives.all[Archives::ITEMS], client.archives.all[Archives::SEQUENCES],
        client.archives.all[Archives::SPOT_ANIMS], client.archives.all[Archives::VARBITS], client.archives.all[Archives::WORLD_MAPS], client.archives.all[Archives::PHRASES], client.archives.all[Archives::GLOBAL_PHRASES], client.archives.all[Archives::MATERIALS], client.archives.all[Archives::PARTICLES],
    };
    for (const Borrowed<Js5>& archive : archives) out.p4(archive->getChecksum());
    if (GlobalConfig::LOGIN_FAKE_IDX28) out.p4(0);
}

// Who logs in goes encrypted, with the key for the numbers of the packets from then on.
void sendLogin(Client& client) {
    Packet& secret = client.protocol.outboundBuffer;
    client.protocol.socket->read(client.protocol.inboundBuffer.data.data(), 8);
    client.protocol.inboundBuffer.offset = 0;
    UniqueArray<int> key(4);
    key[2] = client.protocol.inboundBuffer.g4();
    key[3] = client.protocol.inboundBuffer.g4();
    key[1] = randomNumber(9.9999999E7);
    key[0] = randomNumber(9.9999999E7);
    secret.offset = 0;
    secret.p1(10);
    for (int part : key) secret.p4(part);
    secret.p8(client.user.usernameInput.toBase37());
    secret.pjstr(client.user.password);
    for (int i = 0; i < 3 && GlobalConfig::LOGIN_EXTRA_INFO; i++) secret.pjstr("");
    secret.rsaenc(GlobalConfig::rsaKey());

    Buffer out(5000);
    out.p1(client.state == Client::RECONNECTING ? 18 : 16);  // again after a lost connection, or new
    out.p2(secret.offset + Buffer::gjstrlen(client.settings) + 159 + (GlobalConfig::LOGIN_FAKE_IDX28 ? 4 : 0));
    out.p4(REVISION);
    out.p1(client.login.loginType);
    out.p1(client.advertSuppressed ? 1 : 0);
    out.p1(1);
    out.p1(client.displayMode.modeInGame());
    out.p2(client.canvasWidth);
    out.p2(client.canvasHeight);
    out.p1(client.preferences.antiAliasingMode);
    client.archives.writeComputerId(out);
    out.pjstr(client.settings);
    out.p4(client.affiliate);
    out.p4(client.preferences.toBits());
    client.preferences.sentToServer = true;
    out.p2(client.protocol.verifyId);
    writeArchiveChecksums(client, out);
    out.pdata(secret.data, secret.offset);
    client.protocol.socket->write(out.data.data(), out.offset);

    secret.setKey(key);
    for (int& part : key) part += 50;
    client.protocol.inboundBuffer.setKey(key);
    client.login.step = READ_REPLY;
}

void readReply(Client& client) {
    const int reply = client.protocol.socket->read();
    switch (reply) {
        case HOPPING:
            client.login.step = READ_HOP_TIME;
            break;
        case REFUSED:
            client.login.step = READ_REFUSAL;
            break;
        case OK:
            client.login.step = READ_PLAYER;
            break;
        case WAIT:
            client.login.step = DELAYED;
            client.login.reply = reply;
            break;
        case RECONNECTED:
            client.login.step = IDLE;
            client.login.reply = reply;
            break;
        case TRY_AGAIN:
            if (client.login.errors < 1) {
                client.protocol.close();
                client.login.step = CONNECT;
                client.login.errors++;
                client.login.loops = 0;
                break;
            }
            // fall through
        default:
            finish(client, reply);
    }
}

void readPlayer(Client& client) {
    Packet& in = client.protocol.inboundBuffer;
    client.protocol.socket->read(in.data.data(), 14);
    in.offset = 0;
    client.login.staffModLevel = in.g1();
    client.login.blackmarks = in.g1();
    client.login.playerUnderage = in.g1() == 1;
    client.login.parentalChatConsent = in.g1() == 1;
    client.login.parentalAdvertConsent = in.g1() == 1;
    client.login.mapQuickChat = in.g1() == 1;
    client.mouseRecorder.isWanted = in.g1() == 1;
    client.players.selfId = in.g2();
    client.login.playerMember = in.g1() == 1;
    client.login.mapMembers = in.g1() == 1;
    client.locTypes.setAllowMembers(client.login.mapMembers);
    client.objTypes.setAllowMembers(client.login.mapMembers);
    client.protocol.opcode = in.g1isaac();
    client.protocol.length = in.g2();
    client.login.step = READ_MAP;
}

void readMap(Client& client) {
    client.protocol.socket->read(client.protocol.inboundBuffer.data.data(), client.protocol.length);
    client.login.reply = OK;
    client.login.step = IDLE;
    client.startSession();
    client.scene.centralZoneX = -1;
    MapPackets::readMap(client, client.protocol.inboundBuffer, client.protocol.length);
    client.protocol.opcode = -1;
}

// Goes one step on. False if what it takes hasn't come.
bool advance(Client& client) {
    const auto hasCome = [&client](int length) { return client.protocol.socket->available() >= length; };
    switch (client.login.step) {
        case CONNECT:
            if (client.jsonConfig != nullptr) {
                client.gameServer.host = client.jsonConfig->ip_management;
                client.gameServer.port = client.jsonConfig->server_port + client.worldListId;
            }
            client.protocol.socket = Connection::open(client, client.gameServer.host, client.gameServer.port);
            client.login.step = GREET;
            return true;
        case GREET:
            if (!client.protocol.isOpen()) return false;
            greet(client);
            return true;
        case SEND:
            if (!hasCome(8)) return false;
            sendLogin(client);
            return true;
        case READ_REPLY:
            if (!hasCome(1)) return false;
            readReply(client);
            return client.login.step != CONNECT;  // that is for the next cycle
        case CONTINUE:
            client.protocol.outboundBuffer.offset = 0;
            client.protocol.outboundBuffer.p1isaac(17);
            client.protocol.socket->write(client.protocol.outboundBuffer.data.data(), client.protocol.outboundBuffer.offset);
            client.login.step = READ_REPLY;
            return false;
        case READ_HOP_TIME:
            if (!hasCome(1)) return false;
            client.login.hopTime = (client.protocol.socket->read() + 3) * 60;
            finish(client, HOPPING);
            return false;
        case READ_REFUSAL:
            if (!hasCome(1)) return false;
            client.login.disallowResult = client.protocol.socket->read();
            finish(client, REFUSED);
            return false;
        case READ_PLAYER:
            if (!hasCome(14)) return false;
            readPlayer(client);
            return true;
        case READ_MAP:
            if (!hasCome(client.protocol.length)) return false;
            readMap(client);
            return false;
        default:  // IDLE, DELAYED
            return false;
    }
}

// Before the login, if no world is chosen: a server says which.

void finishHop(Client& client, int newReply) {
    client.login.reply = newReply;
    client.login.hopStep = IDLE;
    client.protocol.close();
}

bool retryHop(Client& client, int failure) {
    if (client.login.hopErrors >= 1) {
        finishHop(client, failure);
        return false;
    }
    client.protocol.close();
    client.login.hopErrors++;
    client.login.hopLoops = 0;
    client.login.hopStep = HOP_CONNECT;
    client.worldListServer.switchPort();
    return true;
}

bool advanceHop(Client& client) {
    if (client.login.hopStep == HOP_CONNECT) {
        client.protocol.socket = Connection::open(client, client.worldListServer.host, client.worldListServer.port);
        client.login.hopStep = HOP_ASK;
        return true;
    }
    if (client.login.hopStep == HOP_ASK) {
        if (!client.protocol.isOpen()) return false;
        const int answer = client.protocol.ask(client.protocol.outboundBuffer);
        if (answer == 101) client.login.hopStep = HOP_READ_WORLD;
        else finishHop(client, answer);
        return true;
    }
    if (client.login.hopStep == HOP_READ_WORLD && client.protocol.socket->available() >= 2) {
        const int high = client.protocol.socket->read();
        client.worlds.hopWorld(high << 8 | client.protocol.socket->read());
        finishHop(client, NO_WORLD);
        if (client.user.worldId != -1) client.login.clear();
    }
    return false;
}

} // namespace

void LoginManager::clear() {
    pingFailed = false;
    hopTime = 0;
    reply = NONE_YET;
    loops = 0;
    step = CONNECT;
    errors = 0;
    disallowResult = -1;
}

void LoginManager::loopAuto() {
    if (hopStep == IDLE) return;
    try {
        if (++hopLoops > MAX_HOP_CYCLES && !retryHop(client_, TIMED_OUT)) return;
        while (advanceHop(client_)) {}
    } catch (const IoError&) {
        retryHop(client_, FAILED);
    }
}

void LoginManager::loop() {
    if (step == IDLE || step == DELAYED) return;
    try {
        if (++loops > MAX_CYCLES && !retry(client_, TIMED_OUT)) return;
        while (advance(client_)) {}
    } catch (const IoError&) {
        retry(client_, FAILED);
    }
}

void LoginManager::continueDelayedLogin() {
    if (step == DELAYED) step = CONTINUE;
}

void LoginManager::startLogin(const Text& username, const Text& password, int type) {
    client_.user.usernameInput = username;
    client_.user.password = password;
    loginType = type;
    if (username == "" || password == "") {
        reply = NOT_ENTERED;
        return;
    }
    if (client_.user.worldId != -1) {
        clear();
        return;
    }
    hopLoops = 0;
    hopErrors = 0;
    reply = NONE_YET;
    hopStep = HOP_CONNECT;
    Buffer secret(client_.config.keepsMistakes ? 128 : GlobalConfig::MOST_ENCRYPTED);  // the original's is too small 1 time in 14
    secret.p1(10);
    secret.p2(randomNumber(99999.0));
    secret.p2(REVISION);
    secret.p8(username.toBase37());
    secret.p4(randomNumber(9.9999999E7));
    secret.pjstr(password);
    secret.p4(randomNumber(9.9999999E7));
    secret.rsaenc(GlobalConfig::rsaKey());
    Packet& out = client_.protocol.outboundBuffer;
    out.offset = 0;
    out.p1(210);
    out.p1(secret.offset);
    out.pdata(secret.data, secret.offset);
}

void LoginManager::processLogout() {
    client_.protocol.close();
    Caches::clear(client_);
    client_.scene.clear();
    for (const auto& map : client_.pathFinder.collisionMaps) map->clear();
    client_.worldMap.clear(false);
    client_.midiPlayer.fadeOut();
    client_.midiPlayer.jingle = false;
    client_.musicPlayer.groupId = -1;
    client_.areaSounds.clear(true);
    client_.scene.dynamicMapRegion = false;
    client_.scene.centralZoneX = client_.scene.centralZoneY = 0;
    client_.camera.originX = client_.camera.originY = 0;
    client_.miniMap.arrows.fill(HintArrow());
    client_.players.clear();
    client_.npcs.clear();
    client_.groundItems.clear();
    client_.camera.release();
    client_.protocol.verifyId = 0;
    client_.varps.reset();
    client_.titleScreen.open();
}

void LoginManager::reconnect() {
    client_.protocol.reset();
    client_.miniMenu.isOpen = false;
    client_.miniMenu.truncate(0);
    client_.miniMap.flagX = 0;
    client_.miniMap.state = 0;
    client_.user.rebootTimer = 0;
    for (const Ref<Player>& player : client_.players.players) {
        if (player != nullptr) player->faceEntity = -1;
    }
    client_.npcs.npcs.forEach([](int, const Ref<Npc>& npc) {
        if (npc != nullptr) npc->faceEntity = -1;
    });
    client_.inventories.clear();
    client_.camera.mode = Camera::FOLLOW;
    client_.setState(Client::PLAYING);
    client_.screenAreas.redrawAll();
    ClientProt::sendWindowDetails(client_);
}

} // namespace rt4
