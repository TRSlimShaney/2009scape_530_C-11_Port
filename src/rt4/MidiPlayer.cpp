#include "rt4/MidiPlayer.h"

#include "rt4/Js5.h"
#include "rt4/MidiPcmStream.h"
#include "rt4/Song.h"
#include "rt4/SoundBank.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

bool MidiPlayer::jingle = false;
Ref<SoundBank> MidiPlayer::soundBank;
int MidiPlayer::state = 0;
Ref<Js5> MidiPlayer::vorbisArchive;
int MidiPlayer::volume;
int MidiPlayer::songGroupId;
int MidiPlayer::volumeFadeRate;
bool MidiPlayer::songLoop;
Ref<Js5> MidiPlayer::instrumentsArchive;
Ref<Js5> MidiPlayer::synthArchive;
Ref<Song> MidiPlayer::song;
Ref<Js5> MidiPlayer::songArchive;
Ref<MidiPcmStream> MidiPlayer::stream;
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
                soundBank = jnew<SoundBank>(synthArchive, vorbisArchive);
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

void MidiPlayer::playFadeOut(int group, Ref<Js5> archive, int vol) {
    songArchive = archive;
    songFileId = 0;
    songGroupId = group;
    songLoop = false;
    state = 1;
    volumeFadeRate = 2;
    volume = vol;
}

bool MidiPlayer::init(Ref<MidiPcmStream> pcmStream, Ref<Js5> instruments, Ref<Js5> vorbis, Ref<Js5> synth) {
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

void MidiPlayer::playImmediate(Ref<Js5> archive, int group, int vol) {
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
