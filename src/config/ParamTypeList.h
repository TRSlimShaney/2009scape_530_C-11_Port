#ifndef RT4_PARAMTYPELIST_H
#define RT4_PARAMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
template <typename T> class LruHashTable;
class ParamType;

class ParamTypeList {
public:
    static Ref<LruHashTable<ParamType>> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> paramArchive);
    static Ref<ParamType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
