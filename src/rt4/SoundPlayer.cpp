#include "rt4/SoundPlayer.h"

#include "rt4/Buffer.h"
#include "rt4/ClientProt.h"
#include "rt4/Js5.h"
#include "rt4/MidiPlayer.h"
#include "rt4/MixerPcmStream.h"
#include "rt4/MusicPlayer.h"
#include "rt4/Packet.h"
#include "rt4/PathingEntity.h"
#include "rt4/PcmResampler.h"
#include "rt4/PcmSound.h"
#include "rt4/PcmStream.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Preferences.h"
#include "rt4/Protocol.h"
#include "rt4/SeqType.h"
#include "rt4/SoundPcmStream.h"
#include "rt4/SynthSound.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> SoundPlayer::ids;
jvm::JArray<int> SoundPlayer::loops;
jvm::JArray<int> SoundPlayer::delays;
jvm::JArray<jvm::Ref<SynthSound> > SoundPlayer::sounds;
jvm::JArray<int> SoundPlayer::positions;
int SoundPlayer::size = 0;

SoundPlayer::SoundPlayer() {
}

SoundPlayer::~SoundPlayer() {
}

void SoundPlayer::playSeqSound(int yFine, jvm::Ref<SeqType> seqType, int xFine, bool self, int index) {
    if ((size >= 50) || ((seqType->soundeffect == nullptr) || (index >= seqType->soundeffect.length()) || (seqType->soundeffect[index] == nullptr))) {
        return;
    }
    int sound = seqType->soundeffect[index][0];
    int id = sound >> 8;
    if (seqType->soundeffect[index].length() > 1) {
        int alternativeIdIndex = jvm::d2i(((double)seqType->soundeffect[index].length() * jvm::mathRandom()));
        if (alternativeIdIndex > 0) {
            id = seqType->soundeffect[index][alternativeIdIndex];
        }
    }
    int loops = (sound >> 5) & 0x7;
    int minDistance = sound & 0x1F;
    if (minDistance == 0) {
        if (self) {
            play(loops, id, 0);
        }
    } else if (Preferences::ambientSoundsVolume != 0) {
        ids[size] = id;
        SoundPlayer::loops[size] = loops;
        int y = (yFine - 64) / 128;
        int x = (xFine - 64) / 128;
        delays[size] = 0;
        sounds[size] = nullptr;
        positions[size] = minDistance + (x << 16) + (y << 8);
        size++;
    }
}

void SoundPlayer::play(int loops, int id, int delay) {
    if ((Preferences::soundEffectVolume == 0) || (loops == 0) || (size >= 50) || (id == -1)) {
        return;
    }
    ids[size] = id;
    SoundPlayer::loops[size] = loops;
    delays[size] = delay;
    sounds[size] = nullptr;
    positions[size] = 0;
    size++;
}

void SoundPlayer::loop() {
    for (int i = 0; i < size; i++) {
        int prevDelay = delays[i]--;
        if (delays[i] >= -10) {
            jvm::Ref<SynthSound> sound = sounds[i];
            if (sound == nullptr) {
                sound = SynthSound::create(client::js5Archive4, ids[i], 0);
                if (sound == nullptr) {
                    continue;
                }
                delays[i] += sound->getStart();
                sounds[i] = sound;
            }
            if (delays[i] < 0) {
                int volume = 0;
                if (positions[i] == 0) {
                    volume = Preferences::soundEffectVolume;
                } else {
                    int minDistance = (positions[i] & 0xFF) * 128;
                    int y = (positions[i] >> 8) & 0xFF;
                    int x = (positions[i] >> 16) & 0xFF;
                    int yFine = y * 128 + 64 - PlayerList::self->yFine;
                    if (yFine < 0) {
                        yFine = -yFine;
                    }
                    int xFine = x * 128 + 64 - PlayerList::self->xFine;
                    if (xFine < 0) {
                        xFine = -xFine;
                    }
                    int distance = xFine + yFine - 128;
                    if (minDistance < distance) {
                        delays[i] = -100;
                        continue;
                    }
                    if (distance < 0) {
                        distance = 0;
                    }
                    volume = jvm::idiv(Preferences::ambientSoundsVolume * (minDistance - distance), minDistance);
                }
                if (volume > 0) {
                    jvm::Ref<PcmSound> pcmSound = sound->toPcmSound()->resample(client::resampler);
                    jvm::Ref<SoundPcmStream> stream = SoundPcmStream::create(pcmSound, volume);
                    stream->setLoops(loops[i] - 1);
                    client::soundStream->addSubStream(stream);
                }
                delays[i] = -100;
            }
        } else {
            size--;
            for (int j = i; j < size; j++) {
                ids[j] = ids[j + 1];
                sounds[j] = sounds[j + 1];
                loops[j] = loops[j + 1];
                delays[j] = delays[j + 1];
                positions[j] = positions[j + 1];
            }
            i--;
        }
    }
    if (MidiPlayer::jingle && !MidiPlayer::isPlaying()) {
        if (Preferences::musicVolume != 0 && MusicPlayer::groupId != -1) {
            MidiPlayer::playImmediate(client::js5Archive6, MusicPlayer::groupId, Preferences::musicVolume);
        }
        MidiPlayer::jingle = false;
    } else if (Preferences::musicVolume != 0 && MusicPlayer::groupId != -1 && !MidiPlayer::isPlaying()) {
        sendTrackEndPacket();
    }
}

void SoundPlayer::sendTrackEndPacket() {
    Protocol::outboundBuffer->p1isaac(ClientProt::SOUND_SONGEND);
    Protocol::outboundBuffer->p4(MusicPlayer::groupId);
    MusicPlayer::groupId = -1;
}

// static initializers, in Java's textual order
void SoundPlayer::clinit() {
    ids = jvm::JArray<int>(50);
    loops = jvm::JArray<int>(50);
    delays = jvm::JArray<int>(50);
    sounds = jvm::JArray<jvm::Ref<SynthSound> >(50);
    positions = jvm::JArray<int>(50);
}

} // namespace rt4
