#ifndef RT4_PROTOCOL_H
#define RT4_PROTOCOL_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class BufferedSocket;
class Component;
class ComponentPointer;
class JagString;
class Npc;
class Packet;
class Player;
class PrivilegedRequest;

class Protocol : public jvm::JObject {
public:
    static Ref<Packet> inboundBuffer;
    static Ref<Buffer> chatBuffer;
    static Ref<Packet> outboundBuffer;
    static JArray<int> removedIds;
    static JArray<int> extendedIds;
    static JArray<int> PACKET_LENGTHS;
    static Ref<JagString> ASSIST;
    static Ref<JagString> TRADEREQ;
    static Ref<JagString> CLAN;
    static Ref<JagString> DUELFRIEND;
    static Ref<JagString> TRADE;
    static JArray<JArray<JArray<int>>> buildAreaChunks;
    static Ref<JagString> IMG0;
    static Ref<JagString> CHALREQ;
    static Ref<JagString> DUELSTAKE;
    static Ref<JagString> COOKIE_PREFIX_KEY;
    static Ref<JagString> COOKIE_HOST_KEY;
    static Ref<JagString> COOKIE_SETTINGS_PREFIX;
    static Ref<JagString> COOKIE_PATH_DOMAIN;
    static Ref<JagString> COOKIE_EXPIRE_IMMEDIATELY;
    static Ref<JagString> COOKIE_EXPIRES_PREFIX;
    static Ref<JagString> COOKIE_SET_JS;
    static Ref<JagString> COOKIE_SUFFIX;
    static Ref<JagString> COOKIE_MAX_AGE_PREFIX;
    static JArray<int> cameraShakePhase;
    static Ref<JagString> ASSISTREQ;
    static Ref<JagString> CLAN_REQUEST_SUFFIX;
    static Ref<JagString> ALLY_REQUEST_SUFFIX;
    static Ref<JagString> IMG1;
    static Ref<BufferedSocket> socket;
    static Ref<PrivilegedRequest> socketRequest;
    static int verifyId;
    static int opcode;
    static int length;
    static int extendedCount;
    static int removedCount;
    static int mouseIdleSamples;
    static bool verifyIdChanged;
    static int opcode4;
    static int opcode3;
    static int opcode2;
    static int cameraYOffsetDelta;
    static Ref<Component> tooltipComponent;
    static int cameraJitterTimer;
    static int tooltipTimer;
    static bool cameraPositionChanged;
    static int logoutOnDisconnectTimer;
    static Ref<BufferedSocket> previousSocket;
    static int sceneDelta;
    static int cameraSendCooldown;
    static int viewportWalkState;
    static bool prevFocus;
    static int yawDriftDelta;
    static Ref<PrivilegedRequest> openUrlRequest;
    static bool newTab;
    static int ticksSinceWrite;

    Protocol();
    virtual ~Protocol();

    static void readZonePacket();
    static void readRebuildPacket(bool dynamic);
    static void readExtendedPlayerInfo(int flags, int id, Ref<Player> player);
    static void readPlayerInfoPacket();
    static void readSelfPlayerInfo();
    static void readPlayerInfo();
    static void readNewPlayerInfo();
    static void readExtendedPlayerInfo();
    static bool readPacketInternal();
    static bool readPacket();
    static void loop();
    static void npcCombat();
    static void readNpcPacket();
    static void clearAreaNPCs();
    static void loadAreaNPCs();
    static bool setVerifyId(int id);
    static void transmitVerifyId();
    static void writeRandom(Ref<Buffer> buffer);
    static void handleConnectionLost();
    static Ref<JagString> formatChatMessage(Ref<Buffer> buffer);
    static Ref<JagString> decodeHuffmanMessage(Ref<Buffer> buffer);
    static void updateNpcSlotAnimations(JArray<int> seqIds, Ref<Npc> npc, JArray<int> delays, JArray<int> masks);
    static void animateNpc(int delay, int animationId, Ref<Npc> npc);
    static void saveSettingsCookie(Ref<JagString> value);
    static void spawnGroundObject(int tileX, int tileY);
    static Ref<ComponentPointer> openTopLevelInterface(int interfaceId, int parentComponentId, int type);
    static void processDefaultAction();

    static void clinit();
};

} // namespace rt4

#endif
