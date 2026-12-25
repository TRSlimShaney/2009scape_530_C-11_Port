#include "rt4/VarbitTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/VarbitType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> VarbitTypeList::types;
Ref<Js5> VarbitTypeList::archive;

VarbitTypeList::VarbitTypeList() {
}

VarbitTypeList::~VarbitTypeList() {
}

void VarbitTypeList::init(Ref<Js5> varbitArchive) {
    archive = varbitArchive;
}

Ref<VarbitType> VarbitTypeList::get(int id) {
    Ref<VarbitType> varbit = jcast<VarbitType>(types->get((int64_t)id));
    if (varbit != nullptr) {
        return varbit;
    }
    JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    varbit = jnew<VarbitType>();
    if (data != nullptr) {
        varbit->decode(jnew<Buffer>(data));
    }
    types->put(varbit, (int64_t)id);
    return varbit;
}

void VarbitTypeList::clean() {
    types->clean(5);
}

void VarbitTypeList::removeSoft() {
    types->removeSoft();
}

void VarbitTypeList::clear() {
    types->clear();
}

int VarbitTypeList::getFileId(int id) {
    return id & 0x3FF;
}

int VarbitTypeList::getGroupId(int id) {
    return jvm::iushr(id, 10);
}

// static initializers, in Java's textual order
void VarbitTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
