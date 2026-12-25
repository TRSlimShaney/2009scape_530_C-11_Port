#include "config/VarcDomain.h"

#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> VarcDomain::updatedVarcstrs = JArray<int>(32);
JArray<int> VarcDomain::updatedVarcs = JArray<int>(32);
JArray<int> VarcDomain::varcs = JArray<int>(2000);
JArray<Text> VarcDomain::varcstrs = JArray<Text>(1000);
int VarcDomain::updatedVarcstrsWriterIndex = 0;
int VarcDomain::updatedVarcsWriterIndex = 0;

} // namespace rt4
