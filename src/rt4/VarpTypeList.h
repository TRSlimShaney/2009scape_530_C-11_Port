#ifndef RT4_VARPTYPELIST_H
#define RT4_VARPTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class SoftLruHashTable;
class VarpType;

class VarpTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<Js5> archive;
    static int count;

    VarpTypeList();
    virtual ~VarpTypeList();

    static void init(jvm::Ref<Js5> varpArchive);
    static jvm::Ref<VarpType> get(int id);
    static void clear();
    static void removeSoft();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
