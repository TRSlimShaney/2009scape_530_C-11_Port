#ifndef RT4_KEYBOARD_H
#define RT4_KEYBOARD_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class Keyboard : public jext::java_awt_event_KeyListener, public jext::java_awt_event_FocusListener {
public:
    static constexpr int KEY_SHIFT = 81;
    static constexpr int KEY_CTRL = 82;
    static constexpr int KEY_ENTER = 84;
    static constexpr int KEY_BACK_SPACE = 85;
    static constexpr int KEY_ALT = 86;
    static constexpr int KEY_LEFT = 96;
    static constexpr int KEY_RIGHT = 97;
    static constexpr int KEY_UP = 98;
    static constexpr int KEY_DOWN = 99;
    static jvm::JArray<int> eventQueue;
    static jvm::JArray<int> CODE_MAP;
    static jvm::JArray<int> typedCodeQueue;
    static jvm::JArray<int> typedCharQueue;
    static jvm::JArray<bool> pressedKeys;
    static int eventQueueWriterIndex;
    static int eventQueueReaderIndex;
    static int typedQueueWriterIndex;
    static int typedQueueReaderIndex;
    static jvm::Ref<Keyboard> instance;
    static std::atomic<int> idleLoops;
    static int prevTypedQueueWriterIndex;
    static int keyCode;
    static int keyChar;

    Keyboard();
    virtual ~Keyboard();

    static bool getKey(int key);
    static void stop(jvm::Ref<jext::java_awt_Component> component);
    static void loop();
    static bool nextKey();
    static int getKeyChar(jvm::Ref<jext::java_awt_event_KeyEvent> event);
    // Not in Java: as if a key was pressed, by its code here, or a character typed. -1 for the other.
    static void type(int code, int c);
    static void init();
    static void start(jvm::Ref<jext::java_awt_Component> component);
    static void quit();
    static int getIdleLoops();
    void keyPressed(jvm::Ref<jext::java_awt_event_KeyEvent> event);  // synchronized
    void keyTyped(jvm::Ref<jext::java_awt_event_KeyEvent> event);
    void focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event);  // synchronized
    void keyReleased(jvm::Ref<jext::java_awt_event_KeyEvent> event);  // synchronized
    void focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event);

    static void clinit();
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
