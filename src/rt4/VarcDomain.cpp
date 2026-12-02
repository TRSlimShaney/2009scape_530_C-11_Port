// rt4/VarcDomain.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VarcDomain.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VarcDomain ------------------------------------------------------------

jvm::JArray<jint> VarcDomain::updatedVarcstrs;
jvm::JArray<jint> VarcDomain::updatedVarcs;
jvm::JArray<jint> VarcDomain::varcs;
jvm::JArray<jvm::Ref<JagString> > VarcDomain::varcstrs;
jint VarcDomain::updatedVarcstrsWriterIndex = 0;
jint VarcDomain::updatedVarcsWriterIndex = 0;

VarcDomain::VarcDomain() {
}

VarcDomain::~VarcDomain() {
}

// static initializers, in Java's textual order
void VarcDomain::clinit() {
    updatedVarcstrs = jvm::JArray<jint>(32);
    updatedVarcs = jvm::JArray<jint>(32);
    varcs = jvm::JArray<jint>(2000);
    varcstrs = jvm::JArray<jvm::Ref<JagString> >(1000);
}


} // namespace rt4
