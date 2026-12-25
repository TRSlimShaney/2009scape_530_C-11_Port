#ifndef RT4_ENUMTYPELIST_H
#define RT4_ENUMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class EnumType;
class Js5;
class LruHashTable;

class EnumTypeList : public jvm::JObject {
public:
    static jvm::Ref<LruHashTable> types;
    static jvm::Ref<Js5> archive;

    EnumTypeList();
    virtual ~EnumTypeList();

    static void init(jvm::Ref<Js5> js5);
    static jvm::Ref<EnumType> get(int id);
    static int getFileId(int id);
    static int getGroupId(int id);

    static void clinit();
};

} // namespace rt4

#endif
