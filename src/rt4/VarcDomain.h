#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class VarcDomain : public jvm::JObject {
public:
    static JArray<int> updatedVarcstrs;
    static JArray<int> updatedVarcs;
    static JArray<int> varcs;
    static JArray<Ref<JagString>> varcstrs;
    static int updatedVarcstrsWriterIndex;
    static int updatedVarcsWriterIndex;

    VarcDomain();
    virtual ~VarcDomain();

    static void clinit();
};

} // namespace rt4

#endif
