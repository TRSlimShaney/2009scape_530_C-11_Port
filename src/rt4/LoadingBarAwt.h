#ifndef RT4_LOADINGBARAWT_H
#define RT4_LOADINGBARAWT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class LoadingBarAwt : public jvm::JObject {
public:
    static Ref<jext::java_awt_FontMetrics> fontMetrics;
    static Ref<jext::java_awt_Image> loadingBar;
    static Ref<jext::java_awt_Font> font;

    LoadingBarAwt();
    virtual ~LoadingBarAwt();

    static void render(Ref<jext::java_awt_Color> color, bool redraw, Ref<JagString> text, int progress);
    static void clear();
};

} // namespace rt4

#endif
