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

void finish(int newReply) {
    theClient().login.reply = newReply;
    theClient().login.step = IDLE;
    theClient().protocol.close();
}

// Once, on the other port. False if that has happened.
bool retry(int failure) {
    if (theClient().login.errors >= 1) {
        finish(failure);
        return false;
    }
    theClient().protocol.close();
    theClient().login.errors++;
    theClient().login.loops = 0;
    theClient().login.step = CONNECT;
    theClient().gameServer.switchPort();
    return true;
}

void greet() {
    theClient().user.name37 = theClient().user.usernameInput.toBase37();
    Packet& out = theClient().protocol.outboundBuffer;
    out.offset = 0;
    out.p1(14);
    out.p1((int)(theClient().user.name37 >> 16 & 31));
    const int answer = theClient().protocol.ask(out);
    if (answer == 0) theClient().login.step = SEND;
    else finish(answer);
}

void writeArchiveChecksums(Buffer& out) {
    const Borrowed<Js5> archives[] = {
        theClient().archives.all[Archives::SKELETONS],  theClient().archives.all[Archives::BASES],  theClient().archives.all[Archives::CONFIG],  theClient().archives.all[Archives::INTERFACES],  theClient().archives.all[Archives::SOUNDS],  theClient().archives.all[Archives::MAPS],  theClient().archives.all[Archives::MUSIC],
        theClient().archives.all[Archives::MODELS],  theClient().archives.all[Archives::SPRITES],  theClient().archives.all[Archives::TEXTURE_OPS],  theClient().archives.all[Archives::BINARY], theClient().archives.all[Archives::JINGLES], theClient().archives.all[Archives::SCRIPTS], theClient().archives.all[Archives::FONTS],
        theClient().archives.all[Archives::SAMPLES], theClient().archives.all[Archives::INSTRUMENTS], theClient().archives.all[Archives::LOCS], theClient().archives.all[Archives::ENUMS], theClient().archives.all[Archives::NPCS], theClient().archives.all[Archives::ITEMS], theClient().archives.all[Archives::SEQUENCES],
        theClient().archives.all[Archives::SPOT_ANIMS], theClient().archives.all[Archives::VARBITS], theClient().archives.all[Archives::WORLD_MAPS], theClient().archives.all[Archives::PHRASES], theClient().archives.all[Archives::GLOBAL_PHRASES], theClient().archives.all[Archives::MATERIALS], theClient().archives.all[Archives::PARTICLES],
    };
    for (const Borrowed<Js5>& archive : archives) out.p4(archive->getChecksum());
    if (GlobalConfig::LOGIN_FAKE_IDX28) out.p4(0);
}

// Who logs in goes encrypted, with the key for the numbers of the packets from then on.
void sendLogin() {
    Packet& secret = theClient().protocol.outboundBuffer;
    theClient().protocol.socket->read(theClient().protocol.inboundBuffer.data.data(), 8);
    theClient().protocol.inboundBuffer.offset = 0;
    UniqueArray<int> key(4);
    key[2] = theClient().protocol.inboundBuffer.g4();
    key[3] = theClient().protocol.inboundBuffer.g4();
    key[1] = randomNumber(9.9999999E7);
    key[0] = randomNumber(9.9999999E7);
    secret.offset = 0;
    secret.p1(10);
    for (int part : key) secret.p4(part);
    secret.p8(theClient().user.usernameInput.toBase37());
    secret.pjstr(theClient().user.password);
    for (int i = 0; i < 3 && GlobalConfig::LOGIN_EXTRA_INFO; i++) secret.pjstr("");
    secret.rsaenc(GlobalConfig::rsaKey());

    Buffer out(5000);
    out.p1(theClient().state == Client::RECONNECTING ? 18 : 16);  // again after a lost connection, or new
    out.p2(secret.offset + Buffer::gjstrlen(theClient().settings) + 159 + (GlobalConfig::LOGIN_FAKE_IDX28 ? 4 : 0));
    out.p4(REVISION);
    out.p1(theClient().login.loginType);
    out.p1(theClient().advertSuppressed ? 1 : 0);
    out.p1(1);
    out.p1(theClient().displayMode.getWindowMode());
    out.p2(theClient().canvasWidth);
    out.p2(theClient().canvasHeight);
    out.p1(theClient().preferences.antiAliasingMode);
    theClient().archives.writeComputerId(out);
    out.pjstr(theClient().settings);
    out.p4(theClient().affiliate);
    out.p4(theClient().preferences.toBits());
    theClient().preferences.sentToServer = true;
    out.p2(theClient().protocol.verifyId);
    writeArchiveChecksums(out);
    out.pdata(secret.data, secret.offset);
    theClient().protocol.socket->write(out.data.data(), out.offset);

    secret.setKey(key);
    for (int& part : key) part += 50;
    theClient().protocol.inboundBuffer.setKey(key);
    theClient().login.step = READ_REPLY;
}

void readReply() {
    const int reply = theClient().protocol.socket->read();
    switch (reply) {
        case HOPPING:
            theClient().login.step = READ_HOP_TIME;
            break;
        case REFUSED:
            theClient().login.step = READ_REFUSAL;
            break;
        case OK:
            theClient().login.step = READ_PLAYER;
            break;
        case WAIT:
            theClient().login.step = DELAYED;
            theClient().login.reply = reply;
            break;
        case RECONNECTED:
            theClient().login.step = IDLE;
            theClient().login.reply = reply;
            break;
        case TRY_AGAIN:
            if (theClient().login.errors < 1) {
                theClient().protocol.close();
                theClient().login.step = CONNECT;
                theClient().login.errors++;
                theClient().login.loops = 0;
                break;
            }
            // fall through
        default:
            finish(reply);
    }
}

void readPlayer() {
    Packet& in = theClient().protocol.inboundBuffer;
    theClient().protocol.socket->read(in.data.data(), 14);
    in.offset = 0;
    theClient().login.staffModLevel = in.g1();
    theClient().login.blackmarks = in.g1();
    theClient().login.playerUnderage = in.g1() == 1;
    theClient().login.parentalChatConsent = in.g1() == 1;
    theClient().login.parentalAdvertConsent = in.g1() == 1;
    theClient().login.mapQuickChat = in.g1() == 1;
    theClient().mouseRecorder.isWanted = in.g1() == 1;
    theClient().players.selfId = in.g2();
    theClient().login.playerMember = in.g1() == 1;
    theClient().login.mapMembers = in.g1() == 1;
    theClient().locTypes.setAllowMembers(theClient().login.mapMembers);
    theClient().objTypes.setAllowMembers(theClient().login.mapMembers);
    theClient().protocol.opcode = in.g1isaac();
    theClient().protocol.length = in.g2();
    theClient().login.step = READ_MAP;
}

void readMap() {
    theClient().protocol.socket->read(theClient().protocol.inboundBuffer.data.data(), theClient().protocol.length);
    theClient().login.reply = OK;
    theClient().login.step = IDLE;
    theClient().startSession();
    theClient().scene.centralZoneX = -1;
    MapPackets::readMap(theClient().protocol.inboundBuffer, theClient().protocol.length);
    theClient().protocol.opcode = -1;
}

// Goes one step on. False if what it takes hasn't come.
bool advance() {
    const auto hasCome = [](int length) { return theClient().protocol.socket->available() >= length; };
    switch (theClient().login.step) {
        case CONNECT:
            if (theClient().jsonConfig != nullptr) {
                theClient().gameServer.host = theClient().jsonConfig->ip_management;
                theClient().gameServer.port = theClient().jsonConfig->server_port + theClient().worldListId;
            }
            theClient().protocol.socket = Connection::open(theClient().gameServer.host, theClient().gameServer.port);
            theClient().login.step = GREET;
            return true;
        case GREET:
            if (!theClient().protocol.isOpen()) return false;
            greet();
            return true;
        case SEND:
            if (!hasCome(8)) return false;
            sendLogin();
            return true;
        case READ_REPLY:
            if (!hasCome(1)) return false;
            readReply();
            return theClient().login.step != CONNECT;  // that is for the next cycle
        case CONTINUE:
            theClient().protocol.outboundBuffer.offset = 0;
            theClient().protocol.outboundBuffer.p1isaac(17);
            theClient().protocol.socket->write(theClient().protocol.outboundBuffer.data.data(), theClient().protocol.outboundBuffer.offset);
            theClient().login.step = READ_REPLY;
            return false;
        case READ_HOP_TIME:
            if (!hasCome(1)) return false;
            theClient().login.hopTime = (theClient().protocol.socket->read() + 3) * 60;
            finish(HOPPING);
            return false;
        case READ_REFUSAL:
            if (!hasCome(1)) return false;
            theClient().login.disallowResult = theClient().protocol.socket->read();
            finish(REFUSED);
            return false;
        case READ_PLAYER:
            if (!hasCome(14)) return false;
            readPlayer();
            return true;
        case READ_MAP:
            if (!hasCome(theClient().protocol.length)) return false;
            readMap();
            return false;
        default:  // IDLE, DELAYED
            return false;
    }
}

// Before the login, if no world is chosen: a server says which.

void finishHop(int newReply) {
    theClient().login.reply = newReply;
    theClient().login.hopStep = IDLE;
    theClient().protocol.close();
}

bool retryHop(int failure) {
    if (theClient().login.hopErrors >= 1) {
        finishHop(failure);
        return false;
    }
    theClient().protocol.close();
    theClient().login.hopErrors++;
    theClient().login.hopLoops = 0;
    theClient().login.hopStep = HOP_CONNECT;
    theClient().worldListServer.switchPort();
    return true;
}

bool advanceHop() {
    if (theClient().login.hopStep == HOP_CONNECT) {
        theClient().protocol.socket = Connection::open(theClient().worldListServer.host, theClient().worldListServer.port);
        theClient().login.hopStep = HOP_ASK;
        return true;
    }
    if (theClient().login.hopStep == HOP_ASK) {
        if (!theClient().protocol.isOpen()) return false;
        const int answer = theClient().protocol.ask(theClient().protocol.outboundBuffer);
        if (answer == 101) theClient().login.hopStep = HOP_READ_WORLD;
        else finishHop(answer);
        return true;
    }
    if (theClient().login.hopStep == HOP_READ_WORLD && theClient().protocol.socket->available() >= 2) {
        const int high = theClient().protocol.socket->read();
        theClient().worlds.hopWorld(high << 8 | theClient().protocol.socket->read());
        finishHop(NO_WORLD);
        if (theClient().user.worldId != -1) theClient().login.clear();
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
        if (++hopLoops > MAX_HOP_CYCLES && !retryHop(TIMED_OUT)) return;
        while (advanceHop()) {}
    } catch (const IoError&) {
        retryHop(FAILED);
    }
}

void LoginManager::loop() {
    if (step == IDLE || step == DELAYED) return;
    try {
        if (++loops > MAX_CYCLES && !retry(TIMED_OUT)) return;
        while (advance()) {}
    } catch (const IoError&) {
        retry(FAILED);
    }
}

void LoginManager::continueDelayedLogin() {
    if (step == DELAYED) step = CONTINUE;
}

void LoginManager::startLogin(const Text& username, const Text& password, int type) {
    theClient().user.usernameInput = username;
    theClient().user.password = password;
    loginType = type;
    if (username == "" || password == "") {
        reply = NOT_ENTERED;
        return;
    }
    if (theClient().user.worldId != -1) {
        clear();
        return;
    }
    hopLoops = 0;
    hopErrors = 0;
    reply = NONE_YET;
    hopStep = HOP_CONNECT;
    Buffer secret(theClient().config.keepsMistakes ? 128 : GlobalConfig::MOST_ENCRYPTED);  // the original's is too small 1 time in 14
    secret.p1(10);
    secret.p2(randomNumber(99999.0));
    secret.p2(REVISION);
    secret.p8(username.toBase37());
    secret.p4(randomNumber(9.9999999E7));
    secret.pjstr(password);
    secret.p4(randomNumber(9.9999999E7));
    secret.rsaenc(GlobalConfig::rsaKey());
    Packet& out = theClient().protocol.outboundBuffer;
    out.offset = 0;
    out.p1(210);
    out.p1(secret.offset);
    out.pdata(secret.data, secret.offset);
}

void LoginManager::processLogout() {
    theClient().protocol.close();
    Caches::clear();
    theClient().scene.clear();
    for (const auto& map : theClient().pathFinder.collisionMaps) map->clear();
    theClient().worldMap.clear(false);
    theClient().midiPlayer.fadeOut();
    theClient().midiPlayer.jingle = false;
    theClient().musicPlayer.groupId = -1;
    theClient().areaSounds.clear(true);
    theClient().scene.dynamicMapRegion = false;
    theClient().scene.centralZoneX = theClient().scene.centralZoneY = 0;
    theClient().camera.originX = theClient().camera.originY = 0;
    theClient().miniMap.arrows.fill(HintArrow());
    theClient().players.clear();
    theClient().npcs.clear();
    theClient().groundItems.clear();
    theClient().camera.release();
    theClient().protocol.verifyId = 0;
    theClient().varps.reset();
    theClient().titleScreen.open();
}

void LoginManager::reconnect() {
    theClient().protocol.reset();
    theClient().miniMenu.isOpen = false;
    theClient().miniMenu.truncate(0);
    theClient().miniMap.flagX = 0;
    theClient().miniMap.state = 0;
    theClient().user.rebootTimer = 0;
    for (const Ref<Player>& player : theClient().players.players) {
        if (player != nullptr) player->faceEntity = -1;
    }
    for (const Ref<Npc>& npc : theClient().npcs.npcs) {
        if (npc != nullptr) npc->faceEntity = -1;
    }
    theClient().inventories.clear();
    theClient().camera.mode = Camera::FOLLOW;
    theClient().setState(Client::PLAYING);
    theClient().screenAreas.redrawAll();
    ClientProt::sendWindowDetails();
}

} // namespace rt4
