#ifndef RT4_JS5REQUEST_H
#define RT4_JS5REQUEST_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Js5Request : public SecondaryNode {  // Java abstract class
public:
    bool urgent{};
    bool orphan{};
    std::atomic<bool> incomplete{true};

    Js5Request();
    virtual ~Js5Request();

    virtual int getPercentageComplete() = 0;
    virtual jvm::JArray<int8_t> getData() = 0;
};

} // namespace rt4

#endif
