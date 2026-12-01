// rt4/VarbitTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VarbitTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/VarbitType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VarbitTypeList --------------------------------------------------------

jvm::Ref<SoftLruHashTable> VarbitTypeList::types;
jvm::Ref<Js5> VarbitTypeList::archive;

VarbitTypeList::VarbitTypeList() {
}

VarbitTypeList::~VarbitTypeList() {
}

// client!og.a (Lclient!ve;I)V
void VarbitTypeList::init(jvm::Ref<Js5> varbitArchive) {
    VarbitTypeList::archive = varbitArchive;
}

// client!jl.a (IB)Lclient!kk;
jvm::Ref<VarbitType> VarbitTypeList::get(jint id) {
    jvm::Ref<VarbitType> varbit = jvm::jcast<VarbitType>(VarbitTypeList::types->get((jlong)id));
    if (varbit != nullptr) {
        return varbit;
    }
    jvm::JArray<jbyte> data = VarbitTypeList::archive->fetchFile(VarbitTypeList::getGroupId(id), VarbitTypeList::getFileId(id));
    varbit = jvm::jnew<VarbitType>();
    if (data != nullptr) {
        varbit->decode(jvm::jnew<Buffer>(data));
    }
    VarbitTypeList::types->put(varbit, (jlong)id);
    return varbit;
}

// client!wa.d (BI)V
void VarbitTypeList::clean() {
    VarbitTypeList::types->clean(5);
}

// client!gd.a (I)V
void VarbitTypeList::removeSoft() {
    VarbitTypeList::types->removeSoft();
}

// client!ec.b (I)V
void VarbitTypeList::clear() {
    VarbitTypeList::types->clear();
}

// client!wf.a (II)I
jint VarbitTypeList::getFileId(jint id) {
    return id & 0x3FF;
}

// client!uj.a (II)I
jint VarbitTypeList::getGroupId(jint id) {
    return jvm::iushr(id, 10);
}

// static initializers, in Java's textual order
void VarbitTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
