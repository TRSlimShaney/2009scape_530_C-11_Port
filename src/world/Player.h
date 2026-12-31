#ifndef RT4_PLAYER_H
#define RT4_PLAYER_H

#include <cstdint>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "core/Text.h"
#include "world/PathingEntity.h"

namespace rt4 {

class Client;
class Buffer;
class PlayerAppearance;
class HostName;

class Player : public PathingEntity {
public:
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
    bool isKnown = false;    // has to do with the user (PlayerLimit)
    bool isHidden = false;   // behind others or things, and not drawn (PlayerSight)
    bool isFar = false;     // nor this: from the camera, on a console, so that a simpler model is enough
    int framesHidden = 0;
    bool isLeftOut = false, isUnder = false;  // not drawn: for lack of memory, or because another is at the same place (PlayerLimit)

    Player();
    ~Player() override;

    void decodeAppearance(Client& client, Buffer& buffer);
    Text getName(Client& client) const;   // with the title
    int getSound(Client& client) const;  // for the way they move, or -1

    int getSize(Client& client) const override;
    int getBasId(Client& client) const override { return basTypeId; }
    bool isVisible() const override { return appearance != nullptr; }
    void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) override;

private:
    Ref<Model> getAttachedModel(Client& client);
};

} // namespace rt4

#endif
