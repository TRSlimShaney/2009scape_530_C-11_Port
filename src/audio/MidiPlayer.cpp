#include "audio/MidiPlayer.h"

#include <algorithm>

#include "audio/MidiPcmStream.h"
#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "cache/Js5.h"
#include "core/ErrorLog.h"

namespace rt4 {

MidiPlayer::State MidiPlayer::state = MidiPlayer::READY;
bool MidiPlayer::jingle = false;
Ref<MidiPcmStream> MidiPlayer::stream;
Ref<Js5> MidiPlayer::instrumentArchive, MidiPlayer::vorbisArchive, MidiPlayer::synthArchive;
Ref<SoundBank> MidiPlayer::sounds;
Ref<Js5> MidiPlayer::songArchive;
int MidiPlayer::songGroup;
Ref<Song> MidiPlayer::song;
int MidiPlayer::volume;
int MidiPlayer::fadeStep;

void MidiPlayer::init(const Ref<MidiPcmStream>& stream, const Ref<Js5>& instruments, const Ref<Js5>& vorbisSounds, const Ref<Js5>& synthSounds) {
    MidiPlayer::stream = stream;
    instrumentArchive = instruments;
    vorbisArchive = vorbisSounds;
    synthArchive = synthSounds;
}

void MidiPlayer::change(const Ref<Js5>& archive, int group, int volume, int fadeStep) {
    state = FADING;
    songArchive = archive;
    songGroup = group;
    MidiPlayer::volume = volume;
    MidiPlayer::fadeStep = fadeStep;
}

void MidiPlayer::fadeOut() { change(nullptr, -1, 0, 2); }
void MidiPlayer::fadeTo(const Ref<Js5>& archive, int group, int volume) { change(archive, group, volume, 2); }
void MidiPlayer::cutTo(const Ref<Js5>& archive, int group, int volume) { change(archive, group, volume, 10000); }

void MidiPlayer::stop() {
    stream->stop();
    state = FADING;
    songArchive = nullptr;
}

void MidiPlayer::setVolume(int volume) {
    if (state == READY) stream->setVolume(volume);
    else MidiPlayer::volume = volume;
}

bool MidiPlayer::isPlaying() { return state != READY || stream->isPlaying(); }

void MidiPlayer::update() {
    if (state != FADING) return;
    const int volume = stream->getVolume();
    if (volume > 0 && stream->isPlaying()) {
        stream->setVolume(std::max(volume - fadeStep, 0));
        return;
    }
    stream->stop();
    stream->clearInstruments();
    song = nullptr;
    sounds = nullptr;
    state = songArchive == nullptr ? READY : LOADING;
}

bool MidiPlayer::startIfLoaded() {
    if (state != LOADING) return false;
    try {
        if (song == nullptr) song = Song::create(songArchive, songGroup, 0);
        if (song == nullptr) return false;
        if (sounds == nullptr) sounds = makeRef<SoundBank>(synthArchive, vorbisArchive);
        if (!stream->loadInstruments(song, instrumentArchive, *sounds)) return false;
        stream->setVolume(volume);
        stream->playSong(song);
        finishLoading();
        return true;
    } catch (const std::exception& error) {
        reportError(error);
        stream->stop();
        finishLoading();
        return false;
    }
}

void MidiPlayer::finishLoading() {
    state = READY;
    song = nullptr;
    sounds = nullptr;
    songArchive = nullptr;
}

} // namespace rt4
