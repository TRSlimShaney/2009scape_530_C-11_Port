#include "audio/MidiDecoder.h"

#include <algorithm>
#include <cstdint>

#include "core/Array.h"

namespace rt4 {

void MidiDecoder::open(const Array<int8_t>& file) {
    const int TRACK_CHUNK = 0x4D54726B;  // "MTrk"
    file_.data = file;
    file_.offset = 10;
    const size_t count = file_.g2();
    division = file_.g2();
    tempo_ = 500000;
    tracks_.clear();
    while (tracks_.size() < count) {
        const int id = file_.g4();
        const int length = file_.g4();
        if (id == TRACK_CHUNK) tracks_.push_back(Track{file_.offset, 0, 0, 0});
        file_.offset += length;
    }
    rewind(0);
}

void MidiDecoder::rewind(int64_t time) {
    startTime_ = time;
    for (Track& track : tracks_) {
        file_.offset = track.start;
        track.status = 0;
        track.tick = file_.gVarInt();
        track.position = file_.offset;
    }
}

int MidiDecoder::getNextTrack() const {
    int next = -1;
    for (size_t i = 0; i < tracks_.size(); i++) {
        if (tracks_[i].position != ENDED && (next < 0 || tracks_[i].tick < tracks_[next].tick)) next = (int)i;
    }
    return next;
}

bool MidiDecoder::allTracksEnded() const {
    return std::all_of(tracks_.begin(), tracks_.end(), [](const Track& track) { return track.position == ENDED; });
}

int MidiDecoder::readEvent(int index) {
    const int SYSTEM_EXCLUSIVE = 0xF0, ESCAPE = 0xF7;
    Track& track = tracks_[index];
    file_.offset = track.position;
    if ((file_.at(file_.offset) & 0x80) != 0) track.status = file_.g1();
    int event = 0;
    if (track.status != SYSTEM_EXCLUSIVE && track.status != ESCAPE) {
        event = readBody(track, track.status);
    } else {
        const int length = file_.gVarInt();
        const int first = track.status == ESCAPE && length > 0 ? file_.at(file_.offset) : 0;
        if ((first >= 0xF1 && first <= 0xF3) || first == 0xF6 || first == 0xF8 || (first >= 0xFA && first <= 0xFC) || first == 0xFE) {
            file_.offset++;
            track.status = first;
            event = readBody(track, first);
        } else {
            file_.offset += length;
        }
    }
    if (event == END_OF_TRACK) {
        track.position = ENDED;
    } else {
        track.tick += file_.gVarInt();
        track.position = file_.offset;
    }
    return event;
}

int MidiDecoder::readBody(Track& track, int status) {
    if (status == 0xFF) {
        // A meta event
        const int type = file_.g1();
        const int length = file_.gVarInt();
        const int end = file_.offset + length;
        int event = 3;
        if (type == 0x2F) {
            event = END_OF_TRACK;
        } else if (type == 0x51) {
            const int tempo = file_.g3();
            startTime_ += (int64_t)track.tick * (tempo_ - tempo);
            tempo_ = tempo;
            event = 2;
        }
        file_.offset = end;
        return event;
    }
    const bool twoBytes = status < 0xC0 || (status >= 0xE0 && status < 0xF0) || status == 0xF2;
    const bool oneByte = (status >= 0xC0 && status < 0xE0) || status == 0xF1 || status == 0xF3;
    int event = status;
    if (oneByte || twoBytes) event |= file_.g1() << 8;
    if (twoBytes) event |= file_.g1() << 16;
    return event;
}

} // namespace rt4
