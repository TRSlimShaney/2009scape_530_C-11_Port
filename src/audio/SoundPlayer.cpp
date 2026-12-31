#include "audio/SoundPlayer.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <vector>

#include "audio/MixerPcmStream.h"
#include "audio/SoundPcmStream.h"
#include "audio/SynthSound.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/Client.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Random.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const size_t MAX_WAITING = 50;
const int MAX_LATE = 10;  // cycles, while the sound is being downloaded

struct Effect {
    int id;
    int loops;
    int delay;  // cycles
    int range;  // tiles; negative: it comes from no place
    int tileX, tileY;
    Ref<PcmSound> sound;

    int volume(Client& client) const {
        if (range < 0) return client.preferences.soundEffectVolume;
        const int distance = std::abs(tileX * 128 + 64 - client.players.self->xFine) + std::abs(tileY * 128 + 64 - client.players.self->yFine) - 128;
        const int rangeFine = range * 128;
        if (distance > rangeFine) return 0;
        if (distance <= 0) return client.preferences.ambientSoundsVolume;
        return client.preferences.ambientSoundsVolume * (rangeFine - distance) / rangeFine;
    }

    // One cycle further. Returns whether it is done with.
    bool advance(Client& client) {
        if (--delay < -MAX_LATE) return true;
        if (sound == nullptr) {
            int ticks = 0;
            sound = client.soundPlayer.get(id, &ticks);
            if (sound == nullptr) return false;
            delay += ticks;
        }
        if (delay >= 0) return false;
        const int loudness = volume(client);
        const Ref<SoundPcmStream> stream = loudness > 0 ? SoundPcmStream::create(sound, loudness) : nullptr;
        if (stream != nullptr) {
            stream->setLoops(loops - 1);
            client.soundStream->addSubStream(stream);
        }
        return true;
    }
};

} // namespace

struct SoundPlayer::Hidden {
    std::vector<Effect> waiting;
    struct Shared {
        Ref<PcmSound> sound;
        int ticks;
    };
    std::map<int, Shared> shared;  // by the sound's number * 2, + 1 without the silence
};

namespace {

typedef SoundPlayer::Hidden Hidden;

} // namespace

SoundPlayer::SoundPlayer(Client& client) : client_(client), hidden(new Hidden()) {}
SoundPlayer::~SoundPlayer() = default;

void SoundPlayer::play(int loops, int id, int delay) {
    Hidden& my = *hidden;
    if (client_.preferences.soundEffectVolume == 0 || loops == 0 || id == -1 || my.waiting.size() >= MAX_WAITING) return;
    my.waiting.push_back(Effect{id, loops, delay, -1, 0, 0, nullptr});
}

void SoundPlayer::playAt(int tileX, int tileY, int range, int loops, int id, int delay) {
    Hidden& my = *hidden;
    if (client_.preferences.ambientSoundsVolume == 0 || id == -1 || my.waiting.size() >= MAX_WAITING) return;
    my.waiting.push_back(Effect{id, loops, delay, range, tileX, tileY, nullptr});
}

void SoundPlayer::playSeqSound(int yFine, const Ref<SeqType>& seqType, int xFine, bool self, int frame) {
    Hidden& my = *hidden;
    if (my.waiting.size() >= MAX_WAITING || seqType->soundeffect.empty() || frame >= seqType->soundeffect.length()) return;
    const UniqueArray<int>& effect = seqType->soundeffect.at(frame);
    if (effect.empty()) return;
    // The first number has the range and the loops too; the others are sounds to choose from.
    const int choice = effect.length() > 1 ? truncToInt((double)effect.length() * randomDouble()) : 0;
    const int id = choice > 0 ? effect.at(choice) : effect[0] >> 8;
    const int loops = (effect[0] >> 5) & 0x7;
    const int range = effect[0] & 0x1F;
    if (range != 0) playAt((xFine - 64) / 128, (yFine - 64) / 128, range, loops, id, 0);
    else if (self) play(loops, id, 0);
}

Ref<PcmSound> SoundPlayer::get(int id, int* ticks) {
    Js5& archive = client_.archives.all[Archives::SOUNDS];
    if (archive.media() == nullptr) return SynthSound::get(archive, id, 0, ticks);
    std::map<int, Hidden::Shared>& shared = hidden->shared;
    const int key = id * 2 + (ticks != nullptr);
    const auto found = shared.find(key);
    if (found != shared.end()) {
        if (ticks != nullptr) *ticks = found->second.ticks;
        return found->second.sound;
    }
    for (auto it = shared.begin(); it != shared.end();) {
        if (it->second.sound->references() == 1) it = shared.erase(it);  // nobody else has it any more
        else ++it;
    }
    const Ref<PcmSound> sound = SynthSound::get(archive, id, 0, ticks);
    if (sound != nullptr) shared[key] = {sound, ticks == nullptr ? 0 : *ticks};
    return sound;
}

void SoundPlayer::clear() { Hidden& my = *hidden; my.waiting.clear(); }

void SoundPlayer::update() {
    Hidden& my = *hidden;
    my.waiting.erase(std::remove_if(my.waiting.begin(), my.waiting.end(), [this](Effect& effect) { return effect.advance(client_); }), my.waiting.end());
}

} // namespace rt4
