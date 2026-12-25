#ifndef RT4_BASTYPELIST_H
#define RT4_BASTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class BasType;
class Js5;
class SoftLruHashTable;

class BasTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<Js5> archive;

    BasTypeList();
    virtual ~BasTypeList();

    static void init(jvm::Ref<Js5> js5);
    static jvm::Ref<BasType> get(int id);
    static void clear();
    static void clean();
    static void removeSoft();

    static void clinit();
};

} // namespace rt4

#endif
