#include "audio/AreaSoundManager.h"

#include <algorithm>
#include <list>

#include "audio/MixerPcmStream.h"
#include "audio/SoundPcmStream.h"
#include "audio/SynthSound.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/Client.h"
#include "config/BasType.h"
#include "config/LocType.h"
#include "config/NpcType.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Random.h"
#include "world/Npc.h"
#include "world/PathingEntity.h"
#include "world/Player.h"

namespace rt4 {

namespace {

// Removes a stream from what is heard.
void stop(Client& client, Ref<SoundPcmStream>& stream) {
    if (stream != nullptr) client.soundStream->removeSubStream(stream);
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
    UniqueArray<int> extraSounds;
    int minInterval = 0, maxInterval = 0;  // cycles
    int cyclesToExtra = 0;
    Ref<SoundPcmStream> extraStream;

    void stopAll(Client& client) {
        stop(client, stream);
        stop(client, extraStream);
    }
    void setSound(Client& client, int id) {
        if (id == sound) return;
        sound = id;
        stop(client, stream);
    }
    int nextInterval() const { return minInterval + truncToInt((double)(maxInterval - minInterval) * randomDouble()); }
    void hear(Client& client, int cycles, int xFine, int yFine, int atLevel);
};

struct LocSound : AreaSound {
    Ref<LocType> loc;
    bool isMulti = false;

    // How it looks at the moment
    void useType(Client& client, const Ref<LocType>& type) {
        setSound(client, type == nullptr ? -1 : type->bgsound);
        extraSounds = type == nullptr ? UniqueArray<int>() : type->bgsounds.clone();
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

Ref<SoundPcmStream> play(Client& client, int id, int volume, int loops) {
    const Owned<SynthSound> sound = SynthSound::create(client.archives.all[Archives::SOUNDS], id, 0);
    if (sound == nullptr) return nullptr;
    const Ref<SoundPcmStream> stream = SoundPcmStream::create(sound->toPcmSound(), volume);
    if (stream == nullptr) return nullptr;
    stream->setLoops(loops);
    client.soundStream->addSubStream(stream);
    return stream;
}

void AreaSound::hear(Client& client, int cycles, int xFine, int yFine, int atLevel) {
    if (sound == -1 && extraSounds.empty()) return;
    int distance = std::max(0, std::max(xFine - maxX, minX - xFine)) + std::max(0, std::max(yFine - maxY, minY - yFine)) - 64;
    if (radius == 0 || distance > radius || client.preferences.ambientSoundsVolume == 0 || atLevel != level) {
        stopAll(client);
        return;
    }
    distance = std::max(distance, 0);
    const int volume = (radius - distance) * client.preferences.ambientSoundsVolume / radius;
    if (stream != nullptr) stream->setVolume(volume);
    else if (sound >= 0) stream = play(client, sound, volume, -1);

    if (extraStream != nullptr) {
        extraStream->setVolume(volume);
        AudioLock lock;
        if (extraStream->finished) extraStream = nullptr;
    } else if (!extraSounds.empty() && (cyclesToExtra -= cycles) <= 0) {
        extraStream = play(client, extraSounds.at(truncToInt((double)extraSounds.length() * randomDouble())), volume, 0);
        if (extraStream != nullptr) cyclesToExtra = nextInterval();
    }
}

int gaitOf(Client& client, PathingEntity& entity) {
    enum { STANDING, WALKING, RUNNING, SLOW };
    const Ref<BasType> bas = entity.getBasType(client);
    const int seq = entity.movement.id;
    if (seq == bas->idle) return STANDING;
    if (bas->run.has(seq)) return RUNNING;
    return bas->crawl.has(seq) ? SLOW : WALKING;
}

// Follows the entity, and changes the sound with the way it walks.
template <typename Entity>
void follow(Client& client, EntitySound<Entity>& sound) {
    Entity& entity = *sound.entity;
    const int gait = gaitOf(client, entity);
    if (sound.gait != gait) sound.setSound(client, entity.getSound(client));
    sound.gait = gait;
    sound.minX = entity.xFine;
    sound.minY = entity.yFine;
    sound.maxX = entity.xFine + entity.getSize(client) * 64;
    sound.maxY = entity.yFine + entity.getSize(client) * 64;
}

template <typename Sound>
void erase(Client& client, std::list<Sound>& sounds, typename std::list<Sound>::iterator found) {
    if (found == sounds.end()) return;
    found->stopAll(client);
    sounds.erase(found);
}

template <typename Sound>
void eraseAll(Client& client, std::list<Sound>& sounds) {
    for (Sound& sound : sounds) sound.stopAll(client);
    sounds.clear();
}

} // namespace

struct AreaSoundManager::Hidden {
    std::list<LocSound> locSounds;
    std::list<NpcSound> npcSounds;
    std::list<PlayerSound> playerSounds;
};

namespace {

typedef AreaSoundManager::Hidden Hidden;

std::list<PlayerSound>::iterator find(Hidden& my, const Ref<Player>& player) {
    return std::find_if(my.playerSounds.begin(), my.playerSounds.end(), [&](const PlayerSound& sound) { return sound.entity->username == player->username; });
}

} // namespace

AreaSoundManager::AreaSoundManager(Client& client) : client_(client), hidden(new Hidden()) {}
AreaSoundManager::~AreaSoundManager() = default;

void AreaSoundManager::add(const Ref<LocType>& loc, int rotation, int level, int x, int y) {
    Hidden& my = *hidden;
    my.locSounds.emplace_back();
    LocSound& sound = my.locSounds.back();
    const bool turned = (rotation & 1) != 0;
    sound.loc = loc;
    sound.isMulti = !loc->variants.ids.empty();
    sound.level = level;
    sound.minX = x * 128;
    sound.minY = y * 128;
    sound.maxX = (x + (turned ? loc->length : loc->width)) * 128;
    sound.maxY = (y + (turned ? loc->width : loc->length)) * 128;
    sound.useType(client_, sound.isMulti ? loc->getVariant(client_) : loc);
    if (!sound.extraSounds.empty()) sound.cyclesToExtra = sound.nextInterval();
}

void AreaSoundManager::add(const Ref<Npc>& npc, int level) {
    Hidden& my = *hidden;
    my.npcSounds.emplace_back();
    NpcSound& sound = my.npcSounds.back();
    sound.entity = npc;
    sound.level = level;
    sound.isMulti = !npc->type->variants.ids.empty();
    const Ref<NpcType> type = sound.isMulti ? npc->type->getVariant(client_) : npc->type;
    if (type == nullptr) return;
    sound.sound = npc->getSound(client_);
    sound.radius = type->soundRadius * 128;
}

void AreaSoundManager::addOrUpdate(const Ref<Player>& player, int level) {
    Hidden& my = *hidden;
    auto found = find(my, player);
    if (found == my.playerSounds.end()) {
        found = my.playerSounds.emplace(my.playerSounds.end());
        found->entity = player;
        found->level = level;
    }
    found->setSound(client_, player->getSound(client_));
    found->radius = player->soundRadius * 128;
}

void AreaSoundManager::remove(const Ref<LocType>& loc, int level, int x, int y) {
    Hidden& my = *hidden;
    erase(client_, my.locSounds, std::find_if(my.locSounds.begin(), my.locSounds.end(), [&](const LocSound& sound) {
        return sound.level == level && sound.minX == x * 128 && sound.minY == y * 128 && sound.loc->id == loc->id;
    }));
}

void AreaSoundManager::remove(const Ref<Npc>& npc) {
    Hidden& my = *hidden;
    erase(client_, my.npcSounds, std::find_if(my.npcSounds.begin(), my.npcSounds.end(), [&](const NpcSound& sound) { return sound.entity == npc; }));
}

void AreaSoundManager::remove(const Ref<Player>& player) { Hidden& my = *hidden; erase(client_, my.playerSounds, find(my, player)); }

void AreaSoundManager::clear(bool npcsAndPlayers) {
    Hidden& my = *hidden;
    eraseAll(client_, my.locSounds);
    if (!npcsAndPlayers) return;
    eraseAll(client_, my.npcSounds);
    eraseAll(client_, my.playerSounds);
}

void AreaSoundManager::updateMulti() {
    Hidden& my = *hidden;
    for (LocSound& sound : my.locSounds) {
        if (sound.isMulti) sound.useType(client_, sound.loc->getVariant(client_));
    }
    for (NpcSound& sound : my.npcSounds) {
        if (!sound.isMulti) continue;
        const int id = sound.entity->getSound(client_);
        if (id == sound.sound) continue;
        sound.setSound(client_, id);
        const Ref<NpcType> type = sound.entity->type->getVariant(client_);
        sound.radius = type == nullptr ? 0 : type->soundRadius * 128;
    }
}

void AreaSoundManager::update(int cycles, int xFine, int yFine, int level) {
    Hidden& my = *hidden;
    for (LocSound& sound : my.locSounds) sound.hear(client_, cycles, xFine, yFine, level);
    for (NpcSound& sound : my.npcSounds) {
        follow(client_, sound);
        sound.hear(client_, cycles, xFine, yFine, level);
    }
    for (PlayerSound& sound : my.playerSounds) {
        follow(client_, sound);
        sound.hear(client_, cycles, xFine, yFine, level);
    }
}

} // namespace rt4
