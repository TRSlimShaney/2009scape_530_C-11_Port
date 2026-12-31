#ifndef RT4_GLRENDERER_H
#define RT4_GLRENDERER_H

#include <memory>
#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Object.h"
#include "platform/OpenGL.h"

namespace platform { class Window; }

namespace rt4 {

class Client;

// The HD renderer: its window's OpenGL context, and the state of OpenGL that the rest shares. What is set
// here is only sent to OpenGL when it changes.
class GlSprite;

class GlRenderer {
    Client& client_;

public:
    explicit GlRenderer(Client& client);
    ~GlRenderer();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only GlRenderer.cpp knows

    bool enabled = false;
    std::vector<int> solidIndices, seeThroughIndices;  // while a GlTile is drawn
    Ref<GlSprite> lineMask;     // over the lines of text that are drawn, or null
    Array<int> scrolledPixels;  // while a texture moves on
    Array<int8_t> scrolledPlaces;  // the same for one of Texels' places
    int64_t buffersMade = 0;    // all by the thread that draws
    bool streamsFromCard = false;  // buffers for models that are animated are on the graphics card

    // The canvas's size
    int canvasWidth = 0, canvasHeight = 0;
    void setCanvasSize(int width, int height);
    // A part of the canvas as glViewport takes it: in the window's pixels, y up.
    struct WindowArea { int x, y, width, height; };
    WindowArea windowArea(int x, int y, int width, int height);

    // What the graphics card can do; after init
    int maxTextureUnits = 0;
    bool arbVboSupported = false, arbMultisampleSupported = false, arbTextureCubeMapSupported = false, arbVertexProgramSupported = false, extTexture3dSupported = false;

    // enabled says whether it worked.
    void init(platform::Window& window, int samples);
    void tryContext(platform::Window& window);  // makes a context and drops it
    void quit();
    // The parts of init, for a context made elsewhere
    bool checkContext();  // false if it can't do what is needed
    void createTextures();
    void initState();

    void swapBuffers();
    void copyFrontToBack();
    void clearColorAndDepthBuffers(int rgb);
    void clearDepthBuffer();
    void antiAliasViewport();  // not in the original: SMAA over the viewport (platform/Smaa.h)

    // Views. For pictures 0, 0 is the canvas's lower left corner.
    void begin2DReplace();   // pictures as they are
    void begin2DModulate();  // times the color
    void begin2DNoTexture();
    // The scene at x, y on the canvas, seen from 0, 0, 0; the middle is at centerX, centerY. Angles in degrees.
    void setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitch, float yaw, int scaleX, int scaleY, int farthest);
    void setFullscreenCamera(int centerX, int centerY, int scaleX, int scaleY);
    void setupModelPreview(int centerX, int centerY, int zoom, int depthOffset, int scaleX, int scaleY);

    // Things in the scene are drawn as if they were closer by bias, at that distance.
    void setDepthBias(float distance, float bias);
    void setDepthLayer(float layer);
    float getDepthBias() { return depthBias_; }
    float getDepthBiasDistance() { return biasDistance_; }

    void setLightingEnabled(bool enabled);
    void setNormalArrayEnabled(bool enabled);
    void normalArrayChanged(bool enabled) { normalArray_ = enabled; }  // by something else
    void restoreLighting();  // as the settings say
    void setFogEnabled(bool enabled);
    void setDepthTestEnabled(bool enabled);
    void enableDepthMask() { glDepthMask(true); }
    void disableDepthMask() { glDepthMask(false); }

    int defaultTextureId = 0;  // one white pixel
    void setTextureId(int id);  // -1 for none
    // GL_MODULATE, GL_REPLACE...: how the texture and the color are combined
    void setColorCombine(GLenum mode);
    void setAlphaCombine(GLenum mode);
    void translateTextureMatrix(float x, float y, float z);
    void resetTextureMatrix();

    int animationClock = 0;  // for what moves

private:
    void begin2D();
    void setViewport(int x, int y, int width, int height);  // y up
    void setCapability(GLenum capability, bool& now, bool enabled);

    bool lighting_ = true, fog_ = true, depthTest_ = true, normalArray_ = true, textureMoved_ = false, flat_ = false;
    int textureId_ = -1;
    GLenum colorCombine_ = GL_MODULATE, alphaCombine_ = GL_MODULATE;
    WindowArea viewport_ = {};  // in the canvas's pixels
    float biasDistance_ = 0.0f, depthBias_ = 0.0f;
};

} // namespace rt4

#endif
