#include "rt4/Keyboard.h"

#include "rt4/SignLink.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

constexpr int Keyboard::KEY_SHIFT;
constexpr int Keyboard::KEY_CTRL;
constexpr int Keyboard::KEY_ENTER;
constexpr int Keyboard::KEY_BACK_SPACE;
constexpr int Keyboard::KEY_ALT;
constexpr int Keyboard::KEY_LEFT;
constexpr int Keyboard::KEY_RIGHT;
constexpr int Keyboard::KEY_UP;
constexpr int Keyboard::KEY_DOWN;
jvm::JArray<int> Keyboard::eventQueue;
jvm::JArray<int> Keyboard::CODE_MAP;
jvm::JArray<int> Keyboard::typedCodeQueue;
jvm::JArray<int> Keyboard::typedCharQueue;
jvm::JArray<bool> Keyboard::pressedKeys;
int Keyboard::eventQueueWriterIndex = 0;
int Keyboard::eventQueueReaderIndex = 0;
int Keyboard::typedQueueWriterIndex = 0;
int Keyboard::typedQueueReaderIndex = 0;
jvm::Ref<Keyboard> Keyboard::instance;
std::atomic<int> Keyboard::idleLoops(0);
int Keyboard::prevTypedQueueWriterIndex = 0;
int Keyboard::keyCode;
int Keyboard::keyChar;

Keyboard::Keyboard() {
}

Keyboard::~Keyboard() {
}

bool Keyboard::getKey(int key) {
    return pressedKeys[CODE_MAP[key]];
}

void Keyboard::stop(jvm::Ref<jext::java_awt_Component> component) {
    component->removeKeyListener(jvm::Ref<jext::java_awt_event_KeyListener>(instance));
    component->removeFocusListener(jvm::Ref<jext::java_awt_event_FocusListener>(instance));
    eventQueueWriterIndex = -1;
}

void Keyboard::loop() {
    jvm::Ref<Keyboard> keyboard = instance;
    {
        JSYNCHRONIZED(instance->monitor);
        typedQueueReaderIndex = prevTypedQueueWriterIndex;
        idleLoops++;
        int key = 0;
        if (eventQueueWriterIndex < 0) {
            for (key = 0; key < 112; key++) {
                pressedKeys[key] = false;
            }
            eventQueueWriterIndex = eventQueueReaderIndex;
        } else {
            while (eventQueueWriterIndex != eventQueueReaderIndex) {
                key = eventQueue[eventQueueReaderIndex];
                eventQueueReaderIndex = (eventQueueReaderIndex + 1) & 0x7F;
                if (key >= 0) {
                    pressedKeys[key] = true;
                } else {
                    pressedKeys[~key] = false;
                }
            }
        }
        prevTypedQueueWriterIndex = typedQueueWriterIndex;
    }
}

void Keyboard::type(int code, int c) {
    if (instance == nullptr) return;
    JSYNCHRONIZED(instance->monitor);
    idleLoops = 0;
    const int index = (typedQueueWriterIndex + 1) & 0x7F;
    if (index == typedQueueReaderIndex) return;
    typedCodeQueue[typedQueueWriterIndex] = code;
    typedCharQueue[typedQueueWriterIndex] = c;
    typedQueueWriterIndex = index;
}

bool Keyboard::nextKey() {
    jvm::Ref<Keyboard> keyboard = instance;
    {
        JSYNCHRONIZED(instance->monitor);
        if (prevTypedQueueWriterIndex == typedQueueReaderIndex) {
            return false;
        } else {
            keyCode = typedCodeQueue[typedQueueReaderIndex];
            keyChar = typedCharQueue[typedQueueReaderIndex];
            typedQueueReaderIndex = (typedQueueReaderIndex + 1) & 0x7F;
            return true;
        }
    }
}

int Keyboard::getKeyChar(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    int c = (int)event->getKeyChar();
    if (c == 8364) {
        return 128;
    } else {
        if ((c <= 0) || (c >= 256)) {
            c = -1;
        }
        return c;
    }
}

void Keyboard::init() {
    if (jvm::contains(jvm::toLowerCase(SignLink::javaVendor), jvm::String("microsoft"))) {
        CODE_MAP[187] = 27;
        CODE_MAP[223] = 28;
        CODE_MAP[221] = 43;
        CODE_MAP[188] = 71;
        CODE_MAP[222] = 59;
        CODE_MAP[192] = 58;
        CODE_MAP[191] = 73;
        CODE_MAP[219] = 42;
        CODE_MAP[190] = 72;
        CODE_MAP[186] = 57;
        CODE_MAP[220] = 74;
        CODE_MAP[189] = 26;
        return;
    }
    if (SignLink::setFocusTraversalKeysEnabled == nullptr) {
        CODE_MAP[192] = 58;
        CODE_MAP[222] = 59;
    } else {
        CODE_MAP[222] = 58;
        CODE_MAP[192] = 28;
        CODE_MAP[520] = 59;
    }
    CODE_MAP[45] = 26;
    CODE_MAP[61] = 27;
    CODE_MAP[91] = 42;
    CODE_MAP[59] = 57;
    CODE_MAP[93] = 43;
    CODE_MAP[44] = 71;
    CODE_MAP[92] = 74;
    CODE_MAP[46] = 72;
    CODE_MAP[47] = 73;
}

void Keyboard::start(jvm::Ref<jext::java_awt_Component> component) {
    // Java: SignLink.setFocusTraversalKeysEnabled.invoke(component, FALSE) by reflection
    if (SignLink::setFocusTraversalKeysEnabled != nullptr) {
        component->setFocusTraversalKeysEnabled(false);
    }
    component->addKeyListener(instance);
    component->addFocusListener(instance);
}

void Keyboard::quit() {
    if (instance != nullptr) {
        jvm::Ref<Keyboard> keyboard = instance;
        {
            JSYNCHRONIZED(instance->monitor);
            instance = nullptr;
        }
    }
}

int Keyboard::getIdleLoops() {
    return idleLoops;
}

void Keyboard::keyPressed(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance == nullptr) {
        return;
    }
    idleLoops = 0;
    int code = event->getKeyCode();
    if (code >= 0 && Keyboard::CODE_MAP.length() > code) {
        code = CODE_MAP[code];
        if ((code & 0x80) != 0) {
            code = -1;
        }
    } else {
        code = -1;
    }
    if (eventQueueWriterIndex >= 0 && code >= 0) {
        eventQueue[eventQueueWriterIndex] = code;
        eventQueueWriterIndex = (eventQueueWriterIndex + 1) & 0x7F;
        if (eventQueueWriterIndex == eventQueueReaderIndex) {
            eventQueueWriterIndex = -1;
        }
    }
    if (code >= 0) {
        int index = (typedQueueWriterIndex + 1) & 0x7F;
        if (index != typedQueueReaderIndex) {
            typedCodeQueue[typedQueueWriterIndex] = code;
            typedCharQueue[typedQueueWriterIndex] = -1;
            typedQueueWriterIndex = index;
        }
    }
    int modifiers = event->getModifiersEx();
    if (((modifiers & 0xA) != 0) || (code == KEY_BACK_SPACE) || (code == KEY_ENTER)) {
        event->consume();
    }
}

void Keyboard::keyTyped(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    if (instance != nullptr) {
        int c = getKeyChar(event);
        if (c >= 0) {
            int index = (typedQueueWriterIndex + 1) & 0x7F;
            if (typedQueueReaderIndex != index) {
                typedCodeQueue[typedQueueWriterIndex] = -1;
                typedCharQueue[typedQueueWriterIndex] = c;
                typedQueueWriterIndex = index;
            }
        }
    }
    event->consume();
}

void Keyboard::focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        eventQueueWriterIndex = -1;
    }
}

void Keyboard::keyReleased(jvm::Ref<jext::java_awt_event_KeyEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        idleLoops = 0;
        int c = event->getKeyCode();
        if (c >= 0 && Keyboard::CODE_MAP.length() > c) {
            c = CODE_MAP[c] & -129;
        } else {
            c = -1;
        }
        if (eventQueueWriterIndex >= 0 && c >= 0) {
            eventQueue[eventQueueWriterIndex] = ~c;
            eventQueueWriterIndex = (eventQueueWriterIndex + 1) & 0x7F;
            if (eventQueueReaderIndex == eventQueueWriterIndex) {
                eventQueueWriterIndex = -1;
            }
        }
    }
    event->consume();
}

void Keyboard::focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
}

// static initializers, in Java's textual order
void Keyboard::clinit() {
    eventQueue = jvm::JArray<int>(128);
    CODE_MAP = jvm::JArray<int>(521);
    {
        jvm::fill<int>(Keyboard::CODE_MAP, -1);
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
    typedCodeQueue = jvm::JArray<int>(128);
    typedCharQueue = jvm::JArray<int>(128);
    pressedKeys = jvm::JArray<bool>(112);
    instance = jvm::jnew<Keyboard>();
}

} // namespace rt4
