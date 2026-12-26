#include "net/Protocol.h"

#include <string>

#include "core/Errors.h"
#include "client/client.h"
#include "core/Object.h"
#include "core/Packet.h"
#include "core/ErrorLog.h"
#include "net/ClientProt.h"
#include "net/Connection.h"
#include "net/LoginManager.h"
#include "net/ServerPackets.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

Ref<Packet> Protocol::inboundBuffer;
Ref<Packet> Protocol::outboundBuffer;
Ref<Connection> Protocol::socket;
int Protocol::verifyId = 0;
int Protocol::opcode = 0;
int Protocol::length = 0;
bool Protocol::verifyIdChanged = false;
int Protocol::opcode4 = 0;
int Protocol::opcode3 = 0;
int Protocol::opcode2 = 0;
int Protocol::logoutTimer = 0;
Ref<Connection> Protocol::previousSocket;
int Protocol::ticksSinceWrite = 0;

bool Protocol::isOpen() {
    if (socket->state() == Connection::FAILED) throw IoError("no connection");
    return socket->state() == Connection::OPEN;
}

int Protocol::ask(const Packet& out) {
    socket->write(out.data.data(), out.offset);
    client::ignoreAudioGap();  // reading waits
    const int answer = socket->read();
    client::ignoreAudioGap();
    return answer;
}

void Protocol::close() {
    if (socket != nullptr) socket->close();
    socket = nullptr;
}

void Protocol::reset() {
    inboundBuffer->offset = outboundBuffer->offset = 0;
    opcode = opcode2 = opcode3 = opcode4 = -1;
    length = 0;
    LoginManager::ticksSinceLastPacket = 0;
}

bool Protocol::readPacketInternal() {
    if (socket == nullptr) {
        return false;
    }
    int available = socket->available();
    if (available == 0) {
        return false;
    }
    if (opcode == -1) {
        available--;
        socket->read(inboundBuffer->data.data(), 1);
        inboundBuffer->offset = 0;
        opcode = inboundBuffer->g1isaac();
        const ServerPacket* const packet = ServerPackets::find(opcode);
        length = packet == nullptr ? 0 : packet->length;
    }
    if (length == -1) {
        if (available <= 0) {
            return false;
        }
        socket->read(inboundBuffer->data.data(), 1);
        available--;
        length = inboundBuffer->data[0] & 0xFF;
    } else if (length == -2) {
        if (available <= 1) {
            return false;
        }
        available -= 2;
        socket->read(inboundBuffer->data.data(), 2);
        inboundBuffer->offset = 0;
        length = inboundBuffer->g2();
    }
    if (length > available) {
        return false;
    }
    inboundBuffer->offset = 0;
    socket->read(inboundBuffer->data.data(), length);
    opcode4 = opcode3;
    opcode3 = opcode2;
    opcode2 = opcode;
    LoginManager::ticksSinceLastPacket = 0;
    const ServerPacket* const packet = ServerPackets::find(opcode);
    if (packet == nullptr) {
        reportError(std::string("T1 - ") + std::to_string(opcode) + std::string(",") + std::to_string(opcode3) + std::string(",") + std::to_string(opcode4) + std::string(" - ") + std::to_string(length));
        LoginManager::processLogout();
        return true;
    }
    packet->read(*inboundBuffer, length);
    opcode = -1;
    return true;
}

bool Protocol::readPacket() {
    try {
        return readPacketInternal();
    } catch (const IoError& ex) {
        reportError(ex);
        handleConnectionLost();
        return true;
    } catch (const Error& ex) {
        reportError(ex);
        std::string errorMsg = std::string("T2 - ") + std::to_string(opcode) + std::string(",") + std::to_string(opcode3) + std::string(",") + std::to_string(opcode4) + std::string(" - ") + std::to_string(length) + std::string(",") + std::to_string((Camera::originX + PlayerList::self->steps[0].x)) + std::string(",") + std::to_string((PlayerList::self->steps[0].y + Camera::originY)) + std::string(" - ");
        for (int i = 0; i < length && i < 50; i++) {
            errorMsg = errorMsg + std::to_string(inboundBuffer->data[i]) + std::string(",");
        }
        reportError(errorMsg, ex);
        LoginManager::processLogout();
        return true;
    }
}

void Protocol::setVerifyId(int id) {
    verifyId = (id + 1) & 0xFFFF;
    verifyIdChanged = true;
}

void Protocol::flush() {
    ticksSinceWrite++;
    if (ticksSinceWrite > 50) outboundBuffer->p1isaac(ClientProt::NO_TIMEOUT);
    if (verifyIdChanged) {
        outboundBuffer->p1isaac(ClientProt::TRANSMITVAR_VERIFYID);
        outboundBuffer->p2(verifyId);
        verifyIdChanged = false;
    }
    if (socket == nullptr || outboundBuffer->offset == 0) return;
    try {
        socket->write(outboundBuffer->data.data(), outboundBuffer->offset);
        ticksSinceWrite = 0;
        outboundBuffer->offset = 0;
    } catch (const IoError&) {
        handleConnectionLost();
    }
}

void Protocol::handleConnectionLost() {
    if (logoutTimer > 0) {
        LoginManager::processLogout();
    } else {
        previousSocket = socket;
        socket = nullptr;
        client::setGameState(40);
    }
}

void Protocol::clinit() {
    inboundBuffer = makeRef<Packet>(65536);
    outboundBuffer = makeRef<Packet>(5000);
}

} // namespace rt4
