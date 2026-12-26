#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "config/UpdateLog.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class VarcDomain {
public:
    static UniqueArray<int> varcs;
    static UniqueArray<Text> varcstrs;
    static UpdateLog updates;        // of varcs
    static UpdateLog stringUpdates;  // of varcstrs
};

} // namespace rt4

#endif
