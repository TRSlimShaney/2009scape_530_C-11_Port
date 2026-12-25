#ifndef RT4_BROKENOUTPUTSTREAM_H
#define RT4_BROKENOUTPUTSTREAM_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class BrokenOutputStream : public jext::java_io_OutputStream {
public:
    BrokenOutputStream();
    virtual ~BrokenOutputStream();

    void write(int b);
};

} // namespace rt4

#endif
