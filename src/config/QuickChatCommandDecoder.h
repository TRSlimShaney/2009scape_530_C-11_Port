#ifndef RT4_QUICKCHATCOMMANDDECODER_H
#define RT4_QUICKCHATCOMMANDDECODER_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class QuickChatCommandDecoder : public virtual jvm::JObject {
public:
    virtual Text decode(int commandId, JArray<int> args, int64_t value) = 0;
};

} // namespace rt4

#endif
