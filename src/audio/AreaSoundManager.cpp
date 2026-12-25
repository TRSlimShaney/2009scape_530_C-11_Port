#include "audio/AreaSoundManager.h"

#include <algorithm>
#include <list>

#include "audio/MixerPcmStream.h"
#include "audio/SoundPcmStream.h"
#include "audio/SynthSound.h"
#include "cache/Js5.h"
#include "client/client.h"
#include "config/BasType.h"
#include "config/LocType.h"
#include "config/NpcType.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Random.h"
#include "world/Npc.h"
#include "world/PathingEntity.h"
#include "world/Player.h"

namespace rt4 {

namespace {

// Removes a stream from what is heard.
void stop(Ref<SoundPcmStream>& stream) {
    if (stream != nullptr) client::soundStream->removeSubStream(stream);
    stream = nullptr;
}

struct AreaSound {
    // Where it comes from
    int level = 0;
    int minX = 0, minY = 0, maxX = 0, maxY = 0;  // fine
    int radius = 0;                              // fine

    int sound = 0;  // the one that is always heard; -1: none
    Ref<SoundPcmStream> stream;

    // Locs also have some that are heard from time to time, one of them at a time.
    Array<int> extraSounds;
    int minInterval = 0, maxInterval = 0;  // cycles
    int cyclesToExtra = 0;
    Ref<SoundPcmStream> extraStream;

    void stopAll() {
        stop(stream);
        stop(extraStream);
    }
    void setSound(int id) {
        if (id == sound) return;
        sound = id;
        stop(stream);
    }
    int nextInterval() const { return minInterval + truncToInt((double)(maxInterval - minInterval) * randomDouble()); }
    void hear(int cycles, int xFine, int yFine, int atLevel);
};

struct LocSound : AreaSound {
    Ref<LocType> loc;
    bool isMulti = false;

    // How it looks at the moment
    void useType(const Ref<LocType>& type) {
        setSound(type == nullptr ? -1 : type->bgsound);
        extraSounds = type == nullptr ? nullptr : type->bgsounds;
        radius = type == nullptr ? 0 : type->bgsoundrange * 128;
        minInterval = type == nullptr ? 0 : type->bgsoundmin;
        maxInterval = type == nullptr ? 0 : type->bgsoundmax;
    }
};

template <typename Entity>
struct EntitySound : AreaSound {
    Ref<Entity> entity;
    int gait = 0;  // as in gaitOf
};

struct NpcSound : EntitySound<Npc> {
    bool isMulti = false;
};

typedef EntitySound<Player> PlayerSound;

std::list<LocSound> locSounds;
std::list<NpcSound> npcSounds;
std::list<PlayerSound> playerSounds;

Ref<SoundPcmStream> play(int id, int volume, int loops) {
    const Ref<SynthSound> sound = SynthSound::create(client::js5Archive4, id, 0);
    if (sound == nullptr) return nullptr;
    const Ref<SoundPcmStream> stream = SoundPcmStream::create(sound->toPcmSound(), volume);
    if (stream == nullptr) return nullptr;
    stream->setLoops(loops);
    client::soundStream->addSubStream(stream);
    return stream;
}

void AreaSound::hear(int cycles, int xFine, int yFine, int atLevel) {
    if (sound == -1 && extraSounds == nullptr) return;
    int distance = std::max(0, std::max(xFine - maxX, minX - xFine)) + std::max(0, std::max(yFine - maxY, minY - yFine)) - 64;
    if (radius == 0 || distance > radius || Preferences::ambientSoundsVolume == 0 || atLevel != level) {
        stopAll();
        return;
    }
    distance = std::max(distance, 0);
    const int volume = (radius - distance) * Preferences::ambientSoundsVolume / radius;
    if (stream != nullptr) stream->setVolume(volume);
    else if (sound >= 0) stream = play(sound, volume, -1);

    if (extraStream != nullptr) {
        extraStream->setVolume(volume);
        AudioLock lock;
        if (extraStream->finished) extraStream = nullptr;
    } else if (extraSounds != nullptr && (cyclesToExtra -= cycles) <= 0) {
        extraStream = play(extraSounds[truncToInt((double)extraSounds.length() * randomDouble())], volume, 0);
        if (extraStream != nullptr) cyclesToExtra = nextInterval();
    }
}

int gaitOf(PathingEntity& entity) {
    enum { STANDING, WALKING, RUNNING, SLOW };
    const Ref<BasType> bas = entity.getBasType();
    const int seq = entity.movementSeqId;
    if (seq == bas->idleAnimationId) return STANDING;
    if (seq == bas->runAnimationId || seq == bas->runFullTurnAnimationId || seq == bas->runCWTurnAnimationId || seq == bas->runCCWTurnAnimationId) return RUNNING;
    if (seq == bas->slowWalkAnimationId || seq == bas->slowWalkFullTurnAnimationId || seq == bas->slowWalkCWTurnAnimationId || seq == bas->slowWalkCCWTurnAnimationId) return SLOW;
    return WALKING;
}

// Follows the entity, and changes the sound with the way it walks.
template <typename Entity>
void follow(EntitySound<Entity>& sound) {
    Entity& entity = *sound.entity;
    const int gait = gaitOf(entity);
    if (sound.gait != gait) sound.setSound(Entity::getSound(sound.entity));
    sound.gait = gait;
    sound.minX = entity.xFine;
    sound.minY = entity.yFine;
    sound.maxX = entity.xFine + entity.getSize() * 64;
    sound.maxY = entity.yFine + entity.getSize() * 64;
}

template <typename Sound>
void erase(std::list<Sound>& sounds, typename std::list<Sound>::iterator found) {
    if (found == sounds.end()) return;
    found->stopAll();
    sounds.erase(found);
}

template <typename Sound>
void eraseAll(std::list<Sound>& sounds) {
    for (Sound& sound : sounds) sound.stopAll();
    sounds.clear();
}

std::list<PlayerSound>::iterator find(const Ref<Player>& player) {
    return std::find_if(playerSounds.begin(), playerSounds.end(), [&](const PlayerSound& sound) { return sound.entity->username == player->username; });
}

} // namespace

void AreaSoundManager::add(const Ref<LocType>& loc, int rotation, int level, int x, int y) {
    locSounds.emplace_back();
    LocSound& sound = locSounds.back();
    const bool turned = (rotation & 1) != 0;
    sound.loc = loc;
    sound.isMulti = loc->multiLocs != nullptr;
    sound.level = level;
    sound.minX = x * 128;
    sound.minY = y * 128;
    sound.maxX = (x + (turned ? loc->length : loc->width)) * 128;
    sound.maxY = (y + (turned ? loc->width : loc->length)) * 128;
    sound.useType(sound.isMulti ? loc->getMultiLoc() : loc);
    if (sound.extraSounds != nullptr) sound.cyclesToExtra = sound.nextInterval();
}

void AreaSoundManager::add(const Ref<Npc>& npc, int level) {
    npcSounds.emplace_back();
    NpcSound& sound = npcSounds.back();
    sound.entity = npc;
    sound.level = level;
    sound.isMulti = npc->type->multiNpcs != nullptr;
    const Ref<NpcType> type = sound.isMulti ? npc->type->getMultiNpc() : npc->type;
    if (type == nullptr) return;
    sound.sound = Npc::getSound(npc);
    sound.radius = type->soundRadius * 128;
}

void AreaSoundManager::addOrUpdate(const Ref<Player>& player, int level) {
    auto found = find(player);
    if (found == playerSounds.end()) {
        found = playerSounds.emplace(playerSounds.end());
        found->entity = player;
        found->level = level;
    }
    found->setSound(Player::getSound(player));
    found->radius = player->soundRadius * 128;
}

void AreaSoundManager::remove(const Ref<LocType>& loc, int level, int x, int y) {
    erase(locSounds, std::find_if(locSounds.begin(), locSounds.end(), [&](const LocSound& sound) {
        return sound.level == level && sound.minX == x * 128 && sound.minY == y * 128 && sound.loc->id == loc->id;
    }));
}

void AreaSoundManager::remove(const Ref<Npc>& npc) {
    erase(npcSounds, std::find_if(npcSounds.begin(), npcSounds.end(), [&](const NpcSound& sound) { return sound.entity == npc; }));
}

void AreaSoundManager::remove(const Ref<Player>& player) { erase(playerSounds, find(player)); }

void AreaSoundManager::clear(bool npcsAndPlayers) {
    eraseAll(locSounds);
    if (!npcsAndPlayers) return;
    eraseAll(npcSounds);
    eraseAll(playerSounds);
}

void AreaSoundManager::updateMulti() {
    for (LocSound& sound : locSounds) {
        if (sound.isMulti) sound.useType(sound.loc->getMultiLoc());
    }
    for (NpcSound& sound : npcSounds) {
        if (!sound.isMulti) continue;
        const int id = Npc::getSound(sound.entity);
        if (id == sound.sound) continue;
        sound.setSound(id);
        const Ref<NpcType> type = sound.entity->type->getMultiNpc();
        sound.radius = type == nullptr ? 0 : type->soundRadius * 128;
    }
}

void AreaSoundManager::update(int cycles, int xFine, int yFine, int level) {
    for (LocSound& sound : locSounds) sound.hear(cycles, xFine, yFine, level);
    for (NpcSound& sound : npcSounds) {
        follow(sound);
        sound.hear(cycles, xFine, yFine, level);
    }
    for (PlayerSound& sound : playerSounds) {
        follow(sound);
        sound.hear(cycles, xFine, yFine, level);
    }
}

} // namespace rt4
