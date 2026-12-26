#ifndef RT4_GLRENDERER_H
#define RT4_GLRENDERER_H

#include "core/Object.h"
#include "platform/OpenGL.h"

namespace jext { class java_awt_Canvas; }

namespace rt4 {

// The HD renderer: its window's OpenGL context, and the state of OpenGL that the rest shares. What is set
// here is only sent to OpenGL when it changes.
class GlRenderer {
public:
    static bool enabled;

    // The canvas's size
    static int canvasWidth, canvasHeight;
    static void setCanvasSize(int width, int height);
    // A part of the canvas as glViewport takes it: in the window's pixels, y up.
    struct WindowArea { int x, y, width, height; };
    static WindowArea windowArea(int x, int y, int width, int height);

    // What the graphics card can do; after init
    static int maxTextureUnits;
    static bool arbVboSupported, arbMultisampleSupported, arbTextureCubeMapSupported, arbVertexProgramSupported, extTexture3dSupported;

    // enabled says whether it worked.
    static void init(const Ref<jext::java_awt_Canvas>& canvas, int samples);
    static void tryContext(const Ref<jext::java_awt_Canvas>& canvas);  // makes a context and drops it
    static void quit();
    // The parts of init, for a context made elsewhere
    static bool checkContext();  // false if it can't do what is needed
    static void createTextures();
    static void initState();

    static void swapBuffers();
    static void copyFrontToBack();
    static void clearColorAndDepthBuffers(int rgb);
    static void clearDepthBuffer();
    static void antiAliasViewport();  // not in Java: SMAA over the viewport (platform/Smaa.h)

    // Views. For pictures 0, 0 is the canvas's lower left corner.
    static void begin2DReplace();   // pictures as they are
    static void begin2DModulate();  // times the color
    static void begin2DNoTexture();
    // The scene at x, y on the canvas, seen from 0, 0, 0; the middle is at centerX, centerY. Angles in degrees.
    static void setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitch, float yaw, int scaleX, int scaleY);
    static void setFullscreenCamera(int centerX, int centerY, int scaleX, int scaleY);
    static void setupModelPreview(int centerX, int centerY, int zoom, int depthOffset, int scaleX, int scaleY);

    // Things in the scene are drawn as if they were closer by bias, at that distance.
    static void setDepthBias(float distance, float bias);
    static void setDepthLayer(float layer);
    static float getDepthBias() { return depthBias_; }
    static float getDepthBiasDistance() { return biasDistance_; }

    static void setLightingEnabled(bool enabled);
    static void setNormalArrayEnabled(bool enabled);
    static void normalArrayChanged(bool enabled) { normalArray_ = enabled; }  // by something else
    static void restoreLighting();  // as the settings say
    static void setFogEnabled(bool enabled);
    static void setDepthTestEnabled(bool enabled);
    static void enableDepthMask() { glDepthMask(true); }
    static void disableDepthMask() { glDepthMask(false); }

    static int defaultTextureId;  // one white pixel
    static void setTextureId(int id);  // -1 for none
    // GL_MODULATE, GL_REPLACE...: how the texture and the color are combined
    static void setColorCombine(GLenum mode);
    static void setAlphaCombine(GLenum mode);
    static void translateTextureMatrix(float x, float y, float z);
    static void resetTextureMatrix();

    static int animationClock;  // for what moves

private:
    static void begin2D();
    static void setViewport(int x, int y, int width, int height);  // y up
    static void setCapability(GLenum capability, bool& now, bool enabled);

    static bool lighting_, fog_, depthTest_, normalArray_, textureMoved_, flat_;
    static int textureId_;
    static GLenum colorCombine_, alphaCombine_;
    static WindowArea viewport_;  // in the canvas's pixels
    static float biasDistance_, depthBias_;
};

} // namespace rt4

#endif
