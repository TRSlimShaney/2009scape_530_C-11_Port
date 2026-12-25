#ifndef RT4_OVERHEADCHAT_H
#define RT4_OVERHEADCHAT_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class OverheadChat : public jvm::JObject {
public:
    static jvm::JArray<int> COLORS;
    static constexpr int CAPACITY = 50;
    static jvm::JArray<int> textHalfWidths;
    static jvm::JArray<int> textHeights;
    static jvm::JArray<int> effects;
    static jvm::JArray<int> loops;
    static jvm::JArray<int> colors;
    static jvm::JArray<int> screenY;
    static jvm::JArray<int> screenX;
    static jvm::JArray<jvm::Ref<JagString> > messages;
    static int size;

    OverheadChat();
    virtual ~OverheadChat();

    static void loop();

    static void clinit();
};

} // namespace rt4

#endif
