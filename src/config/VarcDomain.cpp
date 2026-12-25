#include "config/VarcDomain.h"

#include "core/JagString.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> VarcDomain::updatedVarcstrs;
JArray<int> VarcDomain::updatedVarcs;
JArray<int> VarcDomain::varcs;
JArray<Ref<JagString>> VarcDomain::varcstrs;
int VarcDomain::updatedVarcstrsWriterIndex = 0;
int VarcDomain::updatedVarcsWriterIndex = 0;

void VarcDomain::clinit() {
    updatedVarcstrs = JArray<int>(32);
    updatedVarcs = JArray<int>(32);
    varcs = JArray<int>(2000);
    varcstrs = JArray<Ref<JagString>>(1000);
}

} // namespace rt4
