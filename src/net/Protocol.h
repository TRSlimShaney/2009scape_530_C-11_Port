#ifndef RT4_PROTOCOL_H
#define RT4_PROTOCOL_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class BufferedSocket;
class Component;
class ComponentPointer;
class Npc;
class Packet;
class Player;
class PrivilegedRequest;

class Protocol {
public:
    static Ref<Packet> inboundBuffer;
    static Ref<Packet> outboundBuffer;
    static Ref<BufferedSocket> socket;
    static Ref<PrivilegedRequest> socketRequest;
    static int verifyId;
    static int opcode;
    static int length;
    static int mouseIdleSamples;
    static bool verifyIdChanged;
    static int opcode4;
    static int opcode3;
    static int opcode2;
    static Ref<Component> tooltipComponent;
    static int tooltipTimer;
    static bool cameraPositionChanged;
    static int logoutOnDisconnectTimer;
    static Ref<BufferedSocket> previousSocket;
    static int sceneDelta;
    static int cameraSendCooldown;
    static int viewportWalkState;
    static bool prevFocus;
    static Ref<PrivilegedRequest> openUrlRequest;
    static bool newTab;
    static int ticksSinceWrite;

    static bool readPacketInternal();
    static bool readPacket();
    static void loop();
    static void setVerifyId(int id);  // tells the server that it has done what came with this number
    static void transmitVerifyId();
    static void handleConnectionLost();
    static void processDefaultAction();

    static void clinit();
};

} // namespace rt4

#endif
