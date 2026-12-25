#ifndef RT4_ENUMSTRINGENTRY_H
#define RT4_ENUMSTRINGENTRY_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class JagString;

class EnumStringEntry : public Node {
public:
    jvm::Ref<JagString> value;

    EnumStringEntry(jvm::Ref<JagString> value, int unused);
    virtual ~EnumStringEntry();

};

} // namespace rt4

#endif
