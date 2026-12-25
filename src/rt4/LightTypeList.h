#ifndef RT4_LIGHTTYPELIST_H
#define RT4_LIGHTTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class LightType;
class SoftLruHashTable;

class LightTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<Js5> archive;

    LightTypeList();
    virtual ~LightTypeList();

    static void init(jvm::Ref<Js5> js5);
    static jvm::Ref<LightType> get(int id);
    static void clean();
    static void clear();
    static void removeSoft();

    static void clinit();
};

} // namespace rt4

#endif
