#include "audio/MidiPlayer.h"

#include "client/Client.h"
#include <algorithm>

#include "audio/MidiPcmStream.h"
#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "cache/Js5.h"
#include "core/ErrorLog.h"

namespace rt4 {


void MidiPlayer::init(const Ref<MidiPcmStream>& stream, Js5& instruments, Js5& vorbisSounds, Js5& synthSounds) {
    theClient().midiPlayer.stream = stream;
    instrumentArchive = instruments;
    vorbisArchive = vorbisSounds;
    synthArchive = synthSounds;
}

void MidiPlayer::change(Borrowed<Js5> archive, int group, int volume, int fadeStep) {
    state = FADING;
    songArchive = archive;
    songGroup = group;
    theClient().midiPlayer.volume = volume;
    theClient().midiPlayer.fadeStep = fadeStep;
}

void MidiPlayer::fadeOut() { change(nullptr, -1, 0, 2); }
void MidiPlayer::fadeTo(Js5& archive, int group, int volume) { change(archive, group, volume, 2); }
void MidiPlayer::cutTo(Js5& archive, int group, int volume) { change(archive, group, volume, 10000); }

void MidiPlayer::stop() {
    stream->stop();
    state = FADING;
    songArchive = nullptr;
}

void MidiPlayer::setVolume(int volume) {
    if (state == READY) stream->setVolume(volume);
    else theClient().midiPlayer.volume = volume;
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
        if (sounds == nullptr) sounds = makeOwned<SoundBank>(synthArchive, vorbisArchive);
        if (!stream->loadInstruments(*song, instrumentArchive, *sounds)) return false;
        stream->setVolume(volume);
        stream->playSong(*song);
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
