#ifndef RT4_CLIENTSCRIPTLIST_H
#define RT4_CLIENTSCRIPTLIST_H

#include "core/Object.h"
#include "core/ObjectCache.h"

namespace rt4 {

class ClientScript;

class ClientScriptList {
public:
    static ObjectCache<Ref<ClientScript>> scripts;

    static Ref<ClientScript> get(int id);
    static Ref<ClientScript> decode(int id);  // the part of get that reads the cache
};

} // namespace rt4

#endif
