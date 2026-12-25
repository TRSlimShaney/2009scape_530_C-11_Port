#ifndef RT4_FLUTYPELIST_H
#define RT4_FLUTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class FluType;
class Js5;

class FluTypeList {
public:
    static ObjectCache<Ref<FluType>> types;
    static Ref<Js5> archive;

    static Ref<FluType> get(int id);
    static void init(Ref<Js5> fluArchive);
    static void removeOld();
    static void clear();
    static void clean();
};

} // namespace rt4

#endif
