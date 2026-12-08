// The part of JOGL's context API that GlRenderer uses (com.jogamp.opengl.GLDrawable and GLContext),
// over an SDL OpenGL context on the window that holds the game canvas. Hand-written; the GL2
// methods themselves are in the generated platform/jgl.h.
//
// JOGL renders into the canvas's own native window (through JAWT). SDL has no child windows, so the
// drawable is the whole SDL window: while it is realized the window's software presenter (the
// SDL_Renderer that shows the SD frame buffer) is shut down, and the GL2 object it hands out moves
// window coordinates by the canvas's origin (com_jogamp_opengl_GL2::origin).
#ifndef RT4_PLATFORM_JOGL_H
#define RT4_PLATFORM_JOGL_H

#include "jvm/jvm.h"
#include "platform/jgl.h"

namespace platform { struct WindowState; }

namespace jext {

class java_awt_Canvas;
class com_jogamp_opengl_GLContext;

class com_jogamp_opengl_GLDrawable : public virtual jvm::JObject {
public:
    // Stands in for GLProfile/GLCapabilities/AWTGraphicsConfiguration/NewtFactoryAWT/
    // GLDrawableFactory.createGLDrawable: a drawable for the window that contains canvas.
    // numSamples is GLCapabilities.setNumSamples (0: no multisampling; a window made for another
    // count is recreated). -1 keeps the window's current format. Throws when the canvas is not in
    // a window.
    static jvm::Ref<com_jogamp_opengl_GLDrawable> create(const jvm::Ref<java_awt_Canvas>& canvas, jint numSamples);
    virtual ~com_jogamp_opengl_GLDrawable();

    void setRealized(jboolean realized);
    jboolean isRealized() const { return realized_; }
    // createContext(null): no shared context.
    jvm::Ref<com_jogamp_opengl_GLContext> createContext(std::nullptr_t);
    void swapBuffers();

    // Platform side
    platform::WindowState* state() const { return ws_; }
    void canvasOrigin(int32_t& x, int32_t& y) const;

    com_jogamp_opengl_GLDrawable() : ws_(nullptr), samples_(0), realized_(false) {}

private:
    jvm::Ref<java_awt_Canvas> canvas_;
    platform::WindowState* ws_;
    jint samples_;
    jboolean realized_;
};

class com_jogamp_opengl_GLContext : public virtual jvm::JObject {
public:
    static constexpr jint CONTEXT_NOT_CURRENT = 0;
    static constexpr jint CONTEXT_CURRENT = 1;
    static constexpr jint CONTEXT_CURRENT_NEW = 2;

    explicit com_jogamp_opengl_GLContext(const jvm::Ref<com_jogamp_opengl_GLDrawable>& drawable);
    virtual ~com_jogamp_opengl_GLContext();

    // Creates the native context the first time; returns CONTEXT_CURRENT_NEW then,
    // CONTEXT_CURRENT afterwards and CONTEXT_NOT_CURRENT when it fails.
    jint makeCurrent();
    void release();
    void destroy();
    jvm::Ref<com_jogamp_opengl_GL2> getGL() const { return gl_; }

    // The context current on the calling thread, or null.
    static com_jogamp_opengl_GLContext* getCurrent();
    // GLContext.getCurrentGL() (the GL2 of the current context; null if there is none). JOGL's
    // getCurrentGL().getGL2() is this.
    static jvm::Ref<com_jogamp_opengl_GL2> getCurrentGL();

private:
    jvm::Ref<com_jogamp_opengl_GLDrawable> drawable_;
    void* native_;  // SDL_GLContext
    jvm::Ref<com_jogamp_opengl_GL2> gl_;
};

} // namespace jext

#endif
