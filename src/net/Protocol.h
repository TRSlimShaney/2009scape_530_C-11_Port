#ifndef RT4_PROTOCOL_H
#define RT4_PROTOCOL_H

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Buffer;
class Component;
class ComponentPointer;
class Connection;
class Npc;
class Packet;
class Player;

class Protocol {
public:
    static Ref<Packet> inboundBuffer;
    static Ref<Packet> outboundBuffer;
    static Ref<Connection> socket;  // null if there is none
    static int verifyId;
    static int opcode;
    static int length;
    static bool verifyIdChanged;
    static int opcode4;
    static int opcode3;
    static int opcode2;
    static int logoutTimer;  // cycles in which a lost connection means that the player has left
    static Ref<Connection> previousSocket;
    static int ticksSinceWrite;

    static bool isOpen();               // or still opening; throws if that failed
    static int ask(const Packet& out);  // the first byte of the answer
    static void close();
    static void reset();

    static bool readPacketInternal();
    static bool readPacket();
    static void setVerifyId(int id);  // tells the server that it has done what came with this number
    static void handleConnectionLost();
    static void flush();  // sends what is in outboundBuffer, once a cycle

    static void clinit();
};

} // namespace rt4

#endif
