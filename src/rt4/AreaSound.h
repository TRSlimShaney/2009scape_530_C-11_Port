#ifndef RT4_AREASOUND_H
#define RT4_AREASOUND_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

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
    jvm::Ref<SoundPcmStream> primaryStream;
    int level{};
    jvm::Ref<SoundPcmStream> secondaryStream;
    int remainingLoops{};
    jvm::Ref<LocType> locType;
    int maxXFine{};
    jvm::Ref<Npc> npc;
    int maxInterval{};
    int minXFine{};
    jvm::Ref<Player> player;
    int radius{};
    bool multiLocOrNpc{};
    int sound{};
    jvm::JArray<int> sounds;
    int movementSpeed = 0;

    AreaSound();
    virtual ~AreaSound();

    void update();
};

} // namespace rt4

#endif
