#ifndef RT4_VARCDOMAIN_H
#define RT4_VARCDOMAIN_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class VarcDomain : public jvm::JObject {
public:
    static jvm::JArray<int> updatedVarcstrs;
    static jvm::JArray<int> updatedVarcs;
    static jvm::JArray<int> varcs;
    static jvm::JArray<jvm::Ref<JagString> > varcstrs;
    static int updatedVarcstrsWriterIndex;
    static int updatedVarcsWriterIndex;

    VarcDomain();
    virtual ~VarcDomain();

    static void clinit();
};

} // namespace rt4

#endif
