#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "config/UpdateLog.h"
#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class VarcDomain {
public:
    static JArray<int> varcs;
    static JArray<Text> varcstrs;
    static UpdateLog updates;        // of varcs
    static UpdateLog stringUpdates;  // of varcstrs
};

} // namespace rt4

#endif
