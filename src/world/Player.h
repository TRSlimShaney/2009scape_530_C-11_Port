#ifndef RT4_PLAYER_H
#define RT4_PLAYER_H

#include "jvm/jvm.h"
#include "world/PathingEntity.h"

namespace rt4 {

class Buffer;
class JagString;
class Model;
class ParticleSystem;
class PlayerAppearance;
class PrivilegedRequest;

class Player : public PathingEntity {
public:
    static JArray<Ref<JagString>> options;
    static JArray<int> cursors;
    static JArray<bool> secondaryOptions;
    static Ref<JagString> password;
    static Ref<JagString> usernameInput;
    static int inTutorialIsland;
    static int plane;
    static int runEnergy;
    static int weight;
    static int worldId;
    static int rebootTimer;
    static int64_t name37;
    static Ref<PrivilegedRequest> lastLogAddress;
    static int glPaddingCount;
    static JArray<JArray<int8_t>> glPaddingBuffers;
    Ref<PlayerAppearance> appearance;
    Ref<JagString> username;
    int prayerHeadIcon = -1;
    int titleIndex = 0;
    int team = 0;
    int combatLevel = 0;
    int combatLevelWithSummoning = 0;
    int walkSound = -1;
    int idleSound = -1;
    int soundRadius = 0;
    int crawlSound = -1;
    int combatRange = -1;
    bool lowDetail = false;
    int skill = 0;
    int skullHeadIcon = -1;
    int runSound = -1;

    Player();
    virtual ~Player();

    using PathingEntity::teleport;
    static void animate(int delay, int seqId, Ref<Player> player);
    static void applySlotAnimations(JArray<int> delays, JArray<int> seqIds, Ref<Player> player, JArray<int> masks);
    static int getSound(Ref<Player> player);
    static void setTutorialIsland();
    static void updateAreaSound(Ref<Player> player);
    static void invalidateGlModels();
    static void renderCross(int unused0, int unused1, int unused2, int unused3);
    virtual int getSize() override;
    virtual int getBasId() override;
    void decodeAppearance(Ref<Buffer> buf);
    virtual void render(int yaw, int sinYaw, int cosYaw, int sinPitch, int cosPitch, int cameraX, int cameraY, int cameraZ, int64_t key, int brightness, Ref<ParticleSystem> particles) override;
    void renderHintArrow(Ref<ParticleSystem> particles, int dy, Ref<Model> bodyModel, int dx, int cameraX, int brightness, int yaw, int cameraZ, int cosPitch, int sinPitch, int sinYaw, int modelId, int cosYaw, int cameraY);
    virtual bool isVisible() override;
    Ref<JagString> getName();
    virtual void updateModel(int yaw, int sinYaw, int cosYaw, int sinPitch, int cosPitch) override;
    void teleport(int tileX, bool teleporting, int tileY);
    void finalize();
    virtual int getMinY() override;

    static void clinit();
};

} // namespace rt4

#endif
