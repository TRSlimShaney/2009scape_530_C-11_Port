#ifndef RT4_FLOTYPELIST_H
#define RT4_FLOTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class FloType;
class Js5;

class FloTypeList {
public:
    static ObjectCache<Ref<FloType>> types;
    static int capacity;
    static Ref<Js5> archive;

    static void init(Ref<Js5> floArchive);
    static Ref<FloType> get(int id);
    static void removeOld();
    static void clear();
    static void clean();
};

} // namespace rt4

#endif
