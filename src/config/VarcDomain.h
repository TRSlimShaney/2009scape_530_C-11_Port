#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "config/UpdateLog.h"
#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class VarcDomain {
public:
    static Array<int> varcs;
    static Array<Text> varcstrs;
    static UpdateLog updates;        // of varcs
    static UpdateLog stringUpdates;  // of varcstrs
};

} // namespace rt4

#endif
