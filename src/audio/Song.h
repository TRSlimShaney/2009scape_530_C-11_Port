#ifndef RT4_SONG_H
#define RT4_SONG_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class ByteArrayNode;
class Buffer;
template <typename T> class HashTable;
class Js5;

class Song : public Node {
public:
    Ref<HashTable<ByteArrayNode>> programs;
    JArray<int8_t> midiBytes;

    explicit Song(Ref<Buffer> in);
    virtual ~Song();

    static Ref<Song> create(Ref<Js5> archive, int group, int file);
    void releasePrograms();
    void createPrograms();
};

} // namespace rt4

#endif
