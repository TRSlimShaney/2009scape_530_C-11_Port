#ifndef RT4_PROTOCOL_H
#define RT4_PROTOCOL_H

#include "core/Object.h"
#include "core/Owned.h"
#include "core/Packet.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Buffer;
class Component;
class Connection;
class Npc;
class Player;

class Protocol {
    Client& client_;


public:
    explicit Protocol(Client& client);

    Packet inboundBuffer = Packet(65536);
    Packet outboundBuffer = Packet(5000);
    Owned<Connection> socket;  // null if there is none
    int verifyId = 0;
    int opcode = 0;
    int length = 0;
    bool verifyIdChanged = false;
    int opcode4 = 0;
    int opcode3 = 0;
    int opcode2 = 0;
    int logoutTimer = 0;  // cycles in which a lost connection means that the player has left
    Owned<Connection> previousSocket;
    int ticksSinceWrite = 0;

    bool isOpen();               // or still opening; throws if that failed
    int ask(const Packet& out);  // the first byte of the answer
    void close();
    void reset();

    bool readPacketInternal();
    bool readPacket();
    void setVerifyId(int id);  // tells the server that it has done what came with this number
    void handleConnectionLost();
    void flush();  // sends what is in outboundBuffer, once a cycle

};

} // namespace rt4

#endif
