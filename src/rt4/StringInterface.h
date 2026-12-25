#ifndef RT4_STRINGINTERFACE_H
#define RT4_STRINGINTERFACE_H

#include "jvm/jvm.h"

namespace rt4 {

class StringInterface : public virtual jvm::JObject {
public:
    virtual ~StringInterface();

};

} // namespace rt4

#endif
