#include "net/Protocol.h"

#include "client/client.h"
#include "core/Packet.h"
#include "core/ErrorLog.h"
#include "net/BufferedSocket.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "net/PrivilegedRequest.h"
#include "net/ServerPackets.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

Ref<Packet> Protocol::inboundBuffer;
Ref<Packet> Protocol::outboundBuffer;
Ref<BufferedSocket> Protocol::socket;
Ref<PrivilegedRequest> Protocol::socketRequest;
int Protocol::verifyId = 0;
int Protocol::opcode = 0;
int Protocol::length = 0;
bool Protocol::verifyIdChanged = false;
int Protocol::opcode4 = 0;
int Protocol::opcode3 = 0;
int Protocol::opcode2 = 0;
int Protocol::logoutTimer = 0;
Ref<BufferedSocket> Protocol::previousSocket;
Ref<PrivilegedRequest> Protocol::openUrlRequest;
bool Protocol::newTab;
int Protocol::ticksSinceWrite = 0;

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
        socket->read(0, 1, inboundBuffer->data);
        inboundBuffer->offset = 0;
        opcode = inboundBuffer->g1isaac();
        const ServerPacket* const packet = ServerPackets::find(opcode);
        length = packet == nullptr ? 0 : packet->length;
    }
    if (length == -1) {
        if (available <= 0) {
            return false;
        }
        socket->read(0, 1, inboundBuffer->data);
        available--;
        length = inboundBuffer->data[0] & 0xFF;
    } else if (length == -2) {
        if (available <= 1) {
            return false;
        }
        available -= 2;
        socket->read(0, 2, inboundBuffer->data);
        inboundBuffer->offset = 0;
        length = inboundBuffer->g2();
    }
    if (length > available) {
        return false;
    }
    inboundBuffer->offset = 0;
    socket->read(0, length, inboundBuffer->data);
    opcode4 = opcode3;
    opcode3 = opcode2;
    opcode2 = opcode;
    LoginManager::ticksSinceLastPacket = 0;
    const ServerPacket* const packet = ServerPackets::find(opcode);
    if (packet == nullptr) {
        reportError(jvm::String("T1 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length));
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
    } catch (const jvm::IOException& ex) {
        jvm::printStackTrace(ex);
        handleConnectionLost();
        return true;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        jvm::String errorMsg = jvm::String("T2 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length) + jvm::String(",") + jvm::str((Camera::originX + PlayerList::self->steps[0].x)) + jvm::String(",") + jvm::str((PlayerList::self->steps[0].y + Camera::originY)) + jvm::String(" - ");
        for (int i = 0; i < length && i < 50; i++) {
            errorMsg = errorMsg + jvm::str(inboundBuffer->data[i]) + jvm::String(",");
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
        socket->write(outboundBuffer->data, outboundBuffer->offset);
        ticksSinceWrite = 0;
        outboundBuffer->offset = 0;
    } catch (const jvm::IOException&) {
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
