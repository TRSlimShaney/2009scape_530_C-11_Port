#include "audio/MidiPcmStream.h"

#include "audio/SoundMath.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "audio/SoundChip.h"
#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/IntUtils.h"
#include "core/UniqueArray.h"
#include "platform/MidiOutput.h"

namespace rt4 {

namespace {

const int SAMPLE_RATE = GlobalConfig::AUDIO_SAMPLE_RATE;
const int FADE_FRAMES = SAMPLE_RATE / 100;  // also how often a note is updated
const int CENTRE = 8192;                    // of numbers with 14 bits
const int PITCH_BEND_RANGE = 16384;         // the only parameter that is known
const int AHEAD = 300;                      // milliseconds, of a MIDI device

void setHigh(int& number, int value) { number = (number & ~0x3F80) | value << 7; }
void setLow(int& number, int value) { number = (number & ~0x7F) | value; }

// How much time passes with one update, where the rate says how much faster high notes go.
int timeStep(int rate, SoundReal octaves) { return rate > 0 ? soundInt(soundPower((SoundReal)2.0, octaves * (SoundReal)rate) * (SoundReal)128.0 + (SoundReal)0.5) : 128; }

int placeOf(const std::vector<int8_t>& curve, int point) { return (curve[point] & 0xFF) << 8; }

// Moves the point on to the last one that the time has passed. Returns whether it is the curve's last.
bool followCurve(const std::vector<int8_t>& curve, int time, int& point) {
    const int last = (int)curve.size() - 2;
    while (point < last && time > placeOf(curve, point + 2)) point += 2;
    return point == last;
}

int valueAt(const std::vector<int8_t>& curve, int time, int point) {
    const int value = curve[point + 1];
    if (point >= (int)curve.size() - 2) return value;
    const int from = placeOf(curve, point), to = placeOf(curve, point + 2);
    return value + divide((curve[point + 3] - value) * (time - from), to - from);
}

} // namespace

MidiPcmStream::MidiPcmStream() : notes_(*this) {
    channels_[PERCUSSION].defaultProgram = 128;
    stopAllNotes();
}

MidiPcmStream::~MidiPcmStream() = default;

// ---- called by the game --------------------------------------------------------------------

// Without the lock while it reads and decodes, or all other sounds would stop for as long as a slow drive takes. No song plays that
// could use these instruments yet.
bool MidiPcmStream::loadInstruments(Song& song, Js5& archive, SoundBank& sounds) {
    bool complete = true;
    int budget = SAMPLE_RATE;  // samples to decode in this call
    for (const auto& program : song.getPrograms()) {
        Ref<MidiInstrument> instrument;
        {
            AudioLock lock;
            instrument = instruments_[program.first];
        }
        if (instrument == nullptr) {
            instrument = MidiInstrument::load(archive, program.first);
            AudioLock lock;
            instruments_[program.first] = instrument;
        }
        if (instrument == nullptr || !instrument->loadSounds(sounds, program.second, budget)) complete = false;
    }
    return complete;
}

void MidiPcmStream::clearInstruments() {
    AudioLock lock;
    instruments_.clear();
    if (SoundChip::chip != nullptr) SoundChip::chip->forgetAll();
}

void MidiPcmStream::playSong(Song& song) {
    AudioLock lock;
    stop();
    decoder_.open(song.midiBytes);
    if (!decoder_.isOpen()) return;
    if (output_ != nullptr) {
        startOutputClock();
        for (int i = 0; i < 16; i++) sendChannel(i);
    }
    time_ = 0;
    track_ = decoder_.getNextTrack();
    tick_ = decoder_.getNextTick(track_);
    eventTime_ = decoder_.getTime(tick_);
}

void MidiPcmStream::stop() {
    AudioLock lock;
    // (after a song's end the device still has the last second of it to play)
    if (output_ != nullptr && decoder_.isOpen()) {
        output_->silence();
        lastOutputTime_ = 0;
    }
    decoder_.close();
    stopAllNotes();
}

bool MidiPcmStream::isPlaying() {
    AudioLock lock;
    return decoder_.isOpen();
}

int MidiPcmStream::getVolume() {
    AudioLock lock;
    return volume_;
}

void MidiPcmStream::setVolume(int volume) {
    AudioLock lock;
    volume_ = volume;
    if (output_ != nullptr) output_->setVolume(volume);
}

void MidiPcmStream::setOutput(std::unique_ptr<platform::MidiOutput> output) {
    AudioLock lock;
    for (int i = 0; i < 16; i++) silenceNotes(i);
    output_.swap(output);
    lastOutputTime_ = 0;
    if (output_ == nullptr) return;
    output_->setVolume(volume_);
    startOutputClock();
    for (int i = 0; i < 16; i++) sendChannel(i);
}

bool MidiPcmStream::hasOutput() {
    AudioLock lock;
    return output_ != nullptr && !output_->failed();
}

// ---- events --------------------------------------------------------------------------------

void MidiPcmStream::read(ArrayView<int> buffer, int offset, int frames) {
    play(buffer, offset, frames);
    ChipVoices::end(offset + frames);
}

// Without a buffer, it goes on silently.
void MidiPcmStream::play(ArrayView<int> buffer, int offset, int frames) {
    const int64_t frameTime = (int)(Wrapping(decoder_.division) * 1000000) / SAMPLE_RATE;
    while (decoder_.isOpen()) {
        const int64_t endTime = time_ + frames * frameTime;
        if (eventTime_ >= endTime) {
            time_ = endTime;
            break;
        }
        const int framesToEvent = (int)((eventTime_ - time_ + frameTime - 1) / frameTime);
        time_ += framesToEvent * frameTime;
        notes_.play(buffer, offset, framesToEvent);
        offset += framesToEvent;
        frames -= framesToEvent;
        framesPlayed_ += framesToEvent;
        advanceSequencer();
    }
    notes_.play(buffer, offset, frames);
    framesPlayed_ += frames;
}

// Handles all events of this tick, and finds the next one.
void MidiPcmStream::advanceSequencer() {
    const int now = tick_;
    while (tick_ == now) {
        const int event = decoder_.readEvent(track_);
        if (event >= 0x80) handleEvent(event);
        if (event == MidiDecoder::END_OF_TRACK && decoder_.allTracksEnded()) {
            decoder_.close();
            if (output_ != nullptr) {
                for (int i = 0; i < 16; i++) output_->send(0xB0 | i | 123 << 8, outputTime());
            }
            stop();
            return;
        }
        track_ = decoder_.getNextTrack();
        tick_ = decoder_.getNextTick(track_);
        eventTime_ = decoder_.getTime(tick_);
    }
}

void MidiPcmStream::handleEvent(int event) {
    const int channel = event & 0xF, first = (event >> 8) & 0x7F, second = (event >> 16) & 0x7F;
    const bool isElsewhere = output_ != nullptr && !output_->failed();
    if (isElsewhere) sendToOutput(event);
    switch (event & 0xF0) {
    case 0x80: noteOff(channel, first); break;
    case 0x90:
        if (isElsewhere) break;
        if (second > 0) noteOn(channel, first, second);
        else noteOff(channel, first);
        break;
    case 0xB0:
        setController(channel, first, second);
        if (isElsewhere && first == 121) sendChannel(channel);
        break;
    case 0xC0: setProgram(channel, channels_[channel].bank + first); break;
    case 0xE0: channels_[channel].pitchBend = second << 7 | first; break;
    // (the pressure on keys, 0xA0 and 0xD0, changes nothing, and neither do system messages)
    }
}

// ---- the device ------------------------------------------------------------------------------

// The game mixes in blocks, and up to a second ahead. So the time comes from the number of frames. But when a song begins while the
// sound before it is still queued, the mixer isn't ahead of it at all. So the device plays everything this much later: whatever holds
// the mixer up for less, such as a map that loads, isn't heard.
int64_t MidiPcmStream::outputTime() {
    const int64_t now = platform::MidiOutput::now();
    int64_t time = outputStart_ + (framesPlayed_ - outputStartFrame_) * 1000 / SAMPLE_RATE;
    if (time < now) {  // the mixer was held up: the rest is played later as well
        outputStart_ += now + AHEAD - time;
        time = now + AHEAD;
    }
    return lastOutputTime_ = time;
}

void MidiPcmStream::startOutputClock() {
    outputStart_ = std::max(platform::MidiOutput::now() + AHEAD, lastOutputTime_);  // after the last song
    outputStartFrame_ = framesPlayed_;
}

void MidiPcmStream::sendToOutput(int event) {
    const int channel = event & 0xF, controller = (event >> 8) & 0x7F;
    if ((event & 0xF0) == 0xB0) {
        switch (controller) {
        case 0:
        case 32:
            if (channel == PERCUSSION) return;  // the game's own bank: devices have drums there anyway
            break;
        case 6:
        case 38:
            if (channels_[channel].parameter != PITCH_BEND_RANGE) return;
            break;
        case 121: return;  // handleEvent sends the channel as it is after it
        case 1: case 33: case 5: case 37: case 65: case 64: case 7: case 10: case 42: case 11: case 43:
        case 91: case 93: case 100: case 101: case 120: case 123: break;
        default: return;  // what only the game's instruments know, or other devices take for something else
        }
    } else if ((event & 0xF0) >= 0xF0) {
        return;
    }
    output_->send((uint32_t)event, outputTime());
}

// Everything about a channel, for a device that may have been left in any state
void MidiPcmStream::sendChannel(int index) {
    const Channel& channel = channels_[index];
    const int64_t time = outputTime();
    const auto controller = [&](int number, int value) { output_->send((uint32_t)(0xB0 | index | number << 8 | (value & 0x7F) << 16), time); };
    controller(121, 0);
    if (index != PERCUSSION) {
        controller(0, channel.bank >> 14);
        controller(32, channel.bank >> 7);
    }
    output_->send((uint32_t)(0xC0 | index | (channel.program & 0x7F) << 8), time);
    controller(7, channel.volume >> 7);
    controller(10, channel.pan >> 7);
    controller(11, channel.expression >> 7);
    controller(1, channel.modulation >> 7);
    controller(64, channel.sustained ? 127 : 0);
    controller(65, channel.portamento ? 127 : 0);
    controller(101, 0);
    controller(100, 0);
    controller(6, channel.pitchBendRange >> 7);
    controller(38, channel.pitchBendRange);
    output_->send((uint32_t)(0xE0 | index | (channel.pitchBend & 0x7F) << 8 | (channel.pitchBend >> 7 & 0x7F) << 16), time);
}

void MidiPcmStream::setController(int index, int controller, int value) {
    Channel& channel = channels_[index];
    switch (controller) {
    case 0: channel.bank = (channel.bank & ~0x1FC000) | value << 14; break;
    case 32: setHigh(channel.bank, value); break;
    case 1: setHigh(channel.modulation, value); break;
    case 33: setLow(channel.modulation, value); break;
    case 5: setHigh(channel.portamentoTime, value); break;
    case 37: setLow(channel.portamentoTime, value); break;
    case 7: setHigh(channel.volume, value); break;
    case 39: setLow(channel.volume, value); break;
    case 10: setHigh(channel.pan, value); break;
    case 42: setLow(channel.pan, value); break;
    case 11: setHigh(channel.expression, value); break;
    case 43: setLow(channel.expression, value); break;
    case 64: channel.sustained = value >= 64; break;
    case 65:
        if (value < 64) releaseSlidNotes(index);
        channel.portamento = value >= 64;
        break;
    case 99: channel.parameter = value << 7 | (channel.parameter & 0x7F); break;
    case 98: channel.parameter = (channel.parameter & 0x3F80) | value; break;
    case 101: channel.parameter = PITCH_BEND_RANGE + (value << 7 | (channel.parameter & 0x7F)); break;
    case 100: channel.parameter = PITCH_BEND_RANGE + ((channel.parameter & 0x3F80) | value); break;
    case 6:
        if (channel.parameter == PITCH_BEND_RANGE) setHigh(channel.pitchBendRange, value);
        break;
    case 38:
        if (channel.parameter == PITCH_BEND_RANGE) setLow(channel.pitchBendRange, value);
        break;
    case 16: setHigh(channel.sampleOffset, value); break;
    case 48: setLow(channel.sampleOffset, value); break;
    case 81:
        if (value < 64) stopRetriggering(index);
        channel.retriggered = value >= 64;
        break;
    case 17: setRetriggerSpeed(channel, (channel.retriggerSpeed & ~0x3F80) | value << 7); break;
    case 49: setRetriggerSpeed(channel, (channel.retriggerSpeed & ~0x7F) | value); break;
    case 120: silenceNotes(index); break;
    case 121: resetControllers(index); break;
    case 123: releaseNotes(index); break;
    }
}

void MidiPcmStream::setProgram(int channel, int program) {
    if (channels_[channel].program == program) return;
    channels_[channel].program = program;
    for (Ref<Note>& note : groupNotes_[channel]) note = nullptr;
}

void MidiPcmStream::setRetriggerSpeed(Channel& channel, int speed) {
    channel.retriggerSpeed = speed;
    channel.retriggerRate = soundInt(soundPower((SoundReal)2.0, (SoundReal)speed * (SoundReal)5.4931640625E-4) * (SoundReal)2097152.0 + (SoundReal)0.5);
}

void MidiPcmStream::resetControllers(int index) {
    releaseSlidNotes(index);
    stopRetriggering(index);
    Channel& channel = channels_[index];
    channel.volume = 100 << 7;
    channel.pan = CENTRE;
    channel.expression = 0x3FFF;
    channel.pitchBend = CENTRE;
    channel.modulation = 0;
    channel.portamentoTime = CENTRE;
    channel.sustained = channel.portamento = channel.retriggered = false;
    channel.parameter = 0x7FFF;
    channel.pitchBendRange = 2 << 7;
    channel.sampleOffset = 0;
    setRetriggerSpeed(channel, CENTRE);
}

void MidiPcmStream::stopAllNotes() {
    for (int i = 0; i < 16; i++) {
        silenceNotes(i);
        resetControllers(i);
        channels_[i].program = channels_[i].defaultProgram;
        channels_[i].bank = channels_[i].defaultProgram & ~0x7F;
    }
}

// ---- notes ---------------------------------------------------------------------------------

void MidiPcmStream::noteOn(int channel, int key, int velocity) {
    noteOff(channel, key);
    if (channels_[channel].portamento) {
        // The last note that is still held slides to the new key.
        for (size_t i = notes_.list.size(); i-- > 0;) {
            const Ref<Note> note = notes_.list[i];
            if (note->channel != channel || !note->isHeld()) continue;
            heldNotes_[channel][note->key] = nullptr;
            heldNotes_[channel][key] = note;
            const int pitch = note->basePitch + ((note->slideLeft * note->slideFrom) >> 12);
            note->basePitch += (key - note->key) << 8;
            note->slideFrom = pitch - note->basePitch;
            note->slideLeft = 4096;
            note->key = key;
            return;
        }
    }
    const auto instrument = instruments_.find(channels_[channel].program);
    if (instrument == instruments_.end() || instrument->second == nullptr) return;
    const MidiInstrument::Key& sample = instrument->second->keys[key];
    if (sample.sound == nullptr || sample.sound->length() == 0) return;

    const Ref<Note> note = makeRef<Note>();
    note->instrument = instrument->second;
    note->sample = &sample;
    note->channel = channel;
    note->key = key;
    note->gain = (sample.volume * velocity * velocity * instrument->second->volume + 1024) >> 11;
    note->basePitch = (key << 8) - (sample.pitch & 0x7FFF);
    startSound(*note, pitchOf(*note), volumeOf(*note), panOf(*note));
    if (sample.exclusiveGroup >= 0) {
        Ref<Note>& previous = groupNotes_[channel][sample.exclusiveGroup];
        if (previous != nullptr && previous->isHeld()) {
            heldNotes_[channel][previous->key] = nullptr;
            previous->releaseTime = 0;
        }
        previous = note;
    }
    notes_.list.push_back(note);
    heldNotes_[channel][key] = note;
}

void MidiPcmStream::noteOff(int channel, int key) {
    const Ref<Note> note = heldNotes_[channel][key];
    if (note == nullptr) return;
    heldNotes_[channel][key] = nullptr;
    // With portamento, the last note goes on, for the next one to slide on from.
    const bool release = !channels_[channel].portamento
        || std::any_of(notes_.list.begin(), notes_.list.end(), [&](const Ref<Note>& other) { return other->channel == note->channel && other->isHeld() && other != note; });
    if (release) note->releaseTime = 0;
}

void MidiPcmStream::releaseNotes(int channel) {
    for (const Ref<Note>& note : notes_.list) {
        if (note->channel != channel || !note->isHeld()) continue;
        heldNotes_[channel][note->key] = nullptr;
        note->releaseTime = 0;
    }
}

void MidiPcmStream::silenceNotes(int channel) {
    std::vector<Ref<Note>> others;
    for (const Ref<Note>& note : notes_.list) {
        if (note->channel != channel) {
            others.push_back(note);
            continue;
        }
        if (note->stream != nullptr) {
            note->stream->fadeOutAndRelease(FADE_FRAMES);
            if (note->stream->isTransitioning()) notes_.fading.addSubStream(note->stream);
            note->silence();
        }
        if (note->isHeld()) heldNotes_[channel][note->key] = nullptr;
    }
    notes_.list.swap(others);
}

// Notes that only went on for the next one to slide on from
void MidiPcmStream::releaseSlidNotes(int channel) {
    if (!channels_[channel].portamento) return;
    for (const Ref<Note>& note : notes_.list) {
        if (note->channel == channel && note->isHeld() && heldNotes_[channel][note->key] == nullptr) note->releaseTime = 0;
    }
}

void MidiPcmStream::stopRetriggering(int channel) {
    if (!channels_[channel].retriggered) return;
    for (const Ref<Note>& note : notes_.list) {
        if (note->channel == channel) note->retriggerPhase = 0;
    }
}

int MidiPcmStream::pitchOf(const Note& note) const {
    const Channel& channel = channels_[note.channel];
    const MidiEnvelope& envelope = *note.sample->envelope;
    int pitch = note.basePitch + ((note.slideFrom * note.slideLeft) >> 12) + ((channel.pitchBendRange * (channel.pitchBend - CENTRE)) >> 12);
    if (envelope.vibratoSpeed > 0 && (envelope.vibratoDepth > 0 || channel.modulation > 0)) {
        int depth = envelope.vibratoDepth << 2;
        const int delay = envelope.vibratoDelay << 1;
        if (note.updates < delay) depth = note.updates * depth / delay;
        depth += channel.modulation >> 7;
        pitch += soundInt((SoundReal)depth * std::sin((SoundReal)(note.vibratoPhase & 0x1FF) * (SoundReal)0.01227184630308513));
    }
    // As a rate for the stream; 3072 is an octave
    const int FASTEST = 1 << 29;  // so that the position in the sound can't overflow
    return ints::clamp(soundInt((SoundReal)(note.sample->sound->rate * 256) * soundPower((SoundReal)2.0, (SoundReal)pitch * (SoundReal)3.255208333333333E-4) / (SoundReal)SAMPLE_RATE + (SoundReal)0.5), 1, FASTEST);
}

int MidiPcmStream::volumeOf(const Note& note) const {
    const Channel& channel = channels_[note.channel];
    const MidiEnvelope& envelope = *note.sample->envelope;
    int volume = (channel.volume * channel.expression + 4096) >> 13;
    volume = (volume * volume + 16384) >> 15;
    volume = (Wrapping(note.gain) * volume + 16384) >> 15;
    volume = (volume * volume_ + 128) >> 8;
    if (envelope.decay > 0) volume = soundInt(soundPower((SoundReal)0.5, (SoundReal)note.decayTime * (SoundReal)1.953125E-5 * (SoundReal)envelope.decay) * (SoundReal)volume + (SoundReal)0.5);
    if (!envelope.attack.empty()) volume = (valueAt(envelope.attack, note.attackTime, note.attackPoint) * volume + 32) >> 6;
    if (note.releaseTime > 0 && !envelope.release.empty()) volume = (valueAt(envelope.release, note.releaseTime, note.releasePoint) * volume + 32) >> 6;
    return volume;
}

int MidiPcmStream::panOf(const Note& note) const {
    const int pan = channels_[note.channel].pan;
    if (pan < CENTRE) return (note.sample->pan * pan + 32) >> 6;
    return 16384 - (((128 - note.sample->pan) * (16384 - pan) + 32) >> 6);
}

// Where in the sound it starts, is up to the channel; then it starts silently.
void MidiPcmStream::startSound(Note& note, int rate, int volume, int pan) {
    const PcmSound& sound = *note.sample->sound;
    const int channelOffset = channels_[note.channel].sampleOffset;
    note.stream = SoundPcmStream::create(note.sample->sound, rate, channelOffset == 0 ? volume : 0, pan);
    if (channelOffset != 0) {
        const int length = sound.length();
        int position;
        if (note.sample->isLooped() && sound.pingPongLoop) {
            // Also on the way back
            position = (int)(((int64_t)(2 * length - sound.start) * channelOffset) >> 6);
            if (position >= length << 8) {
                note.stream->reverseDirection();
                position = (length << 9) - position - 1;
            }
        } else {
            position = (int)(((int64_t)length * channelOffset) >> 6);
        }
        note.stream->setSamplePosition(position);
    }
    if (note.sample->isLooped()) note.stream->setLoops(-1);
}

// Plays the note for a number of frames, in which it may start over. endOffset is where the whole
// part ends that is being played.
void MidiPcmStream::playNote(Note& note, ArrayView<int> buffer, int offset, int frames, int endOffset) {
    const Channel& channel = channels_[note.channel];
    if (channel.retriggered && note.isHeld()) {
        const int WHOLE = 1 << 20;
        const int step = channel.retriggerRate / SAMPLE_RATE;
        const int framesToStart = divide(step + WHOLE - 1 - note.retriggerPhase, step);
        if (buffer.empty()) {
            note.retriggerPhase = (step * frames + note.retriggerPhase) & (WHOLE - 1);
            if (frames >= framesToStart) {
                startSound(note, note.stream->getAbsoluteRate(), note.stream->getVolume(), note.stream->getPan());
                frames = note.retriggerPhase / step;
            }
        } else {
            for (int left = framesToStart; frames >= left; left = divide(step + WHOLE - 1 - note.retriggerPhase, step)) {
                note.stream->read(buffer, offset, left);
                frames -= left;
                offset += left;
                note.retriggerPhase += step * left - WHOLE;
                const Ref<SoundPcmStream> previous = note.stream;
                const int fade = std::min(FADE_FRAMES, WHOLE / 4 / step);
                startSound(note, previous->getAbsoluteRate(), previous->getVolume(), previous->getPan());
                if (channel.sampleOffset != 0) note.stream->fadeToVolume(fade, previous->getVolume());
                previous->fadeOutAndRelease(fade);
                previous->read(buffer, offset, endOffset - offset);
                if (previous->isTransitioning()) notes_.fading.addSubStream(previous);
            }
            note.retriggerPhase += frames * step;
        }
    }
    if (buffer.empty()) note.stream->skip(frames);
    else note.stream->read(buffer, offset, frames);
}

// A hundred times a second. Returns true once the note is no longer played; then the frames that
// are left have been played too.
bool MidiPcmStream::updateNote(Note& note, ArrayView<int> buffer, int offset, int frames) {
    note.framesToUpdate = FADE_FRAMES;
    if (!note.isHeld() && note.stream->isOutOfBounds()) {
        endNote(note);
        return true;
    }
    if (note.slideLeft > 0) {
        note.slideLeft = std::max(0, note.slideLeft - soundInt(soundPower((SoundReal)2.0, (SoundReal)channels_[note.channel].portamentoTime * (SoundReal)4.921259842519685E-4) * (SoundReal)16.0 + (SoundReal)0.5));
    }
    note.stream->setRate(pitchOf(note));

    const MidiEnvelope& envelope = *note.sample->envelope;
    note.vibratoPhase += envelope.vibratoSpeed;
    note.updates++;
    // Above middle C; the rates are in 64ths
    const SoundReal octaves = (SoundReal)(((note.key - 60) << 8) + ((note.slideLeft * note.slideFrom) >> 12)) * (SoundReal)5.086263020833333E-6;
    bool silent = false;
    if (envelope.decay > 0) {
        note.decayTime += timeStep(envelope.decayRate, octaves);
        if (note.decayTime * envelope.decay >= 819200) silent = true;
    }
    if (!envelope.attack.empty()) {
        note.attackTime += timeStep(envelope.attackRate, octaves);
        if (followCurve(envelope.attack, note.attackTime, note.attackPoint) && envelope.attack.back() == 0) silent = true;
    }
    const int group = note.sample->exclusiveGroup;
    const bool sustained = channels_[note.channel].sustained || (group >= 0 && groupNotes_[note.channel][group].get() == &note);
    if (!note.isHeld() && !envelope.release.empty() && !sustained) {
        note.releaseTime += timeStep(envelope.releaseRate, octaves);
        if (followCurve(envelope.release, note.releaseTime, note.releasePoint)) silent = true;
    }
    if (!silent) {
        note.stream->fadeToVolumeAndPan(note.framesToUpdate, volumeOf(note), panOf(note));
        return false;
    }
    note.stream->fadeOutAndRelease(note.framesToUpdate);
    if (buffer.empty()) note.stream->skip(frames);
    else note.stream->read(buffer, offset, frames);
    if (note.stream->isTransitioning()) notes_.fading.addSubStream(note.stream);
    endNote(note);
    return true;
}

// A note that is held stays in the list, for the sake of portamento.
void MidiPcmStream::endNote(Note& note) {
    if (!note.isHeld()) {
        note.gone = true;
        for (Ref<Note>& last : groupNotes_[note.channel]) {
            if (last.get() == &note) last = nullptr;
        }
    }
    note.silence();
}

void MidiPcmStream::Notes::listParts(std::vector<PcmStream*>& parts) {
    for (const Ref<Note>& note : list) {
        if (note->stream != nullptr) parts.push_back(note->stream.get());
    }
}

void MidiPcmStream::Notes::play(ArrayView<int> buffer, int offset, int frames) {
    if (buffer.empty()) fading.skip(frames);
    else fading.read(buffer, offset, frames);
    const int endOffset = offset + frames;
    for (const Ref<Note>& ref : list) {
        Note& note = *ref;
        if (note.stream == nullptr) {
            if (!note.isHeld()) song_.endNote(note);
            continue;
        }
        int position = offset;
        while (true) {
            const int part = std::min(endOffset - position, note.framesToUpdate);
            song_.playNote(note, buffer, position, part, endOffset);
            const bool last = endOffset - position <= note.framesToUpdate;
            note.framesToUpdate -= part;
            position += part;
            if (last || song_.updateNote(note, buffer, position, endOffset - position)) break;
        }
    }
    list.erase(std::remove_if(list.begin(), list.end(), [](const Ref<Note>& note) { return note->gone; }), list.end());
}

} // namespace rt4
