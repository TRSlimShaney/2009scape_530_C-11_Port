#ifndef RT4_MSITYPELIST_H
#define RT4_MSITYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class MsiType;
class SoftLruHashTable;

class MsiTypeList : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<SoftLruHashTable> sprites;
    static Ref<Js5> archive;
    static Ref<Js5> spritesArchive;
    static int blueDelta;
    static int greenDelta;
    static int redDelta;

    MsiTypeList();
    virtual ~MsiTypeList();

    static Ref<MsiType> get(int id);
    static void init(Ref<Js5> js5, Ref<Js5> spriteJs5);
    static void clear();
    static void removeSoft();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
