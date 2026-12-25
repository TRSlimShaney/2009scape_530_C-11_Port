#ifndef RT4_INVTYPELIST_H
#define RT4_INVTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class InvType;
class Js5;
class LruHashTable;

class InvTypeList : public jvm::JObject {
public:
    static jvm::Ref<LruHashTable> types;
    static jvm::Ref<Js5> archive;

    InvTypeList();
    virtual ~InvTypeList();

    static void init(jvm::Ref<Js5> invArchive);
    static jvm::Ref<InvType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
