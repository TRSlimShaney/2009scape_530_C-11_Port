// rt4/Keyboard.java -> C++11. Hand-ported.
#ifndef RT4_KEYBOARD_H
#define RT4_KEYBOARD_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// client!uf
class Keyboard : public jext::java_awt_event_KeyListener, public jext::java_awt_event_FocusListener {  // Java class
public:
    static constexpr jint KEY_SHIFT = 81;
    static constexpr jint KEY_CTRL = 82;
    static constexpr jint KEY_ENTER = 84;
    static constexpr jint KEY_BACK_SPACE = 85;
    static constexpr jint KEY_ALT = 86;
    static constexpr jint KEY_LEFT = 96;
    static constexpr jint KEY_RIGHT = 97;
    static constexpr jint KEY_UP = 98;
    static constexpr jint KEY_DOWN = 99;
    static jvm::JArray<jint> eventQueue;  // client!bg.A [I
    static jvm::JArray<jint> CODE_MAP;  // client!pl.c [I
    static jvm::JArray<jint> typedCodeQueue;  // client!s.e [I
    static jvm::JArray<jint> typedCharQueue;  // client!vh.u [I
    static jvm::JArray<jboolean> pressedKeys;  // client!pb.q [Z
    static jint eventQueueWriterIndex;  // client!j.L I
    static jint eventQueueReaderIndex;  // client!sg.c I
    static jint typedQueueWriterIndex;  // client!ec.q I
    static jint typedQueueReaderIndex;  // client!hn.V I
    static jvm::Ref<Keyboard> instance;  // client!an.ab Lclient!uf;
    static std::atomic<jint> idleLoops;  // client!si.eb I
    static jint prevTypedQueueWriterIndex;  // client!sh.h I
    static jint keyCode;  // client!hn.Z I
    static jint keyChar;  // client!pi.Y I

    Keyboard();
    virtual ~Keyboard();

    static jboolean getKey(jint key);
    static void stop(jvm::Ref<jext::java_awt_Component> component);  // client!ch.a (Ljava/awt/Component;I)V
    static void loop();  // client!fc.b (I)V
    static jboolean nextKey();  // client!c.d (I)Z
    static jint getKeyChar(jvm::Ref<jext::java_awt_event_KeyEvent> event);  // client!kk.a (ZLjava/awt/event/KeyEvent;)I
    // Not in Java: as if a key was pressed, by its code here, or a character typed. -1 for the other.
    static void type(jint code, jint c);
    static void init();  // client!mf.e (I)V
    static void start(jvm::Ref<jext::java_awt_Component> component);  // client!bi.a (BLjava/awt/Component;)V
    static void quit();  // client!ag.h (I)V
    static jint getIdleLoops();  // client!pk.f (B)I
    void keyPressed(jvm::Ref<jext::java_awt_event_KeyEvent> event);  // client!uf.keyPressed (Ljava/awt/event/KeyEvent;)V; synchronized
    void keyTyped(jvm::Ref<jext::java_awt_event_KeyEvent> event);  // client!uf.keyTyped (Ljava/awt/event/KeyEvent;)V
    void focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event);  // client!uf.focusLost (Ljava/awt/event/FocusEvent;)V; synchronized
    void keyReleased(jvm::Ref<jext::java_awt_event_KeyEvent> event);  // client!uf.keyReleased (Ljava/awt/event/KeyEvent;)V; synchronized
    void focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event);  // client!uf.focusGained (Ljava/awt/event/FocusEvent;)V

    static void clinit();
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
