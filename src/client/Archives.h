#ifndef RT4_ARCHIVES_H
#define RT4_ARCHIVES_H

#include <memory>
#include <cstdint>

#include "core/Object.h"
#include "core/Array.h"
#include "core/Owned.h"

namespace rt4 {

class Client;
class Buffer;
class Js5;
class Js5CachedResourceProvider;
class Js5NetQueue;

// The archives with all that the game is made of: from the files of the cache, and from the file server what
// isn't there or has changed.
class Archives {
    Client& client_;

public:
    explicit Archives(Client& client);
    ~Archives();

    static int mediaKind(int archive);  // not in the original: what MediaFiles keeps of it

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Archives.cpp knows

    enum Id {
        SKELETONS, BASES, CONFIG, INTERFACES, SOUNDS, MAPS, MUSIC, MODELS, SPRITES, TEXTURE_OPS, BINARY, JINGLES, SCRIPTS, FONTS,
        SAMPLES, INSTRUMENTS, LOCS, ENUMS, NPCS, ITEMS, SEQUENCES, SPOT_ANIMS, VARBITS, WORLD_MAPS, PHRASES, GLOBAL_PHRASES, MATERIALS, PARTICLES,
        COUNT
    };
    Borrowed<Js5> all[COUNT];
    Borrowed<Js5CachedResourceProvider> providers[COUNT];
    Owned<Js5NetQueue> netQueue;

    void openFiles(int cacheId);
    Array<int8_t> readEarly(Id archive, int group) const;  // not in the original: as the disk has it, before they are open; for a group of one file. Null if it isn't there
    bool open();  // false until the server's list of them has come
    int indexPercentage();
    bool isWithoutServer() const;  // a console that has reached none
    const char* update();  // once each cycle; gives what is wrong if there is no use in going on
    void close();

    // 24 bytes that the server knows this computer by
    void writeComputerId(Buffer& out);
    void keepComputerId(const int8_t* bytes);
};

} // namespace rt4

#endif
