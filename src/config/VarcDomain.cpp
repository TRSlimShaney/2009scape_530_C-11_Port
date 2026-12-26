#include "config/VarcDomain.h"

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

Array<int> VarcDomain::varcs = Array<int>(2000);
Array<Text> VarcDomain::varcstrs = Array<Text>(1000);
UpdateLog VarcDomain::updates;
UpdateLog VarcDomain::stringUpdates;

} // namespace rt4
