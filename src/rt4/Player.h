#ifndef RT4_PLAYER_H
#define RT4_PLAYER_H

#include "jvm/jvm.h"
#include "rt4/PathingEntity.h"

namespace rt4 {

class Buffer;
class JagString;
class Model;
class ParticleSystem;
class PlayerAppearance;
class PrivilegedRequest;

class Player : public PathingEntity {
public:
    static jvm::JArray<jvm::Ref<JagString> > options;
    static jvm::JArray<int> cursors;
    static jvm::JArray<bool> secondaryOptions;
    static jvm::Ref<JagString> password;
    static jvm::Ref<JagString> usernameInput;
    static int inTutorialIsland;
    static int plane;
    static int runEnergy;
    static int weight;
    static int worldId;
    static int rebootTimer;
    static int64_t name37;
    static jvm::Ref<PrivilegedRequest> lastLogAddress;
    static int glPaddingCount;
    static jvm::JArray<jvm::JArray<int8_t> > glPaddingBuffers;
    jvm::Ref<PlayerAppearance> appearance;
    jvm::Ref<JagString> username;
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
    static void animate(int delay, int seqId, jvm::Ref<Player> player);
    static void applySlotAnimations(jvm::JArray<int> delays, jvm::JArray<int> seqIds, jvm::Ref<Player> player, jvm::JArray<int> masks);
    static int getSound(jvm::Ref<Player> player);
    static void setTutorialIsland();
    static void updateAreaSound(jvm::Ref<Player> player);
    static void invalidateGlModels();
    static void renderCross(int unused0, int unused1, int unused2, int unused3);
    virtual int getSize() override;
    virtual int getBasId() override;
    void decodeAppearance(jvm::Ref<Buffer> buf);
    virtual void render(int yaw, int sinYaw, int cosYaw, int sinPitch, int cosPitch, int cameraX, int cameraY, int cameraZ, int64_t key, int brightness, jvm::Ref<ParticleSystem> particles) override;
    void renderHintArrow(jvm::Ref<ParticleSystem> particles, int dy, jvm::Ref<Model> bodyModel, int dx, int cameraX, int brightness, int yaw, int cameraZ, int cosPitch, int sinPitch, int sinYaw, int modelId, int cosYaw, int cameraY);
    virtual bool isVisible() override;
    jvm::Ref<JagString> getName();
    virtual void updateModel(int yaw, int sinYaw, int cosYaw, int sinPitch, int cosPitch) override;
    void teleport(int tileX, bool teleporting, int tileY);
    void finalize();
    virtual int getMinY() override;

    static void clinit();
};

} // namespace rt4

#endif
