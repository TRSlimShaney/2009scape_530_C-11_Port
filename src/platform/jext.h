// The JDK types rt4 uses that have a real implementation in the port (tools/java2cpp/provided.txt):
// the AWT component/event/listener subset the client relies on, java.lang.Thread and Runnable.
// Everything else in namespace jext stays an empty placeholder (src/rt4/gen/JavaExternals.h).
//
// The AWT model is kept: a Frame holds a Canvas, listeners registered on the canvas receive the
// events, and they are called on the platform (main) thread while the game runs on its own thread,
// exactly as AWT's event dispatch thread did. The backing window is SDL2 (platform/Platform.cpp);
// nothing in this header depends on SDL.
#ifndef RT4_PLATFORM_JEXT_H
#define RT4_PLATFORM_JEXT_H

#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include "jvm/jvm.h"
#include "jvm/jdk.h"
#include "platform/Net.h"
#include "platform/jgl.h"
#include "platform/jogl.h"

namespace platform { struct WindowState; }

namespace jext {

// ---- java.lang ---------------------------------------------------------------------------------

class java_lang_Runnable : public virtual jvm::JObject {
public:
    virtual void run() = 0;
};

// plugin.api.API.miniMenuCustomActions: no plugins are loaded (Phase 9), so its ten entries stay null.
inline jvm::JArray<jvm::Ref<java_lang_Runnable> >& pluginMiniMenuCustomActions() {
    static jvm::JArray<jvm::Ref<java_lang_Runnable> > actions(10);
    return actions;
}

// java.lang.Thread for the threads the client starts (game loop, signlink, JS5 cache, audio, ...).
// A started thread keeps itself (and its Runnable) alive until run() returns.
class java_lang_Thread : public virtual jvm::JObject {
public:
    explicit java_lang_Thread(jvm::Ref<java_lang_Runnable> target) : target_(target), daemon_(false), started_(false), alive_(false) {}
    virtual ~java_lang_Thread();
    void start();
    void setDaemon(jboolean on) { daemon_ = on; }
    void setPriority(jint) {}
    void join();
    jboolean isAlive() const { return alive_.load(); }
    void interrupt() {}
    // Thread.yield() / Thread.sleep(ms): static helpers (Thread.sleep throws nothing here).
    static void yield_();
    static void sleep(jlong millis);

private:
    struct Impl;
    jvm::Ref<java_lang_Runnable> target_;
    bool daemon_;
    bool started_;
    std::atomic<bool> alive_;
    Impl* impl_ = nullptr;
};

// ---- java.awt basics ---------------------------------------------------------------------------

class java_awt_Dimension : public virtual jvm::JObject {
public:
    java_awt_Dimension(jint w, jint h) : width(w), height(h) {}
    jint width, height;
};

class java_awt_Insets : public virtual jvm::JObject {
public:
    java_awt_Insets(jint t, jint l, jint b, jint r) : top(t), left(l), bottom(b), right(r) {}
    jint top, left, bottom, right;
};

class java_awt_Point : public virtual jvm::JObject {
public:
    java_awt_Point() : x(0), y(0) {}
    java_awt_Point(jint px, jint py) : x(px), y(py) {}
    jint x, y;
};

class java_awt_Rectangle : public virtual jvm::JObject {
public:
    java_awt_Rectangle(jint px, jint py, jint w, jint h) : x(px), y(py), width(w), height(h) {}
    jint x, y, width, height;
};

class java_awt_Color : public virtual jvm::JObject {
public:
    java_awt_Color(jint r, jint g, jint b) : rgb(((r & 255) << 16) | ((g & 255) << 8) | (b & 255)) {}
    explicit java_awt_Color(jint rgb24) : rgb(rgb24 & 0xFFFFFF) {}
    jint getRGB() const { return (jint)0xFF000000 | rgb; }
    jint getRed() const { return (rgb >> 16) & 255; }
    jint getGreen() const { return (rgb >> 8) & 255; }
    jint getBlue() const { return rgb & 255; }
    static jvm::Ref<java_awt_Color> black();
    static jvm::Ref<java_awt_Color> white();
    jint rgb;
};

// java.awt.Font: rendered with a TrueType face standing in for Java's logical fonts (Helvetica ->
// Arial / Liberation Sans, as Java's font configuration maps it).
class java_awt_Font : public virtual jvm::JObject {
public:
    static constexpr jint PLAIN = 0, BOLD = 1, ITALIC = 2;
    java_awt_Font(const jvm::String& name, jint style, jint size) : name(name), style(style), size(size) {}
    jvm::String getName() const { return name; }
    jint getStyle() const { return style; }
    jint getSize() const { return size; }
    jvm::String name;
    jint style, size;
};

class java_awt_FontMetrics : public virtual jvm::JObject {
public:
    explicit java_awt_FontMetrics(jvm::Ref<java_awt_Font> font) : font_(font) {}
    jvm::Ref<java_awt_Font> getFont() const { return font_; }
    jint stringWidth(const jvm::String& s) const;
    jint charWidth(jint c) const;
    jint getAscent() const;
    jint getDescent() const;
    jint getLeading() const;
    jint getHeight() const { return getAscent() + getDescent() + getLeading(); }
    jint getMaxAscent() const { return getAscent(); }
    jint getMaxDescent() const { return getDescent(); }
private:
    jvm::Ref<java_awt_Font> font_;
};

class java_awt_Component;

// A Graphics drawing into a component's window. The port's frame buffers draw through
// drawPixels (the replacement for drawImage of their BufferedImage); fillRect paints the letterbox.
class java_awt_Graphics : public virtual jvm::JObject {
public:
    explicit java_awt_Graphics(java_awt_Component* target) : target_(target), clipX(0), clipY(0), clipW(-1), clipH(-1) {}
    // Draws width*height ARGB pixels (row stride `width`) at (x, y) in the target's coordinates,
    // limited to the clip rectangle.
    void drawPixels(const jint* pixels, jint width, jint height, jint x, jint y);
    void fillRect(jint x, jint y, jint width, jint height);
    void drawRect(jint x, jint y, jint width, jint height);   // outline of (width + 1) x (height + 1), as AWT
    void setColor(const jvm::Ref<java_awt_Color>& c) { if (c) color_ = c->rgb; }
    void setFont(const jvm::Ref<java_awt_Font>& f) { font_ = f; }
    jvm::Ref<java_awt_Font> getFont() const { return font_; }
    void drawString(const jvm::String& s, jint x, jint y);    // y is the baseline; aliased, as AWT's default
    void clipRect(jint x, jint y, jint width, jint height);
    void setClip(jint x, jint y, jint width, jint height) { clipX = x; clipY = y; clipW = width; clipH = height; }
    void clearClip() { clipW = clipH = -1; }
    jvm::Ref<java_awt_Rectangle> getClipBounds() const {
        if (clipW < 0) return nullptr;
        return jvm::jnew<java_awt_Rectangle>(clipX, clipY, clipW, clipH);
    }
    void dispose() {}

private:
    void fill(jint x, jint y, jint width, jint height, jint rgb);
    java_awt_Component* target_;
    jint clipX, clipY, clipW, clipH;
    jint color_ = 0;
    jvm::Ref<java_awt_Font> font_;
};

// ---- events ------------------------------------------------------------------------------------

class java_awt_AWTEvent : public virtual jvm::JObject {
public:
    explicit java_awt_AWTEvent(jint id) : id_(id), consumed_(false) {}
    jint getID() const { return id_; }
    void consume() { consumed_ = true; }
    jboolean isConsumed() const { return consumed_; }
private:
    jint id_;
    bool consumed_;
};

class java_awt_event_FocusEvent : public java_awt_AWTEvent {
public:
    static constexpr jint FOCUS_GAINED = 1004, FOCUS_LOST = 1005;
    explicit java_awt_event_FocusEvent(jint id) : java_awt_AWTEvent(id) {}
};

class java_awt_event_WindowEvent : public java_awt_AWTEvent {
public:
    static constexpr jint WINDOW_CLOSING = 201;
    explicit java_awt_event_WindowEvent(jint id) : java_awt_AWTEvent(id) {}
};

class java_awt_event_InputEvent : public java_awt_AWTEvent {
public:
    // java.awt.event.InputEvent masks (old style for getModifiers, *_DOWN_MASK for getModifiersEx)
    static constexpr jint SHIFT_MASK = 1, CTRL_MASK = 2, META_MASK = 4, ALT_MASK = 8;
    static constexpr jint BUTTON1_MASK = 16, BUTTON2_MASK = 8, BUTTON3_MASK = 4;
    static constexpr jint SHIFT_DOWN_MASK = 64, CTRL_DOWN_MASK = 128, META_DOWN_MASK = 256, ALT_DOWN_MASK = 512;
    static constexpr jint BUTTON1_DOWN_MASK = 1024, BUTTON2_DOWN_MASK = 2048, BUTTON3_DOWN_MASK = 4096;
    java_awt_event_InputEvent(jint id, jint modifiers, jint modifiersEx) : java_awt_AWTEvent(id), modifiers_(modifiers), modifiersEx_(modifiersEx) {}
    jint getModifiers() const { return modifiers_; }
    jint getModifiersEx() const { return modifiersEx_; }
    jboolean isShiftDown() const { return (modifiersEx_ & SHIFT_DOWN_MASK) != 0; }
    jboolean isControlDown() const { return (modifiersEx_ & CTRL_DOWN_MASK) != 0; }
    jboolean isAltDown() const { return (modifiersEx_ & ALT_DOWN_MASK) != 0; }
private:
    jint modifiers_, modifiersEx_;
};

class java_awt_event_KeyEvent : public java_awt_event_InputEvent {
public:
    static constexpr jint KEY_TYPED = 400, KEY_PRESSED = 401, KEY_RELEASED = 402;
    static constexpr jchar CHAR_UNDEFINED = 0xFFFF;
    static constexpr jint VK_UNDEFINED = 0;
    // java.awt.event.KeyEvent.VK_* (the ones Keyboard maps)
    static constexpr jint VK_BACK_SPACE = 8, VK_TAB = 9, VK_ENTER = 10, VK_SHIFT = 16, VK_CONTROL = 17, VK_ALT = 18,
        VK_PAUSE = 19, VK_CAPS_LOCK = 20, VK_ESCAPE = 27, VK_SPACE = 32, VK_PAGE_UP = 33, VK_PAGE_DOWN = 34,
        VK_END = 35, VK_HOME = 36, VK_LEFT = 37, VK_UP = 38, VK_RIGHT = 39, VK_DOWN = 40, VK_COMMA = 44,
        VK_MINUS = 45, VK_PERIOD = 46, VK_SLASH = 47, VK_0 = 48, VK_SEMICOLON = 59, VK_EQUALS = 61, VK_A = 65,
        VK_OPEN_BRACKET = 91, VK_BACK_SLASH = 92, VK_CLOSE_BRACKET = 93, VK_NUMPAD0 = 96, VK_MULTIPLY = 106,
        VK_ADD = 107, VK_SEPARATOR = 108, VK_SUBTRACT = 109, VK_DECIMAL = 110, VK_DIVIDE = 111, VK_F1 = 112,
        VK_DELETE = 127, VK_NUM_LOCK = 144, VK_SCROLL_LOCK = 145, VK_PRINTSCREEN = 154, VK_INSERT = 155,
        VK_META = 157, VK_BACK_QUOTE = 192, VK_QUOTE = 222, VK_NUMBER_SIGN = 520, VK_WINDOWS = 524,
        VK_CONTEXT_MENU = 525;
    java_awt_event_KeyEvent(jint id, jint modifiers, jint modifiersEx, jint keyCode, jchar keyChar)
        : java_awt_event_InputEvent(id, modifiers, modifiersEx), keyCode_(keyCode), keyChar_(keyChar) {}
    jint getKeyCode() const { return keyCode_; }
    jchar getKeyChar() const { return keyChar_; }
private:
    jint keyCode_;
    jchar keyChar_;
};

class java_awt_event_MouseEvent : public java_awt_event_InputEvent {
public:
    static constexpr jint MOUSE_CLICKED = 500, MOUSE_PRESSED = 501, MOUSE_RELEASED = 502, MOUSE_MOVED = 503,
        MOUSE_ENTERED = 504, MOUSE_EXITED = 505, MOUSE_DRAGGED = 506, MOUSE_WHEEL = 507;
    static constexpr jint NOBUTTON = 0, BUTTON1 = 1, BUTTON2 = 2, BUTTON3 = 3;
    java_awt_event_MouseEvent(jint id, jint modifiers, jint modifiersEx, jint x, jint y, jint button, jboolean popupTrigger)
        : java_awt_event_InputEvent(id, modifiers, modifiersEx), x_(x), y_(y), button_(button), popupTrigger_(popupTrigger) {}
    jint getX() const { return x_; }
    jint getY() const { return y_; }
    jint getButton() const { return button_; }
    jboolean isPopupTrigger() const { return popupTrigger_; }
    jvm::Ref<java_awt_Point> getPoint() const { return jvm::jnew<java_awt_Point>(x_, y_); }
private:
    jint x_, y_, button_;
    jboolean popupTrigger_;
};

class java_awt_event_MouseWheelEvent : public java_awt_event_MouseEvent {
public:
    java_awt_event_MouseWheelEvent(jint modifiers, jint modifiersEx, jint x, jint y, jint rotation)
        : java_awt_event_MouseEvent(MOUSE_WHEEL, modifiers, modifiersEx, x, y, NOBUTTON, false), rotation_(rotation) {}
    jint getWheelRotation() const { return rotation_; }
private:
    jint rotation_;
};

// javax.swing.SwingUtilities.isMiddleMouseButton
inline jboolean isMiddleMouseButton(const jvm::Ref<java_awt_event_MouseEvent>& e) {
    return e->getButton() == java_awt_event_MouseEvent::BUTTON2 || (e->getModifiersEx() & java_awt_event_InputEvent::BUTTON2_DOWN_MASK) != 0;
}

// ---- listeners ---------------------------------------------------------------------------------

class java_awt_event_KeyListener : public virtual jvm::JObject {
public:
    virtual void keyTyped(jvm::Ref<java_awt_event_KeyEvent> event) = 0;
    virtual void keyPressed(jvm::Ref<java_awt_event_KeyEvent> event) = 0;
    virtual void keyReleased(jvm::Ref<java_awt_event_KeyEvent> event) = 0;
};

class java_awt_event_MouseListener : public virtual jvm::JObject {
public:
    virtual void mouseClicked(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
    virtual void mousePressed(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
    virtual void mouseReleased(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
    virtual void mouseEntered(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
    virtual void mouseExited(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
};

class java_awt_event_MouseMotionListener : public virtual jvm::JObject {
public:
    virtual void mouseDragged(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
    virtual void mouseMoved(jvm::Ref<java_awt_event_MouseEvent> event) = 0;
};

class java_awt_event_MouseWheelListener : public virtual jvm::JObject {
public:
    virtual void mouseWheelMoved(jvm::Ref<java_awt_event_MouseWheelEvent> event) = 0;
};

class java_awt_event_FocusListener : public virtual jvm::JObject {
public:
    virtual void focusGained(jvm::Ref<java_awt_event_FocusEvent> event) = 0;
    virtual void focusLost(jvm::Ref<java_awt_event_FocusEvent> event) = 0;
};

class java_awt_event_WindowListener : public virtual jvm::JObject {
public:
    virtual void windowOpened(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
    virtual void windowClosing(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
    virtual void windowClosed(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
    virtual void windowIconified(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
    virtual void windowDeiconified(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
    virtual void windowActivated(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
    virtual void windowDeactivated(jvm::Ref<java_awt_event_WindowEvent> event) = 0;
};

// ---- components --------------------------------------------------------------------------------

class java_awt_Container;
class java_awt_Window;

class java_awt_Component : public virtual jvm::JObject {
public:
    java_awt_Component() : x_(0), y_(0), width_(0), height_(0), visible_(true), parent_(nullptr) {}
    virtual ~java_awt_Component() {}

    virtual void setSize(jint width, jint height) { std::lock_guard<std::recursive_mutex> l(lock_); width_ = width; height_ = height; }
    void setLocation(jint x, jint y) { std::lock_guard<std::recursive_mutex> l(lock_); x_ = x; y_ = y; }
    virtual void setVisible(jboolean visible) { visible_ = visible; }
    jboolean isVisible() const { return visible_; }
    jboolean isShowing() const { return visible_; }
    jboolean isDisplayable() const { return true; }
    jvm::Ref<java_awt_Dimension> getSize() const { std::lock_guard<std::recursive_mutex> l(lock_); return jvm::jnew<java_awt_Dimension>(width_, height_); }
    jint getWidth() const { return width_; }
    jint getHeight() const { return height_; }
    jint getX() const { return x_; }
    jint getY() const { return y_; }
    jvm::Ref<java_awt_Container> getParent() const;
    virtual jvm::Ref<java_awt_Graphics> getGraphics() { return jvm::jnew<java_awt_Graphics>(this); }
    jvm::Ref<java_awt_FontMetrics> getFontMetrics(const jvm::Ref<java_awt_Font>& f) const { return jvm::jnew<java_awt_FontMetrics>(f); }
    void requestFocus() {}
    // Asynchronous update(getGraphics()) on the platform thread, as AWT's repaint() does.
    void repaint();
    void setIgnoreRepaint(jboolean) {}
    void setFocusTraversalKeysEnabled(jboolean) {}
    void setBackground(jint) {}
    // Component.setCursor(Toolkit.createCustomCursor(image, hotSpot, null)) for a TYPE_INT_ARGB
    // image of width x height, or setCursor(null) for the default cursor. SDL has one cursor for
    // all its windows, and the client has one window, so it is set for the whole application.
    void setCursor(const jvm::JArray<jint>& argb, jint width, jint height, jint hotX, jint hotY);
    void setCursor(std::nullptr_t);

    // paint/update are called on the platform thread when the window needs repainting.
    virtual void paint(jvm::Ref<java_awt_Graphics> graphics) {}
    virtual void update(jvm::Ref<java_awt_Graphics> graphics) { paint(graphics); }

    void addKeyListener(jvm::Ref<java_awt_event_KeyListener> l) { addL(keyListeners_, l); }
    void removeKeyListener(jvm::Ref<java_awt_event_KeyListener> l) { removeL(keyListeners_, l); }
    void addMouseListener(jvm::Ref<java_awt_event_MouseListener> l) { addL(mouseListeners_, l); }
    void removeMouseListener(jvm::Ref<java_awt_event_MouseListener> l) { removeL(mouseListeners_, l); }
    void addMouseMotionListener(jvm::Ref<java_awt_event_MouseMotionListener> l) { addL(motionListeners_, l); }
    void removeMouseMotionListener(jvm::Ref<java_awt_event_MouseMotionListener> l) { removeL(motionListeners_, l); }
    void addMouseWheelListener(jvm::Ref<java_awt_event_MouseWheelListener> l) { addL(wheelListeners_, l); }
    void removeMouseWheelListener(jvm::Ref<java_awt_event_MouseWheelListener> l) { removeL(wheelListeners_, l); }
    void addFocusListener(jvm::Ref<java_awt_event_FocusListener> l) { addL(focusListeners_, l); }
    void removeFocusListener(jvm::Ref<java_awt_event_FocusListener> l) { removeL(focusListeners_, l); }

    // The window this component is in (itself for a Window), or null.
    virtual java_awt_Window* windowOf();

    // Platform side: deliver an event to the listeners (platform thread).
    void dispatchKey(const jvm::Ref<java_awt_event_KeyEvent>& e);
    void dispatchMouse(const jvm::Ref<java_awt_event_MouseEvent>& e);
    void dispatchFocus(const jvm::Ref<java_awt_event_FocusEvent>& e);

protected:
    template <typename T> void addL(std::vector<jvm::Ref<T> >& v, const jvm::Ref<T>& l) {
        if (!l) return;
        std::lock_guard<std::recursive_mutex> g(lock_);
        v.push_back(l);
    }
    template <typename T> void removeL(std::vector<jvm::Ref<T> >& v, const jvm::Ref<T>& l) {
        std::lock_guard<std::recursive_mutex> g(lock_);
        for (size_t i = 0; i < v.size(); ++i) if (v[i] == l) { v.erase(v.begin() + i); return; }
    }
    template <typename T> std::vector<jvm::Ref<T> > snapshot(const std::vector<jvm::Ref<T> >& v) const {
        std::lock_guard<std::recursive_mutex> g(lock_);
        return v;
    }

    mutable std::recursive_mutex lock_;
    jint x_, y_, width_, height_;
    std::atomic<bool> visible_;
    java_awt_Container* parent_;
    // Keeps the parent alive while this is in it, as Java's reference does: GameShell.addCanvas
    // removes the canvas from a full-screen frame the client has already let go of.
    jvm::Ref<jvm::JObject> parentRef_;
    std::vector<jvm::Ref<java_awt_event_KeyListener> > keyListeners_;
    std::vector<jvm::Ref<java_awt_event_MouseListener> > mouseListeners_;
    std::vector<jvm::Ref<java_awt_event_MouseMotionListener> > motionListeners_;
    std::vector<jvm::Ref<java_awt_event_MouseWheelListener> > wheelListeners_;
    std::vector<jvm::Ref<java_awt_event_FocusListener> > focusListeners_;

    friend class java_awt_Container;
};

class java_awt_Canvas : public java_awt_Component {
};

class java_awt_Container : public java_awt_Component {
public:
    void setLayout(std::nullptr_t) {}
    void add(jvm::Ref<java_awt_Component> c);
    void remove(jvm::Ref<java_awt_Component> c);
    jvm::Ref<java_awt_Insets> getInsets() const { return jvm::jnew<java_awt_Insets>(0, 0, 0, 0); }
    // The children, front to back (platform thread: hit testing and painting).
    std::vector<jvm::Ref<java_awt_Component> > children() const { return snapshot(children_); }
protected:
    std::vector<jvm::Ref<java_awt_Component> > children_;
};

class java_awt_Window : public java_awt_Container {
public:
    java_awt_Window();
    virtual ~java_awt_Window();
    void setSize(jint width, jint height) override;
    void setVisible(jboolean visible) override;
    void toFront();
    void setLocationRelativeTo(std::nullptr_t);
    void addWindowListener(jvm::Ref<java_awt_event_WindowListener> l) { addL(windowListeners_, l); }
    void removeWindowListener(jvm::Ref<java_awt_event_WindowListener> l) { removeL(windowListeners_, l); }
    void dispose();
    java_awt_Window* windowOf() override { return this; }

    // Platform side
    platform::WindowState* state() const { return state_; }
    void dispatchWindow(const jvm::Ref<java_awt_event_WindowEvent>& e);
    void resized(jint width, jint height) { std::lock_guard<std::recursive_mutex> l(lock_); width_ = width; height_ = height; }

protected:
    platform::WindowState* state_;
    std::vector<jvm::Ref<java_awt_event_WindowListener> > windowListeners_;
};

class java_awt_Frame : public java_awt_Window {
public:
    java_awt_Frame() {}
    void setTitle(const jvm::String& title);
    void setResizable(jboolean resizable);
    void setUndecorated(jboolean undecorated);
    // setIconImage for an opaque image of width x height pixels (0xRRGGBB)
    void setIconImage(const jint* rgb, jint width, jint height);
};

class java_applet_Applet : public java_awt_Container {
public:
    virtual void init() {}
    virtual void start() {}
    virtual void stop() {}
    virtual void destroy() {}
};

} // namespace jext

#endif
