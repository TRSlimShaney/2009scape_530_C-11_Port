#ifndef RT4_PLAYER_H
#define RT4_PLAYER_H

#include <cstdint>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "core/Text.h"
#include "world/PathingEntity.h"

namespace rt4 {

class Buffer;
class PlayerAppearance;
class HostName;

class Player : public PathingEntity {
public:
    // What to do with other players, as the server told
    static UniqueArray<Text> options;
    static UniqueArray<int> cursors;
    static UniqueArray<bool> secondaryOptions;
    // Of the user
    static Text password;
    static Text usernameInput;
    static int inTutorialIsland;
    static int plane;
    static int runEnergy;
    static int weight;
    static int worldId;
    static int rebootTimer;
    static int64_t name37;
    static Ref<HostName> lastLogin;  // from which computer

    Owned<PlayerAppearance> appearance;  // null until it is known
    Text username;
    int prayerHeadIcon = -1, skullHeadIcon = -1;
    int titleIndex = 0;
    int team = 0;
    int combatLevel = 0, combatLevelWithSummoning = 0;
    int combatRange = -1;
    int skill = 0;
    int idleSound = -1, crawlSound = -1, walkSound = -1, runSound = -1;
    int soundRadius = 0;
    bool lowDetail = false;  // stands still, in a crowd

    Player();
    ~Player() override;

    static void setTutorialIsland();

    void decodeAppearance(Buffer& buffer);
    Text getName() const;   // with the title
    int getSound() const;  // for the way they move, or -1

    int getSize() const override;
    int getBasId() const override { return basTypeId; }
    bool isVisible() const override { return appearance != nullptr; }
    void render(int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) override;

private:
    Ref<Model> getAttachedModel();
};

} // namespace rt4

#endif
