#include "net/Protocol.h"

#include <algorithm>
#include <string>

#include "core/Errors.h"
#include "client/Client.h"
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


bool Protocol::isOpen() {
    if (socket->state() == Connection::FAILED) throw IoError("no connection");
    return socket->state() == Connection::OPEN;
}

int Protocol::ask(const Packet& out) {
    socket->write(out.data.data(), out.offset);
    theClient().ignoreAudioGap();  // reading waits
    const int answer = socket->read();
    theClient().ignoreAudioGap();
    return answer;
}

void Protocol::close() {
    if (socket != nullptr) socket->close();
    socket = nullptr;
}

void Protocol::reset() {
    inboundBuffer.offset = outboundBuffer.offset = 0;
    opcode = opcode2 = opcode3 = opcode4 = -1;
    length = 0;
    theClient().login.ticksSinceLastPacket = 0;
}

namespace {

// The packet being read and the two before it, and how long it is
std::string describePacket() {
    return std::to_string(theClient().protocol.opcode) + "," + std::to_string(theClient().protocol.opcode3) + "," + std::to_string(theClient().protocol.opcode4) + " - " + std::to_string(theClient().protocol.length);
}

std::string describeBytes() {
    const int WANTED = 50;
    std::string bytes;
    for (int i = 0; i < std::min(theClient().protocol.length, WANTED); i++) bytes += std::to_string(theClient().protocol.inboundBuffer.data[i]) + ",";
    return bytes;
}

// Reads that many bytes, if they have come.
bool fetch(int& available, int count) {
    if (available < count) return false;
    available -= count;
    theClient().protocol.socket->read(theClient().protocol.inboundBuffer.data.data(), count);
    theClient().protocol.inboundBuffer.offset = 0;
    return true;
}

} // namespace

// A packet begins with its opcode, then its length if that isn't always the same. What has been read of one stays
// known until the rest has come.
bool Protocol::readPacketInternal() {
    int available = socket == nullptr ? 0 : socket->available();
    if (available == 0) return false;
    Packet& in = inboundBuffer;
    if (opcode == -1) {
        fetch(available, 1);
        opcode = in.g1isaac();
        const ServerPacket* const packet = ServerPackets::find(opcode);
        length = packet == nullptr ? 0 : packet->length;
    }
    if (length == -1) {
        if (!fetch(available, 1)) return false;
        length = in.g1();
    } else if (length == -2) {
        if (!fetch(available, 2)) return false;
        length = in.g2();
    }
    if (!fetch(available, length)) return false;
    opcode4 = opcode3;
    opcode3 = opcode2;
    opcode2 = opcode;
    theClient().login.ticksSinceLastPacket = 0;
    const ServerPacket* const packet = ServerPackets::find(opcode);
    if (packet == nullptr) {
        reportError("T1 - " + describePacket());
        theClient().login.processLogout();
        return true;
    }
    packet->read(in, length);
    opcode = -1;
    return true;
}

bool Protocol::readPacket() {
    try {
        return readPacketInternal();
    } catch (const IoError& error) {
        reportError(error);
        handleConnectionLost();
    } catch (const Error& error) {
        const PathingEntity::Step& at = theClient().players.self->steps[0];
        reportError(error);
        reportError("T2 - " + describePacket() + "," + std::to_string(theClient().camera.originX + at.x) + "," + std::to_string(theClient().camera.originY + at.y) + " - " + describeBytes(), error);
        theClient().login.processLogout();
    }
    return true;
}

void Protocol::setVerifyId(int id) {
    verifyId = (id + 1) & 0xFFFF;
    verifyIdChanged = true;
}

void Protocol::flush() {
    ticksSinceWrite++;
    if (ticksSinceWrite > 50) outboundBuffer.p1isaac(ClientProt::NO_TIMEOUT);
    if (verifyIdChanged) {
        outboundBuffer.p1isaac(ClientProt::TRANSMITVAR_VERIFYID);
        outboundBuffer.p2(verifyId);
        verifyIdChanged = false;
    }
    if (socket == nullptr || outboundBuffer.offset == 0) return;
    try {
        socket->write(outboundBuffer.data.data(), outboundBuffer.offset);
        ticksSinceWrite = 0;
        outboundBuffer.offset = 0;
    } catch (const IoError&) {
        handleConnectionLost();
    }
}

void Protocol::handleConnectionLost() {
    if (logoutTimer > 0) {
        theClient().login.processLogout();
    } else {
        previousSocket = std::move(socket);
        theClient().setState(Client::RECONNECTING);
    }
}

} // namespace rt4
