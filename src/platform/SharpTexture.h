// Sharp-bilinear drawing of the HD renderer's sprites and text when the HUD is enlarged. Not in Java,
// whose sprites are drawn with the nearest texel: right at their own size, uneven at any other.
//
// Between begin and end, fixed-function quads textured on unit 0 (GL_TEXTURE_2D) show each texel with
// an edge as wide as one pixel of the window, whatever the size or angle. It needs GLSL 1.30; without
// it begin does nothing and the quads are drawn as they would have been.
#ifndef RT4_PLATFORM_SHARPTEXTURE_H
#define RT4_PLATFORM_SHARPTEXTURE_H

#include "jvm/jvm.h"
#include "platform/jgl.h"

namespace platform {

class SharpTexture {
public:
    enum Flags {
        TINT = 1,  // times the current colour; else the texture alone
        MASK = 2,  // times the alpha of unit 1's texture
        TILE = 4,  // the part repeats
    };
    // The part of the texture drawn, in texels: those beside it stay out of its edges.
    static bool begin(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl, jint left, jint top, jint width, jint height, int flags);
    static void end();
};

} // namespace platform

#endif
