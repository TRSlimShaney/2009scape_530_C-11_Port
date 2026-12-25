#ifndef RT4_STRUCTTYPE_H
#define RT4_STRUCTTYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "config/ConfigType.h"
#include "config/ParamTable.h"

namespace rt4 {

class Buffer;

class StructType : public ConfigType {
public:
    ParamTable params;

    StructType();
    virtual ~StructType();

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
