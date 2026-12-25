#include "audio/AreaSound.h"

#include "audio/MixerPcmStream.h"
#include "audio/PcmStream.h"
#include "audio/SoundPcmStream.h"
#include "client/client.h"
#include "config/LocType.h"
#include "config/NpcType.h"
#include "core/Node.h"
#include "world/Npc.h"
#include "world/Player.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

AreaSound::AreaSound() = default;
AreaSound::~AreaSound() = default;

void AreaSound::update() {
    int prevSound = this->sound;
    if (this->locType != nullptr) {
        Ref<LocType> locType = this->locType->getMultiLoc();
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
            Ref<NpcType> npcType = npc->type;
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
