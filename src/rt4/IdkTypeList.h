#ifndef RT4_IDKTYPELIST_H
#define RT4_IDKTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class IdkType;
class Js5;
class SoftLruHashTable;

class IdkTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<Js5> modelsArchive;
    static jvm::Ref<Js5> archive;
    static int count;

    IdkTypeList();
    virtual ~IdkTypeList();

    static void init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> idkJs5);
    static jvm::Ref<IdkType> get(int id);
    static void removeSoft();
    static void clear();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
