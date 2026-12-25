#ifndef RT4_STRUCTTYPELIST_H
#define RT4_STRUCTTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class LruHashTable;
class StructType;

class StructTypeList : public jvm::JObject {
public:
    static Ref<LruHashTable> types;
    static Ref<Js5> archive;

    StructTypeList();
    virtual ~StructTypeList();

    static void init(Ref<Js5> js5);
    static Ref<StructType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
