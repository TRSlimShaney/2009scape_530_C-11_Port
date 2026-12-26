#include "config/VarcDomain.h"

#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

UniqueArray<int> VarcDomain::varcs = UniqueArray<int>(2000);
UniqueArray<Text> VarcDomain::varcstrs = UniqueArray<Text>(1000);
UpdateLog VarcDomain::updates;
UpdateLog VarcDomain::stringUpdates;

} // namespace rt4
