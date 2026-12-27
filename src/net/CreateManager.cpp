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

namespace {

enum Step { IDLE, CONNECT, ASK, READ_COUNT, READ_NAMES };
enum Reply { SUGGESTIONS = 21, NONE_YET = -3, FAILED = -4, TIMED_OUT = -5 };

const int MAX_CYCLES = 2000;

int randomNumber(double limit) { return truncToInt(randomDouble() * limit); }

} // namespace

struct CreateManager::Hidden {
    int cycles = 0;
    bool isRetry = false;
};

namespace {

typedef CreateManager::Hidden Hidden;

Packet& beginQuestion(Hidden& my, int opcode) {
    theClient().accountCreation.step = CONNECT;
    theClient().accountCreation.reply = NONE_YET;
    my.cycles = 0;
    my.isRetry = false;
    theClient().protocol.outboundBuffer.offset = 0;
    theClient().protocol.outboundBuffer.p1(opcode);
    return theClient().protocol.outboundBuffer;
}

void writeName(Buffer& out, int64_t name) {
    if (GlobalConfig::LOGIN_USE_STRINGS) out.pjstr(Base37::decode37(name));
    else out.p8(name);
}

void finish(int reply) {
    theClient().accountCreation.reply = reply;
    theClient().accountCreation.step = IDLE;
    theClient().protocol.close();
}

// Once, on the other port. False if that has happened.
bool retry(Hidden& my, int failure) {
    if (my.isRetry) {
        finish(failure);
        return false;
    }
    theClient().protocol.close();
    my.isRetry = true;
    my.cycles = 0;
    theClient().accountCreation.step = CONNECT;
    theClient().gameServer.switchPort();
    return true;
}

// False if what the next step takes hasn't come.
bool advance() {
    std::vector<Text>& names = theClient().accountCreation.suggestedNames;
    switch (theClient().accountCreation.step) {
        case CONNECT:
            theClient().protocol.socket = Connection::open(theClient().gameServer.host, theClient().gameServer.port);
            theClient().accountCreation.step = ASK;
            return true;
        case ASK: {
            if (!theClient().protocol.isOpen()) return false;
            const int answer = theClient().protocol.ask(theClient().protocol.outboundBuffer);
            if (answer == SUGGESTIONS) theClient().accountCreation.step = READ_COUNT;
            else finish(answer);
            return true;
        }
        case READ_COUNT:
            if (theClient().protocol.socket->available() < 1) return false;
            names.assign(theClient().protocol.socket->read(), Text());
            theClient().accountCreation.step = READ_NAMES;
            return true;
        case READ_NAMES: {
            const int length = (int)names.size() * 8;
            if (theClient().protocol.socket->available() < length) return false;
            theClient().protocol.inboundBuffer.offset = 0;
            theClient().protocol.socket->read(theClient().protocol.inboundBuffer.data.data(), length);
            for (Text& name : names) name = Base37::decode37(theClient().protocol.inboundBuffer.g8());
            finish(SUGGESTIONS);
            return false;
        }
        default:
            return false;
    }
}

} // namespace

CreateManager::CreateManager() : hidden(new Hidden()) {}
CreateManager::~CreateManager() = default;

void CreateManager::loop() {
    Hidden& my = *hidden;
    if (step == IDLE) return;
    try {
        if (++my.cycles > MAX_CYCLES && !retry(my, TIMED_OUT)) return;
        while (advance()) {}
    } catch (const IoError&) {
        retry(my, FAILED);
    }
}

void CreateManager::checkName(int64_t name) { Hidden& my = *hidden; writeName(beginQuestion(my, 186), name); }

void CreateManager::checkInfo(int year, int country, int day, int month) {
    Hidden& my = *hidden;
    Packet& out = beginQuestion(my, 147);
    out.p1(day);
    out.p1(month);
    out.p2(year);
    out.p2(country);
}

void CreateManager::createAccount(int day, int country, int month, const Text& password, int64_t name, int year) {
    Hidden& my = *hidden;
    Buffer secret(GlobalConfig::MOST_ENCRYPTED);
    secret.p1(10);
    secret.p2(randomNumber(99999.0));
    secret.p2(530);
    writeName(secret, name);
    secret.p4(randomNumber(9.9999999E7));
    secret.pjstr(password);
    secret.p4(randomNumber(9.9999999E7));
    secret.p2(theClient().affiliate);
    secret.p1(day);
    secret.p1(month);
    secret.p4(randomNumber(9.9999999E7));
    secret.p2(year);
    secret.p2(country);
    secret.p4(randomNumber(9.9999999E7));
    secret.rsaenc(GlobalConfig::rsaKey());
    Packet& out = beginQuestion(my, 36);
    out.p1(secret.offset);
    out.pdata(secret.data, secret.offset);
}

} // namespace rt4
