#ifndef RT4_CACHES_H
#define RT4_CACHES_H

namespace rt4 {

// All that is kept because it may be needed again: the types, models, sprites and fonts made from the archives.
class Caches {
public:
    static void age();        // once each frame: what hasn't been used for long goes when memory is short
    static void removeOld();  // what isn't in use
    static void clear();
};

} // namespace rt4

#endif
