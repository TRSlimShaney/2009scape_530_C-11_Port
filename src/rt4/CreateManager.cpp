// rt4/CreateManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- CreateManager ---------------------------------------------------------

jint CreateManager::step = 0;
jint CreateManager::loops = 0;
jint CreateManager::errors = 0;
jint CreateManager::reply = -2;
jvm::JArray<jvm::Ref<JagString> > CreateManager::suggestedNames;

CreateManager::CreateManager() {
}

CreateManager::~CreateManager() {
}

// client!mh.f (B)V
void CreateManager::loop() {
    if (CreateManager::step == 0) {
        return;
    }
    try {
        if (++CreateManager::loops > 2000) {
            if (Protocol::socket != nullptr) {
                Protocol::socket->close();
                Protocol::socket = nullptr;
            }
            if (CreateManager::errors >= 1) {
                CreateManager::reply = -5;
                CreateManager::step = 0;
                return;
            }
            CreateManager::step = 1;
            CreateManager::loops = 0;
            CreateManager::errors++;
            if (client::port == client::defaultPort) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
        }
        if (CreateManager::step == 1) {
            Protocol::socketRequest = GameShell::signLink->openSocket(client::hostname, client::port);
            CreateManager::step = 2;
        }
        jint response = 0;
        if (CreateManager::step == 2) {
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
                CreateManager::reply = response;
                CreateManager::step = 0;
                Protocol::socket->close();
                Protocol::socket = nullptr;
                return;
            }
            CreateManager::step = 3;
        }
        if (CreateManager::step == 3) {
            if (Protocol::socket->available() < 1) {
                return;
            }
            CreateManager::suggestedNames = jvm::JArray<jvm::Ref<JagString> >(Protocol::socket->read());
            CreateManager::step = 4;
        }
        if (CreateManager::step == 4) {
            if (Protocol::socket->available() < CreateManager::suggestedNames.length() * 8) {
                return;
            }
            Protocol::inboundBuffer->offset = 0;
            Protocol::socket->read(0, CreateManager::suggestedNames.length() * 8, Protocol::inboundBuffer->data);
            for (response = 0; response < CreateManager::suggestedNames.length(); response++) {
                CreateManager::suggestedNames[response] = Base37::decode37(Protocol::inboundBuffer->g8());
            }
            CreateManager::reply = 21;
            CreateManager::step = 0;
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
    } catch (const jvm::IOException&) {
        if (Protocol::socket != nullptr) {
            Protocol::socket->close();
            Protocol::socket = nullptr;
        }
        if (CreateManager::errors < 1) {
            CreateManager::errors++;
            if (client::defaultPort == client::port) {
                client::port = client::alternatePort;
            } else {
                client::port = client::defaultPort;
            }
            CreateManager::loops = 0;
            CreateManager::step = 1;
        } else {
            CreateManager::reply = -4;
            CreateManager::step = 0;
        }
    }
}

// client!gd.a (JI)V
void CreateManager::checkName(jlong name) {
    Protocol::outboundBuffer->offset = 0;
    Protocol::outboundBuffer->p1(186);
    if (GlobalConfig::LOGIN_USE_STRINGS) {
        Protocol::outboundBuffer->pjstr(Base37::decode37(name));
    } else {
        Protocol::outboundBuffer->p8(name);
    }
    CreateManager::step = 1;
    CreateManager::loops = 0;
    CreateManager::errors = 0;
    CreateManager::reply = -3;
}

// client!jl.a (IIIII)V
void CreateManager::checkInfo(jint year, jint country, jint day, jint month) {
    Protocol::outboundBuffer->offset = 0;
    Protocol::outboundBuffer->p1(147);
    Protocol::outboundBuffer->p1(day);
    Protocol::outboundBuffer->p1(month);
    Protocol::outboundBuffer->p2(year);
    Protocol::outboundBuffer->p2(country);
    CreateManager::loops = 0;
    CreateManager::errors = 0;
    CreateManager::step = 1;
    CreateManager::reply = -3;
}

// client!da.a (IIIILclient!na;JI)V
void CreateManager::createAccount(jint day, jint country, jint month, jvm::Ref<JagString> password, jlong name, jint year) {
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
    CreateManager::reply = -3;
    CreateManager::step = 1;
    CreateManager::loops = 0;
    CreateManager::errors = 0;
}


} // namespace rt4
