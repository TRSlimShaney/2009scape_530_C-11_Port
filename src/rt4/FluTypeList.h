#ifndef RT4_FLUTYPELIST_H
#define RT4_FLUTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class FluType;
class Js5;
class SoftLruHashTable;

class FluTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<Js5> archive;

    FluTypeList();
    virtual ~FluTypeList();

    static jvm::Ref<FluType> get(int id);
    static void init(jvm::Ref<Js5> fluArchive);
    static void removeSoft();
    static void clear();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
