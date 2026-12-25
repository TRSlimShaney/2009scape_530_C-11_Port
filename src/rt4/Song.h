#ifndef RT4_SONG_H
#define RT4_SONG_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Buffer;
class HashTable;
class Js5;

class Song : public Node {
public:
    jvm::Ref<HashTable> programs;
    jvm::JArray<int8_t> midiBytes;

    explicit Song(jvm::Ref<Buffer> in);
    virtual ~Song();

    static jvm::Ref<Song> create(jvm::Ref<Js5> archive, int group, int file);
    void releasePrograms();
    void createPrograms();
};

} // namespace rt4

#endif
