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

Packet& beginQuestion(Client& client, Hidden& my, int opcode) {
    client.accountCreation.step = CONNECT;
    client.accountCreation.reply = NONE_YET;
    my.cycles = 0;
    my.isRetry = false;
    client.protocol.outboundBuffer.offset = 0;
    client.protocol.outboundBuffer.p1(opcode);
    return client.protocol.outboundBuffer;
}

void writeName(Buffer& out, int64_t name) {
    if (GlobalConfig::LOGIN_USE_STRINGS) out.pjstr(Base37::decode37(name));
    else out.p8(name);
}

void finish(Client& client, int reply) {
    client.accountCreation.reply = reply;
    client.accountCreation.step = IDLE;
    client.protocol.close();
}

// Once, on the other port. False if that has happened.
bool retry(Client& client, Hidden& my, int failure) {
    if (my.isRetry) {
        finish(client, failure);
        return false;
    }
    client.protocol.close();
    my.isRetry = true;
    my.cycles = 0;
    client.accountCreation.step = CONNECT;
    client.gameServer.switchPort();
    return true;
}

// False if what the next step takes hasn't come.
bool advance(Client& client) {
    std::vector<Text>& names = client.accountCreation.suggestedNames;
    switch (client.accountCreation.step) {
        case CONNECT:
            client.protocol.socket = Connection::open(client, client.gameServer.host, client.gameServer.port);
            client.accountCreation.step = ASK;
            return true;
        case ASK: {
            if (!client.protocol.isOpen()) return false;
            const int answer = client.protocol.ask(client.protocol.outboundBuffer);
            if (answer == SUGGESTIONS) client.accountCreation.step = READ_COUNT;
            else finish(client, answer);
            return true;
        }
        case READ_COUNT:
            if (client.protocol.socket->available() < 1) return false;
            names.assign(client.protocol.socket->read(), Text());
            client.accountCreation.step = READ_NAMES;
            return true;
        case READ_NAMES: {
            const int length = (int)names.size() * 8;
            if (client.protocol.socket->available() < length) return false;
            client.protocol.inboundBuffer.offset = 0;
            client.protocol.socket->read(client.protocol.inboundBuffer.data.data(), length);
            for (Text& name : names) name = Base37::decode37(client.protocol.inboundBuffer.g8());
            finish(client, SUGGESTIONS);
            return false;
        }
        default:
            return false;
    }
}

} // namespace

CreateManager::CreateManager(Client& client) : client_(client), hidden(new Hidden()) {}
CreateManager::~CreateManager() = default;

void CreateManager::loop() {
    Hidden& my = *hidden;
    if (step == IDLE) return;
    try {
        if (++my.cycles > MAX_CYCLES && !retry(client_, my, TIMED_OUT)) return;
        while (advance(client_)) {}
    } catch (const IoError&) {
        retry(client_, my, FAILED);
    }
}

void CreateManager::checkName(int64_t name) { Hidden& my = *hidden; writeName(beginQuestion(client_, my, 186), name); }

void CreateManager::checkInfo(int year, int country, int day, int month) {
    Hidden& my = *hidden;
    Packet& out = beginQuestion(client_, my, 147);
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
    secret.p2(client_.affiliate);
    secret.p1(day);
    secret.p1(month);
    secret.p4(randomNumber(9.9999999E7));
    secret.p2(year);
    secret.p2(country);
    secret.p4(randomNumber(9.9999999E7));
    secret.rsaenc(GlobalConfig::rsaKey());
    Packet& out = beginQuestion(client_, my, 36);
    out.p1(secret.offset);
    out.pdata(secret.data, secret.offset);
}

} // namespace rt4
