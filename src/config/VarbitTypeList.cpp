#include "config/VarbitTypeList.h"

#include "cache/Js5.h"
#include "config/VarbitType.h"
#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<VarbitType>> VarbitTypeList::types(64);
Ref<Js5> VarbitTypeList::archive;

void VarbitTypeList::init(Ref<Js5> varbitArchive) {
    archive = varbitArchive;
}

Ref<VarbitType> VarbitTypeList::get(int id) {
    Ref<VarbitType> varbit = types.get((int64_t)id);
    if (varbit != nullptr) {
        return varbit;
    }
    JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    varbit = jnew<VarbitType>();
    if (data != nullptr) {
        varbit->decode(jnew<Buffer>(data));
    }
    types.put(varbit, (int64_t)id);
    return varbit;
}

void VarbitTypeList::clean() {
    types.clean(5);
}

void VarbitTypeList::removeOld() {
    types.removeOld();
}

void VarbitTypeList::clear() {
    types.clear();
}

int VarbitTypeList::getFileId(int id) {
    return id & 0x3FF;
}

int VarbitTypeList::getGroupId(int id) {
    return jvm::iushr(id, 10);
}

} // namespace rt4
