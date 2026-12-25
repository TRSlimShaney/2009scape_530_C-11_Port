#include "config/VarcDomain.h"

#include "core/Text.h"

namespace rt4 {

JArray<int> VarcDomain::varcs = JArray<int>(2000);
JArray<Text> VarcDomain::varcstrs = JArray<Text>(1000);
UpdateLog VarcDomain::updates;
UpdateLog VarcDomain::stringUpdates;

} // namespace rt4
