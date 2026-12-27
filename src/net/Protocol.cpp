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


Protocol::Protocol(Client& client) : client_(client) {}

bool Protocol::isOpen() {
    if (socket->state() == Connection::FAILED) throw IoError("no connection");
    return socket->state() == Connection::OPEN;
}

int Protocol::ask(const Packet& out) {
    socket->write(out.data.data(), out.offset);
    client_.ignoreAudioGap();  // reading waits
    const int answer = socket->read();
    client_.ignoreAudioGap();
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
    client_.login.ticksSinceLastPacket = 0;
}

namespace {

// The packet being read and the two before it, and how long it is
std::string describePacket(Client& client) {
    return std::to_string(client.protocol.opcode) + "," + std::to_string(client.protocol.opcode3) + "," + std::to_string(client.protocol.opcode4) + " - " + std::to_string(client.protocol.length);
}

std::string describeBytes(Client& client) {
    const int WANTED = 50;
    std::string bytes;
    for (int i = 0; i < std::min(client.protocol.length, WANTED); i++) bytes += std::to_string(client.protocol.inboundBuffer.data[i]) + ",";
    return bytes;
}

// Reads that many bytes, if they have come.
bool fetch(Client& client, int& available, int count) {
    if (available < count) return false;
    available -= count;
    client.protocol.socket->read(client.protocol.inboundBuffer.data.data(), count);
    client.protocol.inboundBuffer.offset = 0;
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
        fetch(client_, available, 1);
        opcode = in.g1isaac();
        const ServerPacket* const packet = ServerPackets::find(opcode);
        length = packet == nullptr ? 0 : packet->length;
    }
    if (length == -1) {
        if (!fetch(client_, available, 1)) return false;
        length = in.g1();
    } else if (length == -2) {
        if (!fetch(client_, available, 2)) return false;
        length = in.g2();
    }
    if (!fetch(client_, available, length)) return false;
    opcode4 = opcode3;
    opcode3 = opcode2;
    opcode2 = opcode;
    client_.login.ticksSinceLastPacket = 0;
    const ServerPacket* const packet = ServerPackets::find(opcode);
    if (packet == nullptr) {
        reportError("T1 - " + describePacket(client_));
        client_.login.processLogout();
        return true;
    }
    packet->read(client_, in, length);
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
        const PathingEntity::Step& at = client_.players.self->steps[0];
        reportError(error);
        reportError("T2 - " + describePacket(client_) + "," + std::to_string(client_.camera.originX + at.x) + "," + std::to_string(client_.camera.originY + at.y) + " - " + describeBytes(client_), error);
        client_.login.processLogout();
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
        client_.login.processLogout();
    } else {
        previousSocket = std::move(socket);
        client_.setState(Client::RECONNECTING);
    }
}

} // namespace rt4
