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

namespace rt4 {

int LoginManager::hopStep = 0;
bool LoginManager::pingFailed = false;
int LoginManager::hopTime = 0;
int LoginManager::reply = -2;
int LoginManager::loops = 0;
int LoginManager::step = 0;
int LoginManager::disallowResult = -1;
int LoginManager::errors = 0;
int LoginManager::hopLoops = 0;
int LoginManager::hopErrors = 0;
int LoginManager::loginType = -1;
int LoginManager::staffModLevel = 0;
int LoginManager::blackmarks = 0;
bool LoginManager::playerUnderage = false;
bool LoginManager::parentalChatConsent = false;
bool LoginManager::playerMember = false;
bool LoginManager::mapMembers = false;
bool LoginManager::mapQuickChat = false;
bool LoginManager::parentalAdvertConsent = false;
int LoginManager::ticksSinceLastPacket = 0;
int LoginManager::loginScreenId;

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
    LoginManager::reply = newReply;
    LoginManager::step = IDLE;
    Protocol::close();
}

// Once, on the other port. False if that has happened.
bool retry(int failure) {
    if (LoginManager::errors >= 1) {
        finish(failure);
        return false;
    }
    Protocol::close();
    LoginManager::errors++;
    LoginManager::loops = 0;
    LoginManager::step = CONNECT;
    Client::gameServer.switchPort();
    return true;
}

void greet() {
    Player::name37 = Player::usernameInput.toBase37();
    Packet& out = Protocol::outboundBuffer;
    out.offset = 0;
    out.p1(14);
    out.p1((int)(Player::name37 >> 16 & 31));
    const int answer = Protocol::ask(out);
    if (answer == 0) LoginManager::step = SEND;
    else finish(answer);
}

void writeArchiveChecksums(Buffer& out) {
    const Borrowed<Js5> archives[] = {
        Archives::all[Archives::SKELETONS],  Archives::all[Archives::BASES],  Archives::all[Archives::CONFIG],  Archives::all[Archives::INTERFACES],  Archives::all[Archives::SOUNDS],  Archives::all[Archives::MAPS],  Archives::all[Archives::MUSIC],
        Archives::all[Archives::MODELS],  Archives::all[Archives::SPRITES],  Archives::all[Archives::TEXTURE_OPS],  Archives::all[Archives::BINARY], Archives::all[Archives::JINGLES], Archives::all[Archives::SCRIPTS], Archives::all[Archives::FONTS],
        Archives::all[Archives::SAMPLES], Archives::all[Archives::INSTRUMENTS], Archives::all[Archives::LOCS], Archives::all[Archives::ENUMS], Archives::all[Archives::NPCS], Archives::all[Archives::ITEMS], Archives::all[Archives::SEQUENCES],
        Archives::all[Archives::SPOT_ANIMS], Archives::all[Archives::VARBITS], Archives::all[Archives::WORLD_MAPS], Archives::all[Archives::PHRASES], Archives::all[Archives::GLOBAL_PHRASES], Archives::all[Archives::MATERIALS], Archives::all[Archives::PARTICLES],
    };
    for (const Borrowed<Js5>& archive : archives) out.p4(archive->getChecksum());
    if (GlobalConfig::LOGIN_FAKE_IDX28) out.p4(0);
}

// Who logs in goes encrypted, with the key for the numbers of the packets from then on.
void sendLogin() {
    Packet& secret = Protocol::outboundBuffer;
    Protocol::socket->read(Protocol::inboundBuffer.data.data(), 8);
    Protocol::inboundBuffer.offset = 0;
    UniqueArray<int> key(4);
    key[2] = Protocol::inboundBuffer.g4();
    key[3] = Protocol::inboundBuffer.g4();
    key[1] = randomNumber(9.9999999E7);
    key[0] = randomNumber(9.9999999E7);
    secret.offset = 0;
    secret.p1(10);
    for (int part : key) secret.p4(part);
    secret.p8(Player::usernameInput.toBase37());
    secret.pjstr(Player::password);
    for (int i = 0; i < 3 && GlobalConfig::LOGIN_EXTRA_INFO; i++) secret.pjstr("");
    secret.rsaenc(GlobalConfig::rsaKey());

    Buffer out(5000);
    out.p1(Client::state == Client::RECONNECTING ? 18 : 16);  // again after a lost connection, or new
    out.p2(secret.offset + Buffer::gjstrlen(Client::settings) + 159 + (GlobalConfig::LOGIN_FAKE_IDX28 ? 4 : 0));
    out.p4(REVISION);
    out.p1(LoginManager::loginType);
    out.p1(Client::advertSuppressed ? 1 : 0);
    out.p1(1);
    out.p1(DisplayMode::getWindowMode());
    out.p2(GameShell::canvasWidth);
    out.p2(GameShell::canvasHeight);
    out.p1(Preferences::antiAliasingMode);
    Archives::writeComputerId(out);
    out.pjstr(Client::settings);
    out.p4(Client::affiliate);
    out.p4(Preferences::toBits());
    Preferences::sentToServer = true;
    out.p2(Protocol::verifyId);
    writeArchiveChecksums(out);
    out.pdata(secret.data, secret.offset);
    Protocol::socket->write(out.data.data(), out.offset);

    secret.setKey(key);
    for (int& part : key) part += 50;
    Protocol::inboundBuffer.setKey(key);
    LoginManager::step = READ_REPLY;
}

void readReply() {
    const int reply = Protocol::socket->read();
    switch (reply) {
        case HOPPING:
            LoginManager::step = READ_HOP_TIME;
            break;
        case REFUSED:
            LoginManager::step = READ_REFUSAL;
            break;
        case OK:
            LoginManager::step = READ_PLAYER;
            break;
        case WAIT:
            LoginManager::step = DELAYED;
            LoginManager::reply = reply;
            break;
        case RECONNECTED:
            LoginManager::step = IDLE;
            LoginManager::reply = reply;
            break;
        case TRY_AGAIN:
            if (LoginManager::errors < 1) {
                Protocol::close();
                LoginManager::step = CONNECT;
                LoginManager::errors++;
                LoginManager::loops = 0;
                break;
            }
            // fall through
        default:
            finish(reply);
    }
}

void readPlayer() {
    Packet& in = Protocol::inboundBuffer;
    Protocol::socket->read(in.data.data(), 14);
    in.offset = 0;
    LoginManager::staffModLevel = in.g1();
    LoginManager::blackmarks = in.g1();
    LoginManager::playerUnderage = in.g1() == 1;
    LoginManager::parentalChatConsent = in.g1() == 1;
    LoginManager::parentalAdvertConsent = in.g1() == 1;
    LoginManager::mapQuickChat = in.g1() == 1;
    MouseRecorder::isWanted = in.g1() == 1;
    theClient().players.selfId = in.g2();
    LoginManager::playerMember = in.g1() == 1;
    LoginManager::mapMembers = in.g1() == 1;
    LocTypeList::setAllowMembers(LoginManager::mapMembers);
    ObjTypeList::setAllowMembers(LoginManager::mapMembers);
    Protocol::opcode = in.g1isaac();
    Protocol::length = in.g2();
    LoginManager::step = READ_MAP;
}

void readMap() {
    Protocol::socket->read(Protocol::inboundBuffer.data.data(), Protocol::length);
    LoginManager::reply = OK;
    LoginManager::step = IDLE;
    Client::startSession();
    theClient().scene.centralZoneX = -1;
    MapPackets::readMap(Protocol::inboundBuffer, Protocol::length);
    Protocol::opcode = -1;
}

// Goes one step on. False if what it takes hasn't come.
bool advance() {
    const auto hasCome = [](int length) { return Protocol::socket->available() >= length; };
    switch (LoginManager::step) {
        case CONNECT:
            if (GlobalJsonConfig::instance != nullptr) {
                Client::gameServer.host = GlobalJsonConfig::instance->ip_management;
                Client::gameServer.port = GlobalJsonConfig::instance->server_port + Client::worldListId;
            }
            Protocol::socket = Connection::open(Client::gameServer.host, Client::gameServer.port);
            LoginManager::step = GREET;
            return true;
        case GREET:
            if (!Protocol::isOpen()) return false;
            greet();
            return true;
        case SEND:
            if (!hasCome(8)) return false;
            sendLogin();
            return true;
        case READ_REPLY:
            if (!hasCome(1)) return false;
            readReply();
            return LoginManager::step != CONNECT;  // that is for the next cycle
        case CONTINUE:
            Protocol::outboundBuffer.offset = 0;
            Protocol::outboundBuffer.p1isaac(17);
            Protocol::socket->write(Protocol::outboundBuffer.data.data(), Protocol::outboundBuffer.offset);
            LoginManager::step = READ_REPLY;
            return false;
        case READ_HOP_TIME:
            if (!hasCome(1)) return false;
            LoginManager::hopTime = (Protocol::socket->read() + 3) * 60;
            finish(HOPPING);
            return false;
        case READ_REFUSAL:
            if (!hasCome(1)) return false;
            LoginManager::disallowResult = Protocol::socket->read();
            finish(REFUSED);
            return false;
        case READ_PLAYER:
            if (!hasCome(14)) return false;
            readPlayer();
            return true;
        case READ_MAP:
            if (!hasCome(Protocol::length)) return false;
            readMap();
            return false;
        default:  // IDLE, DELAYED
            return false;
    }
}

// Before the login, if no world is chosen: a server says which.

void finishHop(int newReply) {
    LoginManager::reply = newReply;
    LoginManager::hopStep = IDLE;
    Protocol::close();
}

bool retryHop(int failure) {
    if (LoginManager::hopErrors >= 1) {
        finishHop(failure);
        return false;
    }
    Protocol::close();
    LoginManager::hopErrors++;
    LoginManager::hopLoops = 0;
    LoginManager::hopStep = HOP_CONNECT;
    Client::worldListServer.switchPort();
    return true;
}

bool advanceHop() {
    if (LoginManager::hopStep == HOP_CONNECT) {
        Protocol::socket = Connection::open(Client::worldListServer.host, Client::worldListServer.port);
        LoginManager::hopStep = HOP_ASK;
        return true;
    }
    if (LoginManager::hopStep == HOP_ASK) {
        if (!Protocol::isOpen()) return false;
        const int answer = Protocol::ask(Protocol::outboundBuffer);
        if (answer == 101) LoginManager::hopStep = HOP_READ_WORLD;
        else finishHop(answer);
        return true;
    }
    if (LoginManager::hopStep == HOP_READ_WORLD && Protocol::socket->available() >= 2) {
        const int high = Protocol::socket->read();
        WorldList::hopWorld(high << 8 | Protocol::socket->read());
        finishHop(NO_WORLD);
        if (Player::worldId != -1) LoginManager::clear();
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
    Player::usernameInput = username;
    Player::password = password;
    loginType = type;
    if (username == "" || password == "") {
        reply = NOT_ENTERED;
        return;
    }
    if (Player::worldId != -1) {
        clear();
        return;
    }
    hopLoops = 0;
    hopErrors = 0;
    reply = NONE_YET;
    hopStep = HOP_CONNECT;
    Buffer secret(GlobalConfig::keepsMistakes ? 128 : GlobalConfig::MOST_ENCRYPTED);  // the original's is too small 1 time in 14
    secret.p1(10);
    secret.p2(randomNumber(99999.0));
    secret.p2(REVISION);
    secret.p8(username.toBase37());
    secret.p4(randomNumber(9.9999999E7));
    secret.pjstr(password);
    secret.p4(randomNumber(9.9999999E7));
    secret.rsaenc(GlobalConfig::rsaKey());
    Packet& out = Protocol::outboundBuffer;
    out.offset = 0;
    out.p1(210);
    out.p1(secret.offset);
    out.pdata(secret.data, secret.offset);
}

void LoginManager::processLogout() {
    Protocol::close();
    Caches::clear();
    theClient().scene.clear();
    for (const auto& map : theClient().pathFinder.collisionMaps) map->clear();
    WorldMap::clear(false);
    MidiPlayer::fadeOut();
    MidiPlayer::jingle = false;
    MusicPlayer::groupId = -1;
    AreaSoundManager::clear(true);
    theClient().scene.dynamicMapRegion = false;
    theClient().scene.centralZoneX = theClient().scene.centralZoneY = 0;
    theClient().camera.originX = theClient().camera.originY = 0;
    MiniMap::arrows.fill(HintArrow());
    theClient().players.clear();
    theClient().npcs.clear();
    GroundItems::clear();
    theClient().camera.release();
    Protocol::verifyId = 0;
    VarpDomain::reset();
    TitleScreen::open();
}

void LoginManager::reconnect() {
    Protocol::reset();
    MiniMenu::isOpen = false;
    MiniMenu::truncate(0);
    MiniMap::flagX = 0;
    MiniMap::state = 0;
    Player::rebootTimer = 0;
    for (const Ref<Player>& player : theClient().players.players) {
        if (player != nullptr) player->faceEntity = -1;
    }
    for (const Ref<Npc>& npc : theClient().npcs.npcs) {
        if (npc != nullptr) npc->faceEntity = -1;
    }
    Inv::clear();
    theClient().camera.mode = Camera::FOLLOW;
    Client::setState(Client::PLAYING);
    ScreenAreas::redrawAll();
    ClientProt::sendWindowDetails();
}

} // namespace rt4
