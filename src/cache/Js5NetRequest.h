#ifndef RT4_JS5NETREQUEST_H
#define RT4_JS5NETREQUEST_H

#include "jvm/jvm.h"
#include "cache/Js5Request.h"

namespace rt4 {

class Buffer;

class Js5NetRequest : public Js5Request {
public:
    int8_t trailerLen{};
    int blockPosition{};
    Ref<Buffer> buffer;

    Js5NetRequest();
    virtual ~Js5NetRequest();

    virtual int getPercentageComplete() override;
    virtual JArray<int8_t> getData() override;
};

} // namespace rt4

#endif
