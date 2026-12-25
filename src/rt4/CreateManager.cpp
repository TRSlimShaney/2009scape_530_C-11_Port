#include "rt4/CreateManager.h"

#include "rt4/AudioChannel.h"
#include "rt4/Base37.h"
#include "rt4/Buffer.h"
#include "rt4/BufferedSocket.h"
#include "rt4/GameShell.h"
#include "rt4/GlobalConfig.h"
#include "rt4/JagString.h"
#include "rt4/Packet.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/SignLink.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int CreateManager::step = 0;
int CreateManager::loops = 0;
int CreateManager::errors = 0;
int CreateManager::reply = -2;
jvm::JArray<jvm::Ref<JagString> > CreateManager::suggestedNames;

CreateManager::CreateManager() {
}

CreateManager::~CreateManager() {
}

void CreateManager::loop() {
    if (step == 0) {
        return;
    }
    try {
        if (++loops > 2000) {
            if (Protocol::socket != nullptr) {
                Protocol::socket->close();
                Protocol::socket = nullptr;
            }
            if (errors >= 1) {
                reply = -5;
                step = 0;
                return;
            }
            step = 1;
            loops = 0;
            errors++;
            if (client::port == client::defaultPort) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
        }
        if (step == 1) {
            Protocol::socketRequest = GameShell::signLink->openSocket(client::hostname, client::port);
            step = 2;
        }
        int response = 0;
        if (step == 2) {
            if (Protocol::socketRequest->status == 2) {
                throw jvm::IOException();
            }
            if (Protocol::socketRequest->status != 1) {
                return;
            }
            Protocol::socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(Protocol::socketRequest->result), GameShell::signLink);
            Protocol::socketRequest = nullptr;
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
            if (response != 21) {
                reply = response;
                step = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            step = 3;
        }
        if (step == 3) {
            if (Protocol::socket->available() < 1) {
                return;
            }
            suggestedNames = jvm::JArray<jvm::Ref<JagString> >(Protocol::socket->read());
            step = 4;
        }
        if (step == 4) {
            if (Protocol::socket->available() < suggestedNames.length() * 8) {
                return;
            }
            Protocol::inboundBuffer->offset = 0;
            Protocol::socket->read(0, suggestedNames.length() * 8, Protocol::inboundBuffer->data);
            for (response = 0; response < suggestedNames.length(); response++) {
                suggestedNames[response] = Base37::decode37(Protocol::inboundBuffer->g8());
            }
            reply = 21;
            step = 0;
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
    } catch (const jvm::IOException&) {
        if (Protocol::socket != nullptr) {
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
        if (errors < 1) {
            errors++;
            if (client::defaultPort == client::port) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
            loops = 0;
            step = 1;
        } else {
            reply = -4;
            step = 0;
        }
    }
}

void CreateManager::checkName(int64_t name) {
    Protocol::outboundBuffer->offset = 0;
    Protocol::outboundBuffer->p1(186);
    if (GlobalConfig::LOGIN_USE_STRINGS) {
        Protocol::outboundBuffer->pjstr(Base37::decode37(name));
    } else {
        Protocol::outboundBuffer->p8(name);
    }
    step = 1;
    loops = 0;
    errors = 0;
    reply = -3;
}

void CreateManager::checkInfo(int year, int country, int day, int month) {
    Protocol::outboundBuffer->offset = 0;
    Protocol::outboundBuffer->p1(147);
    Protocol::outboundBuffer->p1(day);
    Protocol::outboundBuffer->p1(month);
    Protocol::outboundBuffer->p2(year);
    Protocol::outboundBuffer->p2(country);
    loops = 0;
    errors = 0;
    step = 1;
    reply = -3;
}

void CreateManager::createAccount(int day, int country, int month, jvm::Ref<JagString> password, int64_t name, int year) {
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(GlobalConfig::LOGIN_USE_STRINGS ? 129 : 128);
    buffer->p1(10);
    buffer->p2(jvm::d2i((jvm::mathRandom() * 99999.0)));
    buffer->p2(530);
    if (GlobalConfig::LOGIN_USE_STRINGS) {
        buffer->pjstr(Base37::decode37(name));
    } else {
        buffer->p8(name);
    }
    buffer->p4(jvm::d2i((jvm::mathRandom() * 9.9999999E7)));
    buffer->pjstr(password);
    buffer->p4(jvm::d2i((jvm::mathRandom() * 9.9999999E7)));
    buffer->p2(client::affiliate);
    buffer->p1(day);
    buffer->p1(month);
    buffer->p4(jvm::d2i((jvm::mathRandom() * 9.9999999E7)));
    buffer->p2(year);
    buffer->p2(country);
    buffer->p4(jvm::d2i((jvm::mathRandom() * 9.9999999E7)));
    buffer->rsaenc(GlobalConfig::RSA_EXPONENT, GlobalConfig::RSA_MODULUS);
    Protocol::outboundBuffer->offset = 0;
    Protocol::outboundBuffer->p1(36);
    Protocol::outboundBuffer->p1(buffer->offset);
    Protocol::outboundBuffer->pdata(buffer->data, buffer->offset);
    reply = -3;
    step = 1;
    loops = 0;
    errors = 0;
}

} // namespace rt4
