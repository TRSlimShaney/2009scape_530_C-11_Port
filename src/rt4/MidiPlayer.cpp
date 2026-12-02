// rt4/MidiPlayer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MidiPlayer.h"

#include "rt4/Js5.h"
#include "rt4/MidiPcmStream.h"
#include "rt4/Song.h"
#include "rt4/SoundBank.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MidiPlayer ------------------------------------------------------------

jboolean MidiPlayer::jingle = false;
jvm::Ref<SoundBank> MidiPlayer::soundBank;
jint MidiPlayer::state = 0;
jvm::Ref<Js5> MidiPlayer::vorbisArchive;
jint MidiPlayer::volume;
jint MidiPlayer::songGroupId;
jint MidiPlayer::volumeFadeRate;
jboolean MidiPlayer::songLoop;
jvm::Ref<Js5> MidiPlayer::instrumentsArchive;
jvm::Ref<Js5> MidiPlayer::synthArchive;
jvm::Ref<Song> MidiPlayer::song;
jvm::Ref<Js5> MidiPlayer::songArchive;
jvm::Ref<MidiPcmStream> MidiPlayer::stream;
jint MidiPlayer::songFileId;

MidiPlayer::MidiPlayer() {
}

MidiPlayer::~MidiPlayer() {
}

// client!km.c (Z)Z
jboolean MidiPlayer::tryStartLoadedSong() {
    try {
        if (MidiPlayer::state == 2) {
            if (MidiPlayer::song == nullptr) {
                MidiPlayer::song = Song::create(MidiPlayer::songArchive, MidiPlayer::songGroupId, MidiPlayer::songFileId);
                if (MidiPlayer::song == nullptr) {
                    return false;
                }
            }
            if (MidiPlayer::soundBank == nullptr) {
                MidiPlayer::soundBank = jvm::jnew<SoundBank>(MidiPlayer::synthArchive, MidiPlayer::vorbisArchive);
            }
            if (MidiPlayer::stream->isSongReady(MidiPlayer::song, MidiPlayer::instrumentsArchive, MidiPlayer::soundBank)) {
                MidiPlayer::stream->releaseInstruments();
                MidiPlayer::stream->setVolume(MidiPlayer::volume);
                MidiPlayer::stream->playSong(MidiPlayer::songLoop, MidiPlayer::song);
                MidiPlayer::state = 0;
                MidiPlayer::song = nullptr;
                MidiPlayer::soundBank = nullptr;
                MidiPlayer::songArchive = nullptr;
                return true;
            }
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        MidiPlayer::stream->reset();
        MidiPlayer::songArchive = nullptr;
        MidiPlayer::song = nullptr;
        MidiPlayer::state = 0;
        MidiPlayer::soundBank = nullptr;
    }
    return false;
}

// client!ce.a (II)V
void MidiPlayer::playFadeOut() {
    MidiPlayer::volume = 0;
    MidiPlayer::songFileId = -1;
    MidiPlayer::state = 1;
    MidiPlayer::volumeFadeRate = 2;
    MidiPlayer::songLoop = false;
    MidiPlayer::songArchive = nullptr;
    MidiPlayer::songGroupId = -1;
}

// client!v.a (ZIILclient!ve;ZII)V
void MidiPlayer::playFadeOut(jint group, jvm::Ref<Js5> archive, jint vol) {
    MidiPlayer::songArchive = archive;
    MidiPlayer::songFileId = 0;
    MidiPlayer::songGroupId = group;
    MidiPlayer::songLoop = false;
    MidiPlayer::state = 1;
    MidiPlayer::volumeFadeRate = 2;
    MidiPlayer::volume = vol;
}

// client!ck.a (ILclient!va;Lclient!ve;Lclient!ve;Lclient!ve;)Z
jboolean MidiPlayer::init(jvm::Ref<MidiPcmStream> pcmStream, jvm::Ref<Js5> instruments, jvm::Ref<Js5> vorbis, jvm::Ref<Js5> synth) {
    MidiPlayer::instrumentsArchive = instruments;
    MidiPlayer::synthArchive = synth;
    MidiPlayer::vorbisArchive = vorbis;
    MidiPlayer::stream = pcmStream;
    return true;
}

// client!sj.a (Z)V
void MidiPlayer::loop() {
    try {
        if (MidiPlayer::state == 1) {
            jint volume = MidiPlayer::stream->getVolume();
            if (volume > 0 && MidiPlayer::stream->isValid()) {
                volume -= MidiPlayer::volumeFadeRate;
                if (volume < 0) {
                    volume = 0;
                }
                MidiPlayer::stream->setVolume(volume);
                return;
            }
            MidiPlayer::stream->reset();
            MidiPlayer::stream->clearInstruments();
            MidiPlayer::song = nullptr;
            MidiPlayer::soundBank = nullptr;
            if (MidiPlayer::songArchive == nullptr) {
                MidiPlayer::state = 0;
            } else {
                MidiPlayer::state = 2;
            }
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        MidiPlayer::stream->reset();
        MidiPlayer::songArchive = nullptr;
        MidiPlayer::song = nullptr;
        MidiPlayer::state = 0;
        MidiPlayer::soundBank = nullptr;
    }
}

// client!kk.a (I)Z
jboolean MidiPlayer::isPlaying() {
    return (MidiPlayer::state != 0) || MidiPlayer::stream->isValid();
}

// client!jh.a (Lclient!ve;ZIIZI)V
void MidiPlayer::playImmediate(jvm::Ref<Js5> archive, jint group, jint vol) {
    MidiPlayer::songArchive = archive;
    MidiPlayer::state = 1;
    MidiPlayer::volume = vol;
    MidiPlayer::songFileId = 0;
    MidiPlayer::songGroupId = group;
    MidiPlayer::songLoop = false;
    MidiPlayer::volumeFadeRate = 10000;
}

// client!th.a (Z)V
void MidiPlayer::stop() {
    MidiPlayer::stream->reset();
    MidiPlayer::state = 1;
    MidiPlayer::songArchive = nullptr;
}

// client!sj.c (II)V
void MidiPlayer::setVolume(jint vol) {
    if (MidiPlayer::state == 0) {
        MidiPlayer::stream->setVolume(vol);
    } else {
        MidiPlayer::volume = vol;
    }
}


} // namespace rt4
