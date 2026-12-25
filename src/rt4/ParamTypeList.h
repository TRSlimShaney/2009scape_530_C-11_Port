#ifndef RT4_PARAMTYPELIST_H
#define RT4_PARAMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class LruHashTable;
class ParamType;

class ParamTypeList : public jvm::JObject {
public:
    static jvm::Ref<LruHashTable> types;
    static jvm::Ref<Js5> archive;

    ParamTypeList();
    virtual ~ParamTypeList();

    static void init(jvm::Ref<Js5> paramArchive);
    static jvm::Ref<ParamType> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
