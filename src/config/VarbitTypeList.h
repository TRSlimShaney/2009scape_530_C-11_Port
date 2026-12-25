#ifndef RT4_VARBITTYPELIST_H
#define RT4_VARBITTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class SoftLruHashTable;
class VarbitType;

class VarbitTypeList {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> varbitArchive);
    static Ref<VarbitType> get(int id);
    static void clean();
    static void removeSoft();
    static void clear();
    static int getFileId(int id);
    static int getGroupId(int id);

    static void clinit();
};

} // namespace rt4

#endif
