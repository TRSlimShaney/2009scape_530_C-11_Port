#ifndef RT4_CACHES_H
#define RT4_CACHES_H

namespace rt4 {

class Client;

// All that is kept because it may be needed again: the types, models, sprites and fonts made from the archives.
class Caches {
public:
    static void age(Client& client);        // once each frame: what hasn't been used for long goes when memory is short
    static void removeOld(Client& client);  // what isn't in use
    static void clear(Client& client);

    // Not in the original, whose Java took the memory back when it wanted some: once each frame on a console. Now and then
    // it drops what isn't in use and the configs that are unpacked, which are read again when they are needed.
    static void keepSmall(Client& client);
};

} // namespace rt4

#endif
