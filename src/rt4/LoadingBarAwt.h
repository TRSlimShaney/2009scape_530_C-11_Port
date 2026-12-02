// rt4/LoadingBarAwt.java -> C++11. Hand-ported.
#ifndef RT4_LOADINGBARAWT_H
#define RT4_LOADINGBARAWT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class LoadingBarAwt : public jvm::JObject {  // Java class
public:
    static jvm::Ref<jext::java_awt_FontMetrics> fontMetrics;  // client!tg.a Ljava/awt/FontMetrics;
    static jvm::Ref<jext::java_awt_Image> loadingBar;  // client!lj.y Ljava/awt/Image;
    static jvm::Ref<jext::java_awt_Font> font;  // client!sa.R Ljava/awt/Font;

    LoadingBarAwt();
    virtual ~LoadingBarAwt();

    static void render(jvm::Ref<jext::java_awt_Color> color, jboolean redraw, jvm::Ref<JagString> text, jint progress);  // client!bc.a (Ljava/awt/Color;ZZLclient!na;I)V
    static void clear();  // client!n.a (B)V
};

} // namespace rt4

#endif
