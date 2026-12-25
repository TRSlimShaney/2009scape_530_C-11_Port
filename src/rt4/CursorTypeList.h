#ifndef RT4_CURSORTYPELIST_H
#define RT4_CURSORTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class CursorType;
class Js5;
class SoftLruHashTable;

class CursorTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<SoftLruHashTable> sprites;
    static jvm::Ref<Js5> archive;
    static jvm::Ref<Js5> spritesArchive;

    CursorTypeList();
    virtual ~CursorTypeList();

    static void init(jvm::Ref<Js5> cursorArchive, jvm::Ref<Js5> spriteArchive);
    static jvm::Ref<CursorType> get(int id);
    static void clear();
    static void clean();
    static void removeSoft();

    static void clinit();
};

} // namespace rt4

#endif
