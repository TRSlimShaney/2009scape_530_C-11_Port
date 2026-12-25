#ifndef RT4_ENUMSTRINGENTRY_H
#define RT4_ENUMSTRINGENTRY_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class EnumStringEntry : public Node {
public:
    Text value;

    EnumStringEntry(Text value, int unused);
    virtual ~EnumStringEntry();
};

} // namespace rt4

#endif
