#ifndef RT4_AREASOUND_H
#define RT4_AREASOUND_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class LocType;
class Npc;
class Player;
class SoundPcmStream;

class AreaSound : public Node {
public:
    int maxYFine{};
    int minYFine{};
    int minInterval{};
    Ref<SoundPcmStream> primaryStream;
    int level{};
    Ref<SoundPcmStream> secondaryStream;
    int remainingLoops{};
    Ref<LocType> locType;
    int maxXFine{};
    Ref<Npc> npc;
    int maxInterval{};
    int minXFine{};
    Ref<Player> player;
    int radius{};
    bool multiLocOrNpc{};
    int sound{};
    JArray<int> sounds;
    int movementSpeed = 0;

    AreaSound();
    virtual ~AreaSound();

    void update();
};

} // namespace rt4

#endif
