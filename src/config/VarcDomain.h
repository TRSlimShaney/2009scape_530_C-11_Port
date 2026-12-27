#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "config/UpdateLog.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class VarcDomain {
public:
    UniqueArray<int> varcs = UniqueArray<int>(2000);
    UniqueArray<Text> varcstrs = UniqueArray<Text>(1000);
    UpdateLog updates;        // of varcs
    UpdateLog stringUpdates;  // of varcstrs
};

} // namespace rt4

#endif
