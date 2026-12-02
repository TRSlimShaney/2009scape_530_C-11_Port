// rt4/Equipment.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Equipment.h"

#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Equipment -------------------------------------------------------------

jvm::JArray<jint> Equipment::objIds;

Equipment::Equipment() {
}

Equipment::~Equipment() {
}

// client!eh.a (I)V
void Equipment::init() {
    jvm::JArray<jint> ids = jvm::JArray<jint>(ObjTypeList::capacity);
    jint j = 0;
    jint i = 0;
    for (i = 0; i < ObjTypeList::capacity; i++) {
        jvm::Ref<ObjType> type = ObjTypeList::get(i);
        if ((type->manwear >= 0) || (type->womanwear >= 0)) {
            ids[j++] = i;
        }
    }
    Equipment::objIds = jvm::JArray<jint>(j);
    for (i = 0; i < j; i++) {
        Equipment::objIds[i] = ids[i];
    }
}


} // namespace rt4
