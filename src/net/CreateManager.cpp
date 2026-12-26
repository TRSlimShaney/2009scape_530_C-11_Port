#include "net/CreateManager.h"

#include "client/Client.h"
#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/Base37.h"
#include "core/Errors.h"
#include "core/Packet.h"
#include "core/Random.h"
#include "net/Connection.h"
#include "net/Protocol.h"

namespace rt4 {

int CreateManager::step = 0;
int CreateManager::reply = -2;
std::vector<Text> CreateManager::suggestedNames;

namespace {

enum Step { IDLE, CONNECT, ASK, READ_COUNT, READ_NAMES };
enum Reply { SUGGESTIONS = 21, NONE_YET = -3, FAILED = -4, TIMED_OUT = -5 };

const int MAX_CYCLES = 2000;

int s_cycles = 0;
bool s_isRetry = false;

int randomNumber(double limit) { return truncToInt(randomDouble() * limit); }

Packet& beginQuestion(int opcode) {
    CreateManager::step = CONNECT;
    CreateManager::reply = NONE_YET;
    s_cycles = 0;
    s_isRetry = false;
    Protocol::outboundBuffer->offset = 0;
    Protocol::outboundBuffer->p1(opcode);
    return *Protocol::outboundBuffer;
}

void writeName(Buffer& out, int64_t name) {
    if (GlobalConfig::LOGIN_USE_STRINGS) out.pjstr(Base37::decode37(name));
    else out.p8(name);
}

void finish(int reply) {
    CreateManager::reply = reply;
    CreateManager::step = IDLE;
    Protocol::close();
}

// Once, on the other port. False if that has happened.
bool retry(int failure) {
    if (s_isRetry) {
        finish(failure);
        return false;
    }
    Protocol::close();
    s_isRetry = true;
    s_cycles = 0;
    CreateManager::step = CONNECT;
    Client::gameServer.switchPort();
    return true;
}

// False if what the next step takes hasn't come.
bool advance() {
    std::vector<Text>& names = CreateManager::suggestedNames;
    switch (CreateManager::step) {
        case CONNECT:
            Protocol::socket = Connection::open(Client::gameServer.host, Client::gameServer.port);
            CreateManager::step = ASK;
            return true;
        case ASK: {
            if (!Protocol::isOpen()) return false;
            const int answer = Protocol::ask(*Protocol::outboundBuffer);
            if (answer == SUGGESTIONS) CreateManager::step = READ_COUNT;
            else finish(answer);
            return true;
        }
        case READ_COUNT:
            if (Protocol::socket->available() < 1) return false;
            names.assign(Protocol::socket->read(), Text());
            CreateManager::step = READ_NAMES;
            return true;
        case READ_NAMES: {
            const int length = (int)names.size() * 8;
            if (Protocol::socket->available() < length) return false;
            Protocol::inboundBuffer->offset = 0;
            Protocol::socket->read(Protocol::inboundBuffer->data.data(), length);
            for (Text& name : names) name = Base37::decode37(Protocol::inboundBuffer->g8());
            finish(SUGGESTIONS);
            return false;
        }
        default:
            return false;
    }
}

} // namespace

void CreateManager::loop() {
    if (step == IDLE) return;
    try {
        if (++s_cycles > MAX_CYCLES && !retry(TIMED_OUT)) return;
        while (advance()) {}
    } catch (const IoError&) {
        retry(FAILED);
    }
}

void CreateManager::checkName(int64_t name) { writeName(beginQuestion(186), name); }

void CreateManager::checkInfo(int year, int country, int day, int month) {
    Packet& out = beginQuestion(147);
    out.p1(day);
    out.p1(month);
    out.p2(year);
    out.p2(country);
}

void CreateManager::createAccount(int day, int country, int month, const Text& password, int64_t name, int year) {
    Buffer secret(GlobalConfig::MOST_ENCRYPTED);
    secret.p1(10);
    secret.p2(randomNumber(99999.0));
    secret.p2(530);
    writeName(secret, name);
    secret.p4(randomNumber(9.9999999E7));
    secret.pjstr(password);
    secret.p4(randomNumber(9.9999999E7));
    secret.p2(Client::affiliate);
    secret.p1(day);
    secret.p1(month);
    secret.p4(randomNumber(9.9999999E7));
    secret.p2(year);
    secret.p2(country);
    secret.p4(randomNumber(9.9999999E7));
    secret.rsaenc(GlobalConfig::rsaKey());
    Packet& out = beginQuestion(36);
    out.p1(secret.offset);
    out.pdata(secret.data, secret.offset);
}

} // namespace rt4
