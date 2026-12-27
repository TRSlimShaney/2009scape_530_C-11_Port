#ifndef RT4_CLIENTSCRIPTLIST_H
#define RT4_CLIENTSCRIPTLIST_H

#include "core/Object.h"
#include "core/ObjectCache.h"

namespace rt4 {

class ClientScript;

class ClientScriptList {
public:
    ObjectCache<Ref<ClientScript>> scripts{128};

    Ref<ClientScript> get(int id);
    Ref<ClientScript> decode(int id);  // the part of get that reads the cache
};

} // namespace rt4

#endif
