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
    static jvm::Ref<Packet> inboundBuffer;
    static jvm::Ref<Buffer> chatBuffer;
    static jvm::Ref<Packet> outboundBuffer;
    static jvm::JArray<int> removedIds;
    static jvm::JArray<int> extendedIds;
    static jvm::JArray<int> PACKET_LENGTHS;
    static jvm::Ref<JagString> ASSIST;
    static jvm::Ref<JagString> TRADEREQ;
    static jvm::Ref<JagString> CLAN;
    static jvm::Ref<JagString> DUELFRIEND;
    static jvm::Ref<JagString> TRADE;
    static jvm::JArray<jvm::JArray<jvm::JArray<int> > > buildAreaChunks;
    static jvm::Ref<JagString> IMG0;
    static jvm::Ref<JagString> CHALREQ;
    static jvm::Ref<JagString> DUELSTAKE;
    static jvm::Ref<JagString> COOKIE_PREFIX_KEY;
    static jvm::Ref<JagString> COOKIE_HOST_KEY;
    static jvm::Ref<JagString> COOKIE_SETTINGS_PREFIX;
    static jvm::Ref<JagString> COOKIE_PATH_DOMAIN;
    static jvm::Ref<JagString> COOKIE_EXPIRE_IMMEDIATELY;
    static jvm::Ref<JagString> COOKIE_EXPIRES_PREFIX;
    static jvm::Ref<JagString> COOKIE_SET_JS;
    static jvm::Ref<JagString> COOKIE_SUFFIX;
    static jvm::Ref<JagString> COOKIE_MAX_AGE_PREFIX;
    static jvm::JArray<int> cameraShakePhase;
    static jvm::Ref<JagString> ASSISTREQ;
    static jvm::Ref<JagString> CLAN_REQUEST_SUFFIX;
    static jvm::Ref<JagString> ALLY_REQUEST_SUFFIX;
    static jvm::Ref<JagString> IMG1;
    static jvm::Ref<BufferedSocket> socket;
    static jvm::Ref<PrivilegedRequest> socketRequest;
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
    static jvm::Ref<Component> tooltipComponent;
    static int cameraJitterTimer;
    static int tooltipTimer;
    static bool cameraPositionChanged;
    static int logoutOnDisconnectTimer;
    static jvm::Ref<BufferedSocket> previousSocket;
    static int sceneDelta;
    static int cameraSendCooldown;
    static int viewportWalkState;
    static bool prevFocus;
    static int yawDriftDelta;
    static jvm::Ref<PrivilegedRequest> openUrlRequest;
    static bool newTab;
    static int ticksSinceWrite;

    Protocol();
    virtual ~Protocol();

    static void readZonePacket();
    static void readRebuildPacket(bool dynamic);
    static void readExtendedPlayerInfo(int flags, int id, jvm::Ref<Player> player);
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
    static void writeRandom(jvm::Ref<Buffer> buffer);
    static void handleConnectionLost();
    static jvm::Ref<JagString> formatChatMessage(jvm::Ref<Buffer> buffer);
    static jvm::Ref<JagString> decodeHuffmanMessage(jvm::Ref<Buffer> buffer);
    static void updateNpcSlotAnimations(jvm::JArray<int> seqIds, jvm::Ref<Npc> npc, jvm::JArray<int> delays, jvm::JArray<int> masks);
    static void animateNpc(int delay, int animationId, jvm::Ref<Npc> npc);
    static void saveSettingsCookie(jvm::Ref<JagString> value);
    static void spawnGroundObject(int tileX, int tileY);
    static jvm::Ref<ComponentPointer> openTopLevelInterface(int interfaceId, int parentComponentId, int type);
    static void processDefaultAction();

    static void clinit();
};

} // namespace rt4

#endif
