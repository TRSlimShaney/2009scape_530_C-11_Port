#ifndef RT4_VARPTYPELIST_H
#define RT4_VARPTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class SoftLruHashTable;
class VarpType;

class VarpTypeList {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<Js5> archive;
    static int count;

    static void init(Ref<Js5> varpArchive);
    static Ref<VarpType> get(int id);
    static void clear();
    static void removeSoft();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
