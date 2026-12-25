#ifndef RT4_LOADINGBAR_H
#define RT4_LOADINGBAR_H

#include "jvm/jvm.h"

namespace rt4 {

class Font;

class LoadingBar : public jvm::JObject {
public:
    LoadingBar();
    virtual ~LoadingBar();

    static void render(bool drawBackground, jvm::Ref<Font> font);
};

} // namespace rt4

#endif
