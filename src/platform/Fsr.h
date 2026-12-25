// Sharper textures up close: FSR 1 (AMD's EASU, an edge-following upscale, then RCAS, a sharpening)
// makes a texture 2 or 4 times its size. An addition of this port, off unless chosen, so the HD
// renderer draws what Java's does. The passes follow slim_platform's fsr.c (MIT), on the processor.
#ifndef RT4_PLATFORM_FSR_H
#define RT4_PLATFORM_FSR_H

#include "jvm/jvm.h"
#include "platform/jgl.h"

namespace platform {

class Fsr {
public:
    // rgba (size x size) at scale (2 or 4) times its width and height. For any thread.
    static jvm::JArray<jbyte> enlarge(const jvm::JArray<jbyte>& rgba, jint size, jint scale, bool wrapS, bool wrapT);

    // Gives the bound, still empty 2D texture its storage and images: the larger one, and below it
    // rgba itself with its mipmaps, levels of them, as Java has. A texture seen from further away than
    // its own size thus looks the same as without this.
    static void upload(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl, const jvm::JArray<jbyte>& rgba, jint size, jint levels,
                       const jvm::JArray<jbyte>& large, jint scale);
};

} // namespace platform

#endif
