#ifndef RT4_INVTYPELIST_H
#define RT4_INVTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class InvType;
class Js5;
template <typename T> class LruHashTable;

class InvTypeList {
public:
    static Ref<LruHashTable<InvType>> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> invArchive);
    static Ref<InvType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
