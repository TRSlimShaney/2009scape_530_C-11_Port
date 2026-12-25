#include "rt4/Equipment.h"

#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> Equipment::objIds;

Equipment::Equipment() {
}

Equipment::~Equipment() {
}

void Equipment::init() {
    jvm::JArray<int> ids = jvm::JArray<int>(ObjTypeList::capacity);
    int j = 0;
    int i = 0;
    for (i = 0; i < ObjTypeList::capacity; i++) {
        jvm::Ref<ObjType> type = ObjTypeList::get(i);
        if ((type->manwear >= 0) || (type->womanwear >= 0)) {
            ids[j++] = i;
        }
    }
    objIds = jvm::JArray<int>(j);
    for (i = 0; i < j; i++) {
        objIds[i] = ids[i];
    }
}

} // namespace rt4
