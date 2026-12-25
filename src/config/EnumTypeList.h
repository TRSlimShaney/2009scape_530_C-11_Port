#ifndef RT4_ENUMTYPELIST_H
#define RT4_ENUMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class EnumType;
class Js5;
template <typename T> class LruHashTable;

class EnumTypeList {
public:
    static Ref<LruHashTable<EnumType>> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> js5);
    static Ref<EnumType> get(int id);
    static int getFileId(int id);
    static int getGroupId(int id);

    static void clinit();
};

} // namespace rt4

#endif
