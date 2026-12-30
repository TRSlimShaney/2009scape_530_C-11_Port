// Textures enlarged on the processor (Fsr::enlarge), by threads of their own, and kept on disk so that
// each is only ever made once. An addition of this port, after slim_platform's texcache.c (MIT).
//
// A file holds one texture: a header saying what it was made from, its own image and the larger one,
// compressed with zstd. One that doesn't match its header, or what is asked for, counts as missing and is
// written again. Deleting the folder is safe.
#ifndef RT4_PLATFORM_TEXTURECACHE_H
#define RT4_PLATFORM_TEXTURECACHE_H

#include <atomic>
#include <memory>
#include <string>

#include "core/Array.h"

namespace platform {

class TextureCache {
public:
    // What a texture is made from: its number, sizes, and the checksums of the archives it comes from.
    struct Key {
        int id, size, scale, definitions, sprites;
    };
    struct Images {
        rt4::Array<int8_t> own, large;
    };
    struct Job {
        Key key;
        bool wrapS, wrapT;
        Images images;           // large is there once done is true
        std::atomic<bool> done;
        Job() : done(false) {}
    };

    static void setFolder(const std::string& folder);  // ends with a separator
    // Whether there is a file for it, by its header alone.
    static bool has(const Key& key);
    static bool load(const Key& key, Images& images);
    // Enlarges own, then writes the file. If the texture is being made already that job is returned.
    // soon: before the ones that aren't.
    static std::shared_ptr<Job> make(const Key& key, const rt4::Array<int8_t>& own, bool wrapS, bool wrapT, bool soon);
    // Jobs not finished, files included.
    static int unfinished();
    static int threads();
};

} // namespace platform

#endif
