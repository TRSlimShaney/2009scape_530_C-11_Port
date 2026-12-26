#ifndef RT4_MIDIDECODER_H
#define RT4_MIDIDECODER_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Buffer.h"

namespace rt4 {

// Reads the tracks of a MIDI file side by side. Times are in microseconds, multiplied by the
// number of ticks in a quarter note (the division).
class MidiDecoder {
public:
    static const int END_OF_TRACK = 1;

    int division = 0;

    void open(const Array<int8_t>& file);
    void close() { tracks_.clear(); }
    bool isOpen() const { return !tracks_.empty(); }

    // The track with the earliest event
    int getNextTrack() const;
    int getNextTick(int track) const { return tracks_[track].tick; }
    // Reads on in a track: the status byte with up to two data bytes above it, or a number below
    // 128 for what isn't played.
    int readEvent(int track);
    bool allTracksEnded() const;
    void rewind(int64_t time);  // to be played again from that time on

    int64_t getTime(int tick) const { return startTime_ + (int64_t)tick * tempo_; }

private:
    static const int ENDED = -1;

    struct Track {
        int start;
        int position;
        int tick;
        int status;  // of the last event: the next one may leave it out
    };

    int readBody(Track& track, int status);

    std::vector<Track> tracks_;
    Buffer file_{0};
    int tempo_ = 0;  // microseconds in a quarter note
    int64_t startTime_ = 0;
};

} // namespace rt4

#endif
