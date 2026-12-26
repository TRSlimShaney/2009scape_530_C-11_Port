#ifndef RT4_ARCHIVES_H
#define RT4_ARCHIVES_H

#include <cstdint>

#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Buffer;
class Js5;
class Js5CachedResourceProvider;
class Js5NetQueue;

// The archives with all that the game is made of: from the files of the cache, and from the file server what
// isn't there or has changed.
class Archives {
public:
    enum Id {
        SKELETONS, BASES, CONFIG, INTERFACES, SOUNDS, MAPS, MUSIC, MODELS, SPRITES, TEXTURE_OPS, BINARY, JINGLES, SCRIPTS, FONTS,
        SAMPLES, INSTRUMENTS, LOCS, ENUMS, NPCS, ITEMS, SEQUENCES, SPOT_ANIMS, VARBITS, WORLD_MAPS, PHRASES, GLOBAL_PHRASES, MATERIALS, PARTICLES,
        COUNT
    };
    static Borrowed<Js5> all[COUNT];
    static Borrowed<Js5CachedResourceProvider> providers[COUNT];
    static Owned<Js5NetQueue> netQueue;

    static void openFiles(int cacheId);
    static bool open();  // false until the server's list of them has come
    static int indexPercentage();
    static const char* update();  // once each cycle; gives what is wrong if there is no use in going on
    static void close();

    // 24 bytes that the server knows this computer by
    static void writeComputerId(Buffer& out);
    static void keepComputerId(const int8_t* bytes);
};

} // namespace rt4

#endif
