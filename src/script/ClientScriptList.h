#ifndef RT4_CLIENTSCRIPTLIST_H
#define RT4_CLIENTSCRIPTLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class ClientScript;
template <typename T> class LruHashTable;

class ClientScriptList {
public:
    static Ref<LruHashTable<ClientScript>> scripts;

    static Ref<ClientScript> get(int id);
    static Ref<ClientScript> decode(int id);  // the part of get that reads the cache

    static void clinit();
};

} // namespace rt4

#endif
