#ifndef RT4_IDKTYPELIST_H
#define RT4_IDKTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class IdkType;
class Js5;

class IdkTypeList {
public:
    static ObjectCache<Ref<IdkType>> types;
    static Ref<Js5> modelsArchive;
    static Ref<Js5> archive;
    static int count;

    static void init(Ref<Js5> modelsJs5, Ref<Js5> idkJs5);
    static Ref<IdkType> get(int id);
    static void removeOld();
    static void clear();
    static void clean();
};

} // namespace rt4

#endif
