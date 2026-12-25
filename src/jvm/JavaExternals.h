// Stand-ins for the Java library types that the game still mentions but gets nothing from. They go as
// the code that mentions them is rewritten.
#ifndef RT4_GEN_JAVAEXTERNALS_H
#define RT4_GEN_JAVAEXTERNALS_H

#include "jvm/jvm.h"
#include "platform/jext.h"

namespace jext {

class com_jogamp_nativewindow_awt_JAWTWindow : public virtual jvm::JObject {};
class java_applet_AppletContext : public virtual jvm::JObject {};
class java_awt_DisplayMode : public virtual jvm::JObject {};
class java_awt_EventQueue : public virtual jvm::JObject {};
class java_awt_GraphicsDevice : public virtual jvm::JObject {};
class java_awt_Image : public virtual jvm::JObject {};
class java_awt_Robot : public virtual jvm::JObject {};
class java_awt_image_ColorModel : public virtual jvm::JObject {};
class java_awt_image_ImageConsumer : public virtual jvm::JObject {};
class java_awt_image_ImageObserver : public virtual jvm::JObject {};
class java_awt_image_ImageProducer : public virtual jvm::JObject {};
class java_lang_Class : public virtual jvm::JObject {};
class java_lang_RuntimeException : public virtual jvm::JObject {};
class java_lang_reflect_Method : public virtual jvm::JObject {};
class java_net_URL : public virtual jvm::JObject {};

} // namespace jext

#endif
