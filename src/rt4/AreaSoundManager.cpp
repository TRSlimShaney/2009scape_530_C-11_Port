#include "rt4/AreaSoundManager.h"

#include "rt4/AreaSound.h"
#include "rt4/BasType.h"
#include "rt4/HashTable.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/MixerPcmStream.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcType.h"
#include "rt4/PathingEntity.h"
#include "rt4/PcmResampler.h"
#include "rt4/PcmSound.h"
#include "rt4/PcmStream.h"
#include "rt4/Player.h"
#include "rt4/Preferences.h"
#include "rt4/SoundPcmStream.h"
#include "rt4/SynthSound.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<HashTable> AreaSoundManager::playerSounds;
jvm::Ref<LinkedList> AreaSoundManager::locSounds;
jvm::Ref<LinkedList> AreaSoundManager::npcSounds;

AreaSoundManager::AreaSoundManager() {
}

AreaSoundManager::~AreaSoundManager() {
}

void AreaSoundManager::remove(jvm::Ref<Player> player) {
    jvm::Ref<AreaSound> areaSound = jvm::jcast<AreaSound>(playerSounds->get(player->username->encode37()));
    if (areaSound == nullptr) {
        return;
    }
    if (areaSound->primaryStream != nullptr) {
        client::soundStream->removeSubStream(areaSound->primaryStream);
        areaSound->primaryStream = nullptr;
    }
    areaSound->unlink();
}

void AreaSoundManager::add(int y, jvm::Ref<LocType> loc, int rotation, jvm::Ref<Npc> npc, int x, int level, jvm::Ref<Player> player) {
    jvm::Ref<AreaSound> sound = jvm::jnew<AreaSound>();
    sound->minYFine = y * 128;
    sound->minXFine = x * 128;
    sound->level = level;
    if (loc != nullptr) {
        sound->sounds = loc->bgsounds;
        sound->radius = loc->bgsoundrange * 128;
        sound->maxInterval = loc->bgsoundmax;
        sound->locType = loc;
        sound->sound = loc->bgsound;
        sound->minInterval = loc->bgsoundmin;
        int width = loc->width;
        int length = loc->length;
        if ((rotation == 1) || (rotation == 3)) {
            width = loc->length;
            length = loc->width;
        }
        sound->maxYFine = (length + y) * 128;
        sound->maxXFine = (x + width) * 128;
        if (loc->multiLocs != nullptr) {
            sound->multiLocOrNpc = true;
            sound->update();
        }
        if (sound->sounds != nullptr) {
            sound->remainingLoops = sound->minInterval + jvm::d2i((jvm::mathRandom() * (double)(sound->maxInterval - sound->minInterval)));
        }
        locSounds->addTail(sound);
    } else if (npc != nullptr) {
        sound->npc = npc;
        jvm::Ref<NpcType> npcType = npc->type;
        if (npcType->multiNpcs != nullptr) {
            sound->multiLocOrNpc = true;
            npcType = npcType->getMultiNpc();
        }
        if (npcType != nullptr) {
            sound->maxYFine = (npcType->size + y) * 128;
            sound->maxXFine = (npcType->size + x) * 128;
            sound->sound = Npc::getSound(npc);
            sound->radius = npcType->soundRadius * 128;
        }
        npcSounds->addTail(sound);
    } else if (player != nullptr) {
        sound->player = player;
        sound->maxXFine = (player->getSize() + x) * 128;
        sound->maxYFine = (player->getSize() + y) * 128;
        sound->sound = Player::getSound(player);
        sound->radius = player->soundRadius * 128;
        playerSounds->put(sound, player->username->encode37());
    }
}

void AreaSoundManager::remove(jvm::Ref<Npc> npc) {
    for (jvm::Ref<AreaSound> areaSound = jvm::jcast<AreaSound>(npcSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(npcSounds->next())) {
        if (npc == areaSound->npc) {
            if (areaSound->primaryStream != nullptr) {
                client::soundStream->removeSubStream(areaSound->primaryStream);
                areaSound->primaryStream = nullptr;
            }
            areaSound->unlink();
            return;
        }
    }
}

void AreaSoundManager::redraw(int loops, int x, int y, int level) {
    jvm::Ref<AreaSound> areaSound;
    for (areaSound = jvm::jcast<AreaSound>(locSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(locSounds->next())) {
        redraw(x, areaSound, level, loops, y);
    }
    int8_t movementSpeed = 0;
    jvm::Ref<BasType> basType;
    int sound = 0;
    for (areaSound = jvm::jcast<AreaSound>(npcSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(npcSounds->next())) {
        movementSpeed = (int8_t)1;
        basType = areaSound->npc->getBasType();
        if (basType->idleAnimationId == areaSound->npc->movementSeqId) {
            movementSpeed = (int8_t)0;
        } else if ((basType->runAnimationId == areaSound->npc->movementSeqId) || (basType->runFullTurnAnimationId == areaSound->npc->movementSeqId) || (basType->runCWTurnAnimationId == areaSound->npc->movementSeqId) || (basType->runCCWTurnAnimationId == areaSound->npc->movementSeqId)) {
            movementSpeed = (int8_t)2;
        } else if ((basType->slowWalkAnimationId == areaSound->npc->movementSeqId) || (basType->slowWalkFullTurnAnimationId == areaSound->npc->movementSeqId) || (areaSound->npc->movementSeqId == basType->slowWalkCWTurnAnimationId) || (basType->slowWalkCCWTurnAnimationId == areaSound->npc->movementSeqId)) {
            movementSpeed = (int8_t)3;
        }
        if (areaSound->movementSpeed != movementSpeed) {
            sound = Npc::getSound(areaSound->npc);
            if (sound != areaSound->sound) {
                if (areaSound->primaryStream != nullptr) {
                    client::soundStream->removeSubStream(areaSound->primaryStream);
                    areaSound->primaryStream = nullptr;
                }
                areaSound->sound = sound;
            }
            areaSound->movementSpeed = (int)movementSpeed;
        }
        areaSound->minXFine = areaSound->npc->xFine;
        areaSound->maxXFine = areaSound->npc->xFine + areaSound->npc->getSize() * 64;
        areaSound->minYFine = areaSound->npc->yFine;
        areaSound->maxYFine = areaSound->npc->yFine + areaSound->npc->getSize() * 64;
        redraw(x, areaSound, level, loops, y);
    }
    for (areaSound = jvm::jcast<AreaSound>(playerSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(playerSounds->next())) {
        movementSpeed = (int8_t)1;
        basType = areaSound->player->getBasType();
        if (areaSound->player->movementSeqId == basType->idleAnimationId) {
            movementSpeed = (int8_t)0;
        } else if ((areaSound->player->movementSeqId == basType->runAnimationId) || (areaSound->player->movementSeqId == basType->runFullTurnAnimationId) || (areaSound->player->movementSeqId == basType->runCWTurnAnimationId) || (basType->runCCWTurnAnimationId == areaSound->player->movementSeqId)) {
            movementSpeed = (int8_t)2;
        } else if ((basType->slowWalkAnimationId == areaSound->player->movementSeqId) || (areaSound->player->movementSeqId == basType->slowWalkFullTurnAnimationId) || (areaSound->player->movementSeqId == basType->slowWalkCWTurnAnimationId) || (areaSound->player->movementSeqId == basType->slowWalkCCWTurnAnimationId)) {
            movementSpeed = (int8_t)3;
        }
        if (areaSound->movementSpeed != movementSpeed) {
            sound = Player::getSound(areaSound->player);
            if (areaSound->sound != sound) {
                if (areaSound->primaryStream != nullptr) {
                    client::soundStream->removeSubStream(areaSound->primaryStream);
                    areaSound->primaryStream = nullptr;
                }
                areaSound->sound = sound;
            }
            areaSound->movementSpeed = (int)movementSpeed;
        }
        areaSound->minXFine = areaSound->player->xFine;
        areaSound->maxXFine = areaSound->player->xFine + areaSound->player->getSize() * 64;
        areaSound->minYFine = areaSound->player->yFine;
        areaSound->maxYFine = areaSound->player->yFine + areaSound->player->getSize() * 64;
        redraw(x, areaSound, level, loops, y);
    }
}

void AreaSoundManager::updateMulti() {
    jvm::Ref<AreaSound> areaSound;
    for (areaSound = jvm::jcast<AreaSound>(locSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(locSounds->next())) {
        if (areaSound->multiLocOrNpc) {
            areaSound->update();
        }
    }
    for (areaSound = jvm::jcast<AreaSound>(npcSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(npcSounds->next())) {
        if (areaSound->multiLocOrNpc) {
            areaSound->update();
        }
    }
}

void AreaSoundManager::remove(int x, jvm::Ref<LocType> locType, int y, int level) {
    for (jvm::Ref<AreaSound> areaSound = jvm::jcast<AreaSound>(locSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(locSounds->next())) {
        if (level == areaSound->level && areaSound->minXFine == x * 128 && areaSound->minYFine == y * 128 && locType->id == areaSound->locType->id) {
            if (areaSound->primaryStream != nullptr) {
                client::soundStream->removeSubStream(areaSound->primaryStream);
                areaSound->primaryStream = nullptr;
            }
            if (areaSound->secondaryStream != nullptr) {
                client::soundStream->removeSubStream(areaSound->secondaryStream);
                areaSound->secondaryStream = nullptr;
            }
            areaSound->unlink();
            return;
        }
    }
}

void AreaSoundManager::clear(bool pathingEntities) {
    jvm::Ref<AreaSound> areaSound;
    for (areaSound = jvm::jcast<AreaSound>(locSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(locSounds->next())) {
        if (areaSound->primaryStream != nullptr) {
            client::soundStream->removeSubStream(areaSound->primaryStream);
            areaSound->primaryStream = nullptr;
        }
        if (areaSound->secondaryStream != nullptr) {
            client::soundStream->removeSubStream(areaSound->secondaryStream);
            areaSound->secondaryStream = nullptr;
        }
        areaSound->unlink();
    }
    if (!pathingEntities) {
        return;
    }
    for (areaSound = jvm::jcast<AreaSound>(npcSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(npcSounds->next())) {
        if (areaSound->primaryStream != nullptr) {
            client::soundStream->removeSubStream(areaSound->primaryStream);
            areaSound->primaryStream = nullptr;
        }
        areaSound->unlink();
    }
    for (areaSound = jvm::jcast<AreaSound>(playerSounds->head()); areaSound != nullptr; areaSound = jvm::jcast<AreaSound>(playerSounds->next())) {
        if (areaSound->primaryStream != nullptr) {
            client::soundStream->removeSubStream(areaSound->primaryStream);
            areaSound->primaryStream = nullptr;
        }
        areaSound->unlink();
    }
}

void AreaSoundManager::redraw(int x, jvm::Ref<AreaSound> areaSound, int level, int loops, int y) {
    if (areaSound->sound == -1 && areaSound->sounds == nullptr) {
        return;
    }
    int distance = 0;
    if (areaSound->maxXFine < x) {
        distance = x - areaSound->maxXFine;
    } else if (areaSound->minXFine > x) {
        distance = areaSound->minXFine - x;
    }
    if (areaSound->maxYFine < y) {
        distance += y - areaSound->maxYFine;
    } else if (y < areaSound->minYFine) {
        distance += areaSound->minYFine - y;
    }
    if ((areaSound->radius == 0) || (areaSound->radius < distance - 64) || (Preferences::ambientSoundsVolume == 0) || (level != areaSound->level)) {
        if (areaSound->primaryStream != nullptr) {
            client::soundStream->removeSubStream(areaSound->primaryStream);
            areaSound->primaryStream = nullptr;
        }
        if (areaSound->secondaryStream != nullptr) {
            client::soundStream->removeSubStream(areaSound->secondaryStream);
            areaSound->secondaryStream = nullptr;
        }
        return;
    }
    distance -= 64;
    if (distance < 0) {
        distance = 0;
    }
    int volume = jvm::idiv((areaSound->radius - distance) * Preferences::ambientSoundsVolume, areaSound->radius);
    if (areaSound->primaryStream != nullptr) {
        areaSound->primaryStream->setVolume(volume);
    } else if (areaSound->sound >= 0) {
        jvm::Ref<SynthSound> synthSound = SynthSound::create(client::js5Archive4, areaSound->sound, 0);
        if (synthSound != nullptr) {
            jvm::Ref<PcmSound> pcmSound = synthSound->toPcmSound()->resample(client::resampler);
            jvm::Ref<SoundPcmStream> stream = SoundPcmStream::create(pcmSound, volume);
            stream->setLoops(-1);
            client::soundStream->addSubStream(stream);
            areaSound->primaryStream = stream;
        }
    }
    if (areaSound->secondaryStream != nullptr) {
        areaSound->secondaryStream->setVolume(volume);
        if (!areaSound->secondaryStream->isLinked()) {
            areaSound->secondaryStream = nullptr;
        }
    } else if (areaSound->sounds != nullptr && (areaSound->remainingLoops -= loops) <= 0) {
        int index = jvm::d2i(((double)areaSound->sounds.length() * jvm::mathRandom()));
        jvm::Ref<SynthSound> synthSound = SynthSound::create(client::js5Archive4, areaSound->sounds[index], 0);
        if (synthSound != nullptr) {
            jvm::Ref<PcmSound> pcmSound = synthSound->toPcmSound()->resample(client::resampler);
            jvm::Ref<SoundPcmStream> stream = SoundPcmStream::create(pcmSound, volume);
            stream->setLoops(0);
            client::soundStream->addSubStream(stream);
            areaSound->remainingLoops = jvm::d2i(((double)(areaSound->maxInterval - areaSound->minInterval) * jvm::mathRandom())) + areaSound->minInterval;
            areaSound->secondaryStream = stream;
        }
    }
}

// static initializers, in Java's textual order
void AreaSoundManager::clinit() {
    playerSounds = jvm::jnew<HashTable>(16);
    locSounds = jvm::jnew<LinkedList>();
    npcSounds = jvm::jnew<LinkedList>();
}

} // namespace rt4
