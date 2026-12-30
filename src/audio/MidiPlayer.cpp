#include "audio/MidiPlayer.h"

#include "client/Client.h"
#include <algorithm>

#include "audio/MidiPcmStream.h"
#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "audio/VorbisSetup.h"
#include "cache/Js5.h"
#include "core/ErrorLog.h"
#include "core/PortFile.h"
#include "platform/MidiOutput.h"

namespace rt4 {

namespace {

const char* const FILE_NAME = "midi.txt";
const std::string DEVICE = "device=";

} // namespace

MidiPlayer::MidiPlayer(Client& client) : client_(client) {}

void MidiPlayer::init(const Ref<MidiPcmStream>& stream, Js5& instruments, Js5& vorbisSounds, Js5& synthSounds) {
    client_.midiPlayer.stream = stream;
    instrumentArchive = instruments;
    vorbisArchive = vorbisSounds;
    synthArchive = synthSounds;
    const std::string saved = PortFile::read(FILE_NAME);
    device_ = saved.compare(0, DEVICE.size(), DEVICE) == 0 ? saved.substr(DEVICE.size(), saved.find_first_of("\r\n") - DEVICE.size()) : "";
    if (!device_.empty()) openDevice();
}

void MidiPlayer::openDevice() {
    stream->setOutput(nullptr);  // first: some can be open only once
    if (!device_.empty()) stream->setOutput(platform::MidiOutput::open(device_));
}

void MidiPlayer::chooseDevice(const std::string& name) {
    device_ = name;
    PortFile::write(FILE_NAME, DEVICE + name + "\n");
    if (stream != nullptr) openDevice();
}

bool MidiPlayer::deviceWorks() { return stream != nullptr && stream->hasOutput(); }

void MidiPlayer::change(Borrowed<Js5> archive, int group, int volume, int fadeStep) {
    state = FADING;
    songArchive = archive;
    songGroup = group;
    client_.midiPlayer.volume = volume;
    client_.midiPlayer.fadeStep = fadeStep;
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
    else client_.midiPlayer.volume = volume;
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
        if (sounds == nullptr) sounds = makeOwned<SoundBank>(synthArchive, vorbisArchive, vorbisSetup);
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
