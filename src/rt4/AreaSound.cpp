#include "rt4/AreaSound.h"

#include "rt4/LocType.h"
#include "rt4/MixerPcmStream.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcType.h"
#include "rt4/PcmStream.h"
#include "rt4/Player.h"
#include "rt4/SoundPcmStream.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

AreaSound::AreaSound() {
}

AreaSound::~AreaSound() {
}

void AreaSound::update() {
    int prevSound = this->sound;
    if (this->locType != nullptr) {
        jvm::Ref<LocType> locType = this->locType->getMultiLoc();
        if (locType == nullptr) {
            this->sound = -1;
            sounds = nullptr;
            maxInterval = 0;
            radius = 0;
            minInterval = 0;
        } else {
            maxInterval = locType->bgsoundmax;
            this->sound = locType->bgsound;
            minInterval = locType->bgsoundmin;
            radius = locType->bgsoundrange * 128;
            sounds = locType->bgsounds;
        }
    } else if (npc != nullptr) {
        int sound = Npc::getSound(npc);
        if (prevSound != sound) {
            jvm::Ref<NpcType> npcType = npc->type;
            this->sound = sound;
            if (npcType->multiNpcs != nullptr) {
                npcType = npcType->getMultiNpc();
            }
            if (npcType == nullptr) {
                radius = 0;
            } else {
                radius = npcType->soundRadius * 128;
            }
        }
    } else if (player != nullptr) {
        this->sound = Player::getSound(player);
        radius = player->soundRadius * 128;
    }
    if (this->sound != prevSound && primaryStream != nullptr) {
        client::soundStream->removeSubStream(primaryStream);
        primaryStream = nullptr;
    }
}

} // namespace rt4
