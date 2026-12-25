#ifndef RT4_PARAMTYPE_H
#define RT4_PARAMTYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class ParamType : public ConfigType {
public:
    int defaultInt{};
    int type{};
    Text defaultString;

    ParamType();
    virtual ~ParamType();

    bool isString();

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
