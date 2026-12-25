#ifndef RT4_BROKENINPUTSTREAM_H
#define RT4_BROKENINPUTSTREAM_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class BrokenInputStream : public jext::java_io_InputStream {
public:
    BrokenInputStream();
    virtual ~BrokenInputStream();

    int read();
};

} // namespace rt4

#endif
