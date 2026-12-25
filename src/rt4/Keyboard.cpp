// rt4/Keyboard.java -> C++11. Hand-ported.
#include "rt4/Keyboard.h"

#include "rt4/SignLink.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Keyboard --------------------------------------------------------------

constexpr jint Keyboard::KEY_SHIFT;
constexpr jint Keyboard::KEY_CTRL;
constexpr jint Keyboard::KEY_ENTER;
constexpr jint Keyboard::KEY_BACK_SPACE;
constexpr jint Keyboard::KEY_ALT;
constexpr jint Keyboard::KEY_LEFT;
constexpr jint Keyboard::KEY_RIGHT;
constexpr jint Keyboard::KEY_UP;
constexpr jint Keyboard::KEY_DOWN;
jvm::JArray<jint> Keyboard::eventQueue;
jvm::JArray<jint> Keyboard::CODE_MAP;
jvm::JArray<jint> Keyboard::typedCodeQueue;
jvm::JArray<jint> Keyboard::typedCharQueue;
jvm::JArray<jboolean> Keyboard::pressedKeys;
jint Keyboard::eventQueueWriterIndex = 0;
jint Keyboard::eventQueueReaderIndex = 0;
jint Keyboard::typedQueueWriterIndex = 0;
jint Keyboard::typedQueueReaderIndex = 0;
jvm::Ref<Keyboard> Keyboard::instance;
std::atomic<jint> Keyboard::idleLoops(0);
jint Keyboard::prevTypedQueueWriterIndex = 0;
jint Keyboard::keyCode;
jint Keyboard::keyChar;

Keyboard::Keyboard() {
}

Keyboard::~Keyboard() {
}

jboolean Keyboard::getKey(jint key) {
    return Keyboard::pressedKeys[Keyboard::CODE_MAP[key]];
}

// client!ch.a (Ljava/awt/Component;I)V
void Keyboard::stop(jvm::Ref<jext::java_awt_Component> component) {
    component->removeKeyListener(jvm::Ref<jext::java_awt_event_KeyListener>(Keyboard::instance));
    component->removeFocusListener(jvm::Ref<jext::java_awt_event_FocusListener>(Keyboard::instance));
    Keyboard::eventQueueWriterIndex = -1;
}

// client!fc.b (I)V
void Keyboard::loop() {
    jvm::Ref<Keyboard> keyboard = Keyboard::instance;
    {
        JSYNCHRONIZED(Keyboard::instance->monitor);
        Keyboard::typedQueueReaderIndex = Keyboard::prevTypedQueueWriterIndex;
        Keyboard::idleLoops++;
        jint key = 0;
        if (Keyboard::eventQueueWriterIndex < 0) {
            for (key = 0; key < 112; key++) {
                Keyboard::pressedKeys[key] = false;
            }
            Keyboard::eventQueueWriterIndex = Keyboard::eventQueueReaderIndex;
        } else {
            while (Keyboard::eventQueueWriterIndex != Keyboard::eventQueueReaderIndex) {
                key = Keyboard::eventQueue[Keyboard::eventQueueReaderIndex];
                Keyboard::eventQueueReaderIndex = (Keyboard::eventQueueReaderIndex + 1) & 0x7F;
                if (key >= 0) {
                    Keyboard::pressedKeys[key] = true;
                } else {
                    Keyboard::pressedKeys[~key] = false;
                }
            }
        }
        Keyboard::prevTypedQueueWriterIndex = Keyboard::typedQueueWriterIndex;
    }
}

void Keyboard::type(jint code, jint c) {
    if (Keyboard::instance == nullptr) return;
    JSYNCHRONIZED(Keyboard::instance->monitor);
    Keyboard::idleLoops = 0;
    const jint index = (Keyboard::typedQueueWriterIndex + 1) & 0x7F;
    if (index == Keyboard::typedQueueReaderIndex) return;
    Keyboard::typedCodeQueue[Keyboard::typedQueueWriterIndex] = code;
    Keyboard::typedCharQueue[Keyboard::typedQueueWriterIndex] = c;
    Keyboard::typedQueueWriterIndex = index;
}

// client!c.d (I)Z
jboolean Keyboard::nextKey() {
    jvm::Ref<Keyboard> keyboard = Keyboard::instance;
    {
        JSYNCHRONIZED(Keyboard::instance->monitor);
        if (Keyboard::prevTypedQueueWriterIndex == Keyboard::typedQueueReaderIndex) {
            return false;
        } else {
            Keyboard::keyCode = Keyboard::typedCodeQueue[Keyboard::typedQueueReaderIndex];
            Keyboard::keyChar = Keyboard::typedCharQueue[Keyboard::typedQueueReaderIndex];
            Keyboard::typedQueueReaderIndex = (Keyboard::typedQueueReaderIndex + 1) & 0x7F;
            return true;
        }
    }
}

// client!kk.a (ZLjava/awt/event/KeyEvent;)I
jint Keyboard::getKeyChar(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    jint c = (jint)event->getKeyChar();
    if (c == 8364) {
        return 128;
    } else {
        if ((c <= 0) || (c >= 256)) {
            c = -1;
        }
        return c;
    }
}

// client!mf.e (I)V
void Keyboard::init() {
    if (jvm::contains(jvm::toLowerCase(SignLink::javaVendor), jvm::String("microsoft"))) {
        Keyboard::CODE_MAP[187] = 27;
        Keyboard::CODE_MAP[223] = 28;
        Keyboard::CODE_MAP[221] = 43;
        Keyboard::CODE_MAP[188] = 71;
        Keyboard::CODE_MAP[222] = 59;
        Keyboard::CODE_MAP[192] = 58;
        Keyboard::CODE_MAP[191] = 73;
        Keyboard::CODE_MAP[219] = 42;
        Keyboard::CODE_MAP[190] = 72;
        Keyboard::CODE_MAP[186] = 57;
        Keyboard::CODE_MAP[220] = 74;
        Keyboard::CODE_MAP[189] = 26;
        return;
    }
    if (SignLink::setFocusTraversalKeysEnabled == nullptr) {
        Keyboard::CODE_MAP[192] = 58;
        Keyboard::CODE_MAP[222] = 59;
    } else {
        Keyboard::CODE_MAP[222] = 58;
        Keyboard::CODE_MAP[192] = 28;
        Keyboard::CODE_MAP[520] = 59;
    }
    Keyboard::CODE_MAP[45] = 26;
    Keyboard::CODE_MAP[61] = 27;
    Keyboard::CODE_MAP[91] = 42;
    Keyboard::CODE_MAP[59] = 57;
    Keyboard::CODE_MAP[93] = 43;
    Keyboard::CODE_MAP[44] = 71;
    Keyboard::CODE_MAP[92] = 74;
    Keyboard::CODE_MAP[46] = 72;
    Keyboard::CODE_MAP[47] = 73;
}

// client!bi.a (BLjava/awt/Component;)V
void Keyboard::start(jvm::Ref<jext::java_awt_Component> component) {
    // Java: SignLink.setFocusTraversalKeysEnabled.invoke(component, FALSE) by reflection
    if (SignLink::setFocusTraversalKeysEnabled != nullptr) {
        component->setFocusTraversalKeysEnabled(false);
    }
    component->addKeyListener(instance);
    component->addFocusListener(instance);
}

// client!ag.h (I)V
void Keyboard::quit() {
    if (Keyboard::instance != nullptr) {
        jvm::Ref<Keyboard> keyboard = Keyboard::instance;
        {
            JSYNCHRONIZED(Keyboard::instance->monitor);
            Keyboard::instance = nullptr;
        }
    }
}

// client!pk.f (B)I
jint Keyboard::getIdleLoops() {
    return Keyboard::idleLoops;
}

// client!uf.keyPressed (Ljava/awt/event/KeyEvent;)V
void Keyboard::keyPressed(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    JSYNCHRONIZED(monitor);
    if (Keyboard::instance == nullptr) {
        return;
    }
    Keyboard::idleLoops = 0;
    jint code = event->getKeyCode();
    if (code >= 0 && Keyboard::CODE_MAP.length() > code) {
        code = Keyboard::CODE_MAP[code];
        if ((code & 0x80) != 0) {
            code = -1;
        }
    } else {
        code = -1;
    }
    if (Keyboard::eventQueueWriterIndex >= 0 && code >= 0) {
        Keyboard::eventQueue[Keyboard::eventQueueWriterIndex] = code;
        Keyboard::eventQueueWriterIndex = (Keyboard::eventQueueWriterIndex + 1) & 0x7F;
        if (Keyboard::eventQueueWriterIndex == Keyboard::eventQueueReaderIndex) {
            Keyboard::eventQueueWriterIndex = -1;
        }
    }
    if (code >= 0) {
        jint index = (Keyboard::typedQueueWriterIndex + 1) & 0x7F;
        if (index != Keyboard::typedQueueReaderIndex) {
            Keyboard::typedCodeQueue[Keyboard::typedQueueWriterIndex] = code;
            Keyboard::typedCharQueue[Keyboard::typedQueueWriterIndex] = -1;
            Keyboard::typedQueueWriterIndex = index;
        }
    }
    jint modifiers = event->getModifiersEx();
    if (((modifiers & 0xA) != 0) || (code == Keyboard::KEY_BACK_SPACE) || (code == Keyboard::KEY_ENTER)) {
        event->consume();
    }
}

// client!uf.keyTyped (Ljava/awt/event/KeyEvent;)V
void Keyboard::keyTyped(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    if (Keyboard::instance != nullptr) {
        jint c = Keyboard::getKeyChar(event);
        if (c >= 0) {
            jint index = (Keyboard::typedQueueWriterIndex + 1) & 0x7F;
            if (Keyboard::typedQueueReaderIndex != index) {
                Keyboard::typedCodeQueue[Keyboard::typedQueueWriterIndex] = -1;
                Keyboard::typedCharQueue[Keyboard::typedQueueWriterIndex] = c;
                Keyboard::typedQueueWriterIndex = index;
            }
        }
    }
    event->consume();
}

// client!uf.focusLost (Ljava/awt/event/FocusEvent;)V
void Keyboard::focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    JSYNCHRONIZED(monitor);
    if (Keyboard::instance != nullptr) {
        Keyboard::eventQueueWriterIndex = -1;
    }
}

// client!uf.keyReleased (Ljava/awt/event/KeyEvent;)V
void Keyboard::keyReleased(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    JSYNCHRONIZED(monitor);
    if (Keyboard::instance != nullptr) {
        Keyboard::idleLoops = 0;
        jint c = event->getKeyCode();
        if (c >= 0 && Keyboard::CODE_MAP.length() > c) {
            c = Keyboard::CODE_MAP[c] & -129;
        } else {
            c = -1;
        }
        if (Keyboard::eventQueueWriterIndex >= 0 && c >= 0) {
            Keyboard::eventQueue[Keyboard::eventQueueWriterIndex] = ~c;
            Keyboard::eventQueueWriterIndex = (Keyboard::eventQueueWriterIndex + 1) & 0x7F;
            if (Keyboard::eventQueueReaderIndex == Keyboard::eventQueueWriterIndex) {
                Keyboard::eventQueueWriterIndex = -1;
            }
        }
    }
    event->consume();
}

// client!uf.focusGained (Ljava/awt/event/FocusEvent;)V
void Keyboard::focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
}

// static initializers, in Java's textual order
void Keyboard::clinit() {
    eventQueue = jvm::JArray<jint>(128);
    CODE_MAP = jvm::JArray<jint>(521);
    {
        jvm::fill<jint>(Keyboard::CODE_MAP, -1);
        Keyboard::CODE_MAP[8] = 85;
        Keyboard::CODE_MAP[9] = 80;
        Keyboard::CODE_MAP[10] = 84;
        Keyboard::CODE_MAP[12] = 91;
        Keyboard::CODE_MAP[16] = 81;
        Keyboard::CODE_MAP[17] = 82;
        Keyboard::CODE_MAP[18] = 86;
        Keyboard::CODE_MAP[27] = 13;
        Keyboard::CODE_MAP[32] = 83;
        Keyboard::CODE_MAP[33] = 104;
        Keyboard::CODE_MAP[34] = 105;
        Keyboard::CODE_MAP[35] = 103;
        Keyboard::CODE_MAP[36] = 102;
        Keyboard::CODE_MAP[37] = 96;
        Keyboard::CODE_MAP[38] = 98;
        Keyboard::CODE_MAP[39] = 97;
        Keyboard::CODE_MAP[40] = 99;
        Keyboard::CODE_MAP[48] = 25;
        Keyboard::CODE_MAP[49] = 16;
        Keyboard::CODE_MAP[50] = 17;
        Keyboard::CODE_MAP[51] = 18;
        Keyboard::CODE_MAP[52] = 19;
        Keyboard::CODE_MAP[53] = 20;
        Keyboard::CODE_MAP[54] = 21;
        Keyboard::CODE_MAP[55] = 22;
        Keyboard::CODE_MAP[56] = 23;
        Keyboard::CODE_MAP[57] = 24;
        Keyboard::CODE_MAP[65] = 48;
        Keyboard::CODE_MAP[66] = 68;
        Keyboard::CODE_MAP[67] = 66;
        Keyboard::CODE_MAP[68] = 50;
        Keyboard::CODE_MAP[69] = 34;
        Keyboard::CODE_MAP[70] = 51;
        Keyboard::CODE_MAP[71] = 52;
        Keyboard::CODE_MAP[72] = 53;
        Keyboard::CODE_MAP[73] = 39;
        Keyboard::CODE_MAP[74] = 54;
        Keyboard::CODE_MAP[75] = 55;
        Keyboard::CODE_MAP[76] = 56;
        Keyboard::CODE_MAP[77] = 70;
        Keyboard::CODE_MAP[78] = 69;
        Keyboard::CODE_MAP[79] = 40;
        Keyboard::CODE_MAP[80] = 41;
        Keyboard::CODE_MAP[81] = 32;
        Keyboard::CODE_MAP[82] = 35;
        Keyboard::CODE_MAP[83] = 49;
        Keyboard::CODE_MAP[84] = 36;
        Keyboard::CODE_MAP[85] = 38;
        Keyboard::CODE_MAP[86] = 67;
        Keyboard::CODE_MAP[87] = 33;
        Keyboard::CODE_MAP[88] = 65;
        Keyboard::CODE_MAP[89] = 37;
        Keyboard::CODE_MAP[90] = 64;
        Keyboard::CODE_MAP[96] = 228;
        Keyboard::CODE_MAP[97] = 231;
        Keyboard::CODE_MAP[98] = 227;
        Keyboard::CODE_MAP[99] = 233;
        Keyboard::CODE_MAP[100] = 224;
        Keyboard::CODE_MAP[101] = 219;
        Keyboard::CODE_MAP[102] = 225;
        Keyboard::CODE_MAP[103] = 230;
        Keyboard::CODE_MAP[104] = 226;
        Keyboard::CODE_MAP[105] = 232;
        Keyboard::CODE_MAP[106] = 89;
        Keyboard::CODE_MAP[107] = 87;
        Keyboard::CODE_MAP[109] = 88;
        Keyboard::CODE_MAP[110] = 229;
        Keyboard::CODE_MAP[111] = 90;
        Keyboard::CODE_MAP[112] = 1;
        Keyboard::CODE_MAP[113] = 2;
        Keyboard::CODE_MAP[114] = 3;
        Keyboard::CODE_MAP[115] = 4;
        Keyboard::CODE_MAP[116] = 5;
        Keyboard::CODE_MAP[117] = 6;
        Keyboard::CODE_MAP[118] = 7;
        Keyboard::CODE_MAP[119] = 8;
        Keyboard::CODE_MAP[120] = 9;
        Keyboard::CODE_MAP[121] = 10;
        Keyboard::CODE_MAP[122] = 11;
        Keyboard::CODE_MAP[123] = 12;
        Keyboard::CODE_MAP[127] = 101;
        Keyboard::CODE_MAP[155] = 100;
    }
    typedCodeQueue = jvm::JArray<jint>(128);
    typedCharQueue = jvm::JArray<jint>(128);
    pressedKeys = jvm::JArray<jboolean>(112);
    instance = jvm::jnew<Keyboard>();
}


} // namespace rt4
