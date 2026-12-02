// rt4/SoundPlayer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SoundPlayer -----------------------------------------------------------

jvm::JArray<jint> SoundPlayer::ids;
jvm::JArray<jint> SoundPlayer::loops;
jvm::JArray<jint> SoundPlayer::delays;
jvm::JArray<jvm::Ref<SynthSound> > SoundPlayer::sounds;
jvm::JArray<jint> SoundPlayer::positions;
jint SoundPlayer::size = 0;

SoundPlayer::SoundPlayer() {
}

SoundPlayer::~SoundPlayer() {
}

// client!ma.a (ILclient!tk;IIZI)V
void SoundPlayer::playSeqSound(jint yFine, jvm::Ref<SeqType> seqType, jint xFine, jboolean self, jint index) {
    if ((SoundPlayer::size >= 50) || ((seqType->soundeffect == nullptr) || (index >= seqType->soundeffect.length()) || (seqType->soundeffect[index] == nullptr))) {
        return;
    }
    jint sound = seqType->soundeffect[index][0];
    jint id = sound >> 8;
    if (seqType->soundeffect[index].length() > 1) {
        jint alternativeIdIndex = jvm::d2i(((jdouble)seqType->soundeffect[index].length() * jvm::mathRandom()));
        if (alternativeIdIndex > 0) {
            id = seqType->soundeffect[index][alternativeIdIndex];
        }
    }
    jint loops = (sound >> 5) & 0x7;
    jint minDistance = sound & 0x1F;
    if (minDistance == 0) {
        if (self) {
            SoundPlayer::play(loops, id, 0);
        }
    } else if (Preferences::ambientSoundsVolume != 0) {
        SoundPlayer::ids[SoundPlayer::size] = id;
        SoundPlayer::loops[SoundPlayer::size] = loops;
        jint y = (yFine - 64) / 128;
        jint x = (xFine - 64) / 128;
        SoundPlayer::delays[SoundPlayer::size] = 0;
        SoundPlayer::sounds[SoundPlayer::size] = nullptr;
        SoundPlayer::positions[SoundPlayer::size] = minDistance + (x << 16) + (y << 8);
        SoundPlayer::size++;
    }
}

// client!ca.a (IIII)V
void SoundPlayer::play(jint loops, jint id, jint delay) {
    if ((Preferences::soundEffectVolume == 0) || (loops == 0) || (SoundPlayer::size >= 50) || (id == -1)) {
        return;
    }
    SoundPlayer::ids[SoundPlayer::size] = id;
    SoundPlayer::loops[SoundPlayer::size] = loops;
    SoundPlayer::delays[SoundPlayer::size] = delay;
    SoundPlayer::sounds[SoundPlayer::size] = nullptr;
    SoundPlayer::positions[SoundPlayer::size] = 0;
    SoundPlayer::size++;
}

// client!ed.d (B)V
void SoundPlayer::loop() {
    for (jint i = 0; i < SoundPlayer::size; i++) {
        jint prevDelay = SoundPlayer::delays[i]--;
        if (SoundPlayer::delays[i] >= -10) {
            jvm::Ref<SynthSound> sound = SoundPlayer::sounds[i];
            if (sound == nullptr) {
                sound = SynthSound::create(client::js5Archive4, SoundPlayer::ids[i], 0);
                if (sound == nullptr) {
                    continue;
                }
                SoundPlayer::delays[i] += sound->getStart();
                SoundPlayer::sounds[i] = sound;
            }
            if (SoundPlayer::delays[i] < 0) {
                jint volume = 0;
                if (SoundPlayer::positions[i] == 0) {
                    volume = Preferences::soundEffectVolume;
                } else {
                    jint minDistance = (SoundPlayer::positions[i] & 0xFF) * 128;
                    jint y = (SoundPlayer::positions[i] >> 8) & 0xFF;
                    jint x = (SoundPlayer::positions[i] >> 16) & 0xFF;
                    jint yFine = y * 128 + 64 - PlayerList::self->yFine;
                    if (yFine < 0) {
                        yFine = -yFine;
                    }
                    jint xFine = x * 128 + 64 - PlayerList::self->xFine;
                    if (xFine < 0) {
                        xFine = -xFine;
                    }
                    jint distance = xFine + yFine - 128;
                    if (minDistance < distance) {
                        SoundPlayer::delays[i] = -100;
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
                    stream->setLoops(SoundPlayer::loops[i] - 1);
                    client::soundStream->addSubStream(stream);
                }
                SoundPlayer::delays[i] = -100;
            }
        } else {
            SoundPlayer::size--;
            for (jint j = i; j < SoundPlayer::size; j++) {
                SoundPlayer::ids[j] = SoundPlayer::ids[j + 1];
                SoundPlayer::sounds[j] = SoundPlayer::sounds[j + 1];
                SoundPlayer::loops[j] = SoundPlayer::loops[j + 1];
                SoundPlayer::delays[j] = SoundPlayer::delays[j + 1];
                SoundPlayer::positions[j] = SoundPlayer::positions[j + 1];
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
        SoundPlayer::sendTrackEndPacket();
    }
}

void SoundPlayer::sendTrackEndPacket() {
    Protocol::outboundBuffer->p1isaac(ClientProt::SOUND_SONGEND);
    Protocol::outboundBuffer->p4(MusicPlayer::groupId);
    MusicPlayer::groupId = -1;
}

// static initializers, in Java's textual order
void SoundPlayer::clinit() {
    ids = jvm::JArray<jint>(50);
    loops = jvm::JArray<jint>(50);
    delays = jvm::JArray<jint>(50);
    sounds = jvm::JArray<jvm::Ref<SynthSound> >(50);
    positions = jvm::JArray<jint>(50);
}


} // namespace rt4
