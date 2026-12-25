#ifndef RT4_PARAMTYPE_H
#define RT4_PARAMTYPE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Buffer;
class JagString;

class ParamType : public SecondaryNode {
public:
    int defaultInt{};
    int type{};
    Ref<JagString> defaultString;

    ParamType();
    virtual ~ParamType();

    void decode(Ref<Buffer> buffer);
    void decode(int opcode, Ref<Buffer> buffer);
    bool isString();
};

} // namespace rt4

#endif
