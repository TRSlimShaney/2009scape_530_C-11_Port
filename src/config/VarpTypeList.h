#ifndef RT4_VARPTYPELIST_H
#define RT4_VARPTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Js5;
class VarpType;

class VarpTypeList {
public:
    static ObjectCache<Ref<VarpType>> types;
    static Ref<Js5> archive;
    static int count;

    static void init(Ref<Js5> varpArchive);
    static Ref<VarpType> get(int id);
    static void clear();
    static void removeOld();
    static void clean();
};

} // namespace rt4

#endif
