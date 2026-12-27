#include "world/User.h"

#include "client/Client.h"
#include "net/HostName.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

User::User(Client& client) : client_(client), defaultAppearance(makeOwned<PlayerAppearance>()) {}
User::~User() = default;

void User::setTutorialIsland() {
    const int x = client_.camera.originX + (client_.players.self->xFine >> 7), y = client_.camera.originY + (client_.players.self->yFine >> 7);
    const auto isIn = [&](int fromX, int toX, int fromY, int toY) { return x >= fromX && x <= toX && y >= fromY && y <= toY; };
    inTutorialIsland = (isIn(3053, 3156, 3056, 3136) && !isIn(3139, 3199, 3008, 3062)) || isIn(3072, 3118, 9492, 9535) ? 1 : 0;
}

} // namespace rt4
