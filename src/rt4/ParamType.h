#ifndef RT4_PARAMTYPE_H
#define RT4_PARAMTYPE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;

class ParamType : public SecondaryNode {
public:
    int defaultInt{};
    int type{};
    jvm::Ref<JagString> defaultString;

    ParamType();
    virtual ~ParamType();

    void decode(jvm::Ref<Buffer> buffer);
    void decode(int opcode, jvm::Ref<Buffer> buffer);
    bool isString();
};

} // namespace rt4

#endif
