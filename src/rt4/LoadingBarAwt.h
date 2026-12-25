#ifndef RT4_LOADINGBARAWT_H
#define RT4_LOADINGBARAWT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class LoadingBarAwt : public jvm::JObject {
public:
    static jvm::Ref<jext::java_awt_FontMetrics> fontMetrics;
    static jvm::Ref<jext::java_awt_Image> loadingBar;
    static jvm::Ref<jext::java_awt_Font> font;

    LoadingBarAwt();
    virtual ~LoadingBarAwt();

    static void render(jvm::Ref<jext::java_awt_Color> color, bool redraw, jvm::Ref<JagString> text, int progress);
    static void clear();
};

} // namespace rt4

#endif
