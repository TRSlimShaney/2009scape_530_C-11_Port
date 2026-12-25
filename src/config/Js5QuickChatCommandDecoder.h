#ifndef RT4_JS5QUICKCHATCOMMANDDECODER_H
#define RT4_JS5QUICKCHATCOMMANDDECODER_H

#include "jvm/jvm.h"
#include "config/QuickChatCommandDecoder.h"

namespace rt4 {

class JagString;

class Js5QuickChatCommandDecoder : public QuickChatCommandDecoder {
public:
    virtual Ref<JagString> decode(int command, JArray<int> params, int64_t value) override;
};

} // namespace rt4

#endif
