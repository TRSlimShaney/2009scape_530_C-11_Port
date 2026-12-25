#ifndef RT4_MSITYPELIST_H
#define RT4_MSITYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class MsiType;
class SoftLruHashTable;

class MsiTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<SoftLruHashTable> sprites;
    static jvm::Ref<Js5> archive;
    static jvm::Ref<Js5> spritesArchive;
    static int blueDelta;
    static int greenDelta;
    static int redDelta;

    MsiTypeList();
    virtual ~MsiTypeList();

    static jvm::Ref<MsiType> get(int id);
    static void init(jvm::Ref<Js5> js5, jvm::Ref<Js5> spriteJs5);
    static void clear();
    static void removeSoft();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
