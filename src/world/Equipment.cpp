#include "world/Equipment.h"

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> Equipment::objIds;

void Equipment::init() {
    JArray<int> ids = JArray<int>(ObjTypeList::capacity);
    int j = 0;
    int i = 0;
    for (i = 0; i < ObjTypeList::capacity; i++) {
        Ref<ObjType> type = ObjTypeList::get(i);
        if ((type->manwear >= 0) || (type->womanwear >= 0)) {
            ids[j++] = i;
        }
    }
    objIds = JArray<int>(j);
    for (i = 0; i < j; i++) {
        objIds[i] = ids[i];
    }
}

} // namespace rt4
