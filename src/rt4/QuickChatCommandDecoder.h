#ifndef RT4_QUICKCHATCOMMANDDECODER_H
#define RT4_QUICKCHATCOMMANDDECODER_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class QuickChatCommandDecoder : public virtual jvm::JObject {
public:
    virtual ~QuickChatCommandDecoder();

    virtual jvm::Ref<JagString> decode(int commandId, jvm::JArray<int> args, int64_t value) = 0;
};

} // namespace rt4

#endif
