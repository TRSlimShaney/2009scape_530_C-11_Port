#ifndef RT4_JS5RESOURCEPROVIDER_H
#define RT4_JS5RESOURCEPROVIDER_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5Index;

class Js5ResourceProvider : public jvm::JObject {  // Java abstract class
public:
    Js5ResourceProvider();
    virtual ~Js5ResourceProvider();

    virtual jvm::Ref<Js5Index> fetchIndex() = 0;
    virtual void prefetchGroup(int group) = 0;
    virtual int getPercentageComplete(int group) = 0;
    virtual jvm::JArray<int8_t> fetchGroup(int group) = 0;
};

} // namespace rt4

#endif
