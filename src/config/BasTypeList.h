#ifndef RT4_BASTYPELIST_H
#define RT4_BASTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class BasType;
class Js5;

class BasTypeList {
public:
    static ObjectCache<Ref<BasType>> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> js5);
    static Ref<BasType> get(int id);
    static void clear();
    static void clean();
    static void removeOld();
};

} // namespace rt4

#endif
