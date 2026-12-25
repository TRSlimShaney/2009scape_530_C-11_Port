#ifndef RT4_JS5QUICKCHATCOMMANDDECODER_H
#define RT4_JS5QUICKCHATCOMMANDDECODER_H

#include "jvm/jvm.h"
#include "rt4/QuickChatCommandDecoder.h"

namespace rt4 {

class JagString;

class Js5QuickChatCommandDecoder : public QuickChatCommandDecoder {
public:
    Js5QuickChatCommandDecoder();
    virtual ~Js5QuickChatCommandDecoder();

    virtual jvm::Ref<JagString> decode(int command, jvm::JArray<int> params, int64_t value) override;
};

} // namespace rt4

#endif
