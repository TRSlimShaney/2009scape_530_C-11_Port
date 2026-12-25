#ifndef RT4_CROSS_H
#define RT4_CROSS_H

#include "jvm/jvm.h"

namespace rt4 {

class Cross : public jvm::JObject {
public:
    static int type;
    static int milliseconds;
    static int y;
    static int x;

    Cross();
    virtual ~Cross();

};

} // namespace rt4

#endif
