#ifndef RT4_PARAMTYPELIST_H
#define RT4_PARAMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class LruHashTable;
class ParamType;

class ParamTypeList : public jvm::JObject {
public:
    static Ref<LruHashTable> types;
    static Ref<Js5> archive;

    ParamTypeList();
    virtual ~ParamTypeList();

    static void init(Ref<Js5> paramArchive);
    static Ref<ParamType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
