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

bool MidiPlayer::jingle = false;
jvm::Ref<SoundBank> MidiPlayer::soundBank;
int MidiPlayer::state = 0;
jvm::Ref<Js5> MidiPlayer::vorbisArchive;
int MidiPlayer::volume;
int MidiPlayer::songGroupId;
int MidiPlayer::volumeFadeRate;
bool MidiPlayer::songLoop;
jvm::Ref<Js5> MidiPlayer::instrumentsArchive;
jvm::Ref<Js5> MidiPlayer::synthArchive;
jvm::Ref<Song> MidiPlayer::song;
jvm::Ref<Js5> MidiPlayer::songArchive;
jvm::Ref<MidiPcmStream> MidiPlayer::stream;
int MidiPlayer::songFileId;

MidiPlayer::MidiPlayer() {
}

MidiPlayer::~MidiPlayer() {
}

bool MidiPlayer::tryStartLoadedSong() {
    try {
        if (state == 2) {
            if (song == nullptr) {
                song = Song::create(songArchive, songGroupId, songFileId);
                if (song == nullptr) {
                    return false;
                }
            }
            if (soundBank == nullptr) {
                soundBank = jvm::jnew<SoundBank>(synthArchive, vorbisArchive);
            }
            if (stream->isSongReady(song, instrumentsArchive, soundBank)) {
                stream->releaseInstruments();
                stream->setVolume(volume);
                stream->playSong(songLoop, song);
                state = 0;
                song = nullptr;
                soundBank = nullptr;
                songArchive = nullptr;
                return true;
            }
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        stream->reset();
        songArchive = nullptr;
        song = nullptr;
        state = 0;
        soundBank = nullptr;
    }
    return false;
}

void MidiPlayer::playFadeOut() {
    volume = 0;
    songFileId = -1;
    state = 1;
    volumeFadeRate = 2;
    songLoop = false;
    songArchive = nullptr;
    songGroupId = -1;
}

void MidiPlayer::playFadeOut(int group, jvm::Ref<Js5> archive, int vol) {
    songArchive = archive;
    songFileId = 0;
    songGroupId = group;
    songLoop = false;
    state = 1;
    volumeFadeRate = 2;
    volume = vol;
}

bool MidiPlayer::init(jvm::Ref<MidiPcmStream> pcmStream, jvm::Ref<Js5> instruments, jvm::Ref<Js5> vorbis, jvm::Ref<Js5> synth) {
    instrumentsArchive = instruments;
    synthArchive = synth;
    vorbisArchive = vorbis;
    stream = pcmStream;
    return true;
}

void MidiPlayer::loop() {
    try {
        if (state == 1) {
            int volume = stream->getVolume();
            if (volume > 0 && MidiPlayer::stream->isValid()) {
                volume -= volumeFadeRate;
                if (volume < 0) {
                    volume = 0;
                }
                stream->setVolume(volume);
                return;
            }
            stream->reset();
            stream->clearInstruments();
            song = nullptr;
            soundBank = nullptr;
            if (songArchive == nullptr) {
                state = 0;
            } else {
                state = 2;
            }
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        stream->reset();
        songArchive = nullptr;
        song = nullptr;
        state = 0;
        soundBank = nullptr;
    }
}

bool MidiPlayer::isPlaying() {
    return (state != 0) || stream->isValid();
}

void MidiPlayer::playImmediate(jvm::Ref<Js5> archive, int group, int vol) {
    songArchive = archive;
    state = 1;
    volume = vol;
    songFileId = 0;
    songGroupId = group;
    songLoop = false;
    volumeFadeRate = 10000;
}

void MidiPlayer::stop() {
    stream->reset();
    state = 1;
    songArchive = nullptr;
}

void MidiPlayer::setVolume(int vol) {
    if (state == 0) {
        stream->setVolume(vol);
    } else {
        volume = vol;
    }
}

} // namespace rt4
