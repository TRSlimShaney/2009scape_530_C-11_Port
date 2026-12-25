#ifndef RT4_CLIENTSCRIPTLIST_H
#define RT4_CLIENTSCRIPTLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class ClientScript;
class LruHashTable;

class ClientScriptList : public jvm::JObject {
public:
    static Ref<LruHashTable> scripts;

    ClientScriptList();
    virtual ~ClientScriptList();

    static Ref<ClientScript> get(int id);
    static Ref<ClientScript> decode(int id);  // the part of get that reads the cache

    static void clinit();
};

} // namespace rt4

#endif
