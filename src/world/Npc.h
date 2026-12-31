#ifndef RT4_NPC_H
#define RT4_NPC_H

#include <cstdint>

#include "core/Object.h"
#include "world/PathingEntity.h"

namespace rt4 {

class Client;
class NpcType;

class Npc : public PathingEntity {
public:
    Ref<NpcType> type;  // null once it's gone
    bool isLeftOut = false;  // not drawn for lack of memory (NpcLimit)
    bool isKnown = false;    // has to do with the user

    Npc();
    ~Npc() override;

    void setType(const Ref<NpcType>& newType);  // with all that comes from it
    int getSound(Client& client) const;                       // for the way it moves, or -1

    int getBasId(Client& client) const override;
    bool isVisible() const override { return type != nullptr; }
    void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) override;

protected:
    bool turnsAsItWalks() const override;
};

} // namespace rt4

#endif
