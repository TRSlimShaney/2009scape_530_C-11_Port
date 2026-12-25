#include "rt4/VarcDomain.h"

#include "rt4/JagString.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> VarcDomain::updatedVarcstrs;
jvm::JArray<int> VarcDomain::updatedVarcs;
jvm::JArray<int> VarcDomain::varcs;
jvm::JArray<jvm::Ref<JagString> > VarcDomain::varcstrs;
int VarcDomain::updatedVarcstrsWriterIndex = 0;
int VarcDomain::updatedVarcsWriterIndex = 0;

VarcDomain::VarcDomain() {
}

VarcDomain::~VarcDomain() {
}

// static initializers, in Java's textual order
void VarcDomain::clinit() {
    updatedVarcstrs = jvm::JArray<int>(32);
    updatedVarcs = jvm::JArray<int>(32);
    varcs = jvm::JArray<int>(2000);
    varcstrs = jvm::JArray<jvm::Ref<JagString> >(1000);
}

} // namespace rt4
