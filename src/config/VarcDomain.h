#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class VarcDomain {
public:
    static JArray<int> updatedVarcstrs;
    static JArray<int> updatedVarcs;
    static JArray<int> varcs;
    static JArray<Text> varcstrs;
    static int updatedVarcstrsWriterIndex;
    static int updatedVarcsWriterIndex;

    static void clinit();
};

} // namespace rt4

#endif
