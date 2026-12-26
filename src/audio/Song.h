#ifndef RT4_SONG_H
#define RT4_SONG_H

#include <array>
#include <cstdint>
#include <map>

#include "core/Array.h"

namespace rt4 {

class Buffer;
class Js5;

// A song from the cache, where it is packed in a way of its own, turned back into a MIDI file.
class Song : public Object {
public:
    explicit Song(Buffer& packed);
    static Ref<Song> create(const Ref<Js5>& archive, int group, int file);  // null while it is being downloaded

    // The instruments that are played, and which keys of each
    const std::map<int, std::array<bool, 128>>& getPrograms();

    Array<int8_t> midiBytes;

private:
    std::map<int, std::array<bool, 128>> programs_;  // once they have been asked for
};

} // namespace rt4

#endif
