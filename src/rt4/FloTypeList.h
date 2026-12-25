#ifndef RT4_FLOTYPELIST_H
#define RT4_FLOTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class FloType;
class Js5;
class SoftLruHashTable;

class FloTypeList : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> types;
    static int capacity;
    static Ref<Js5> archive;

    FloTypeList();
    virtual ~FloTypeList();

    static void init(Ref<Js5> floArchive);
    static Ref<FloType> get(int id);
    static void removeSoft();
    static void clear();
    static void clean();

    static void clinit();
};

} // namespace rt4

#endif
