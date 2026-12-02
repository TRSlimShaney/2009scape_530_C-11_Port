// rt4/AreaSound.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- AreaSound -------------------------------------------------------------

AreaSound::AreaSound() {
}

AreaSound::~AreaSound() {
}

// client!fl.c (I)V
void AreaSound::update() {
    jint prevSound = this->sound;
    if (this->locType != nullptr) {
        jvm::Ref<LocType> locType = this->locType->getMultiLoc();
        if (locType == nullptr) {
            this->sound = -1;
            this->sounds = nullptr;
            this->maxInterval = 0;
            this->radius = 0;
            this->minInterval = 0;
        } else {
            this->maxInterval = locType->bgsoundmax;
            this->sound = locType->bgsound;
            this->minInterval = locType->bgsoundmin;
            this->radius = locType->bgsoundrange * 128;
            this->sounds = locType->bgsounds;
        }
    } else if (this->npc != nullptr) {
        jint sound = Npc::getSound(this->npc);
        if (prevSound != sound) {
            jvm::Ref<NpcType> npcType = this->npc->type;
            this->sound = sound;
            if (npcType->multiNpcs != nullptr) {
                npcType = npcType->getMultiNpc();
            }
            if (npcType == nullptr) {
                this->radius = 0;
            } else {
                this->radius = npcType->soundRadius * 128;
            }
        }
    } else if (this->player != nullptr) {
        this->sound = Player::getSound(this->player);
        this->radius = this->player->soundRadius * 128;
    }
    if (this->sound != prevSound && this->primaryStream != nullptr) {
        client::soundStream->removeSubStream(this->primaryStream);
        this->primaryStream = nullptr;
    }
}


} // namespace rt4
