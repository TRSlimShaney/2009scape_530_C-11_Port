#ifndef RT4_CHEAT_H
#define RT4_CHEAT_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Cheat : public jvm::JObject {
public:
    static jvm::Ref<JagString> JS5DROP;
    static jvm::Ref<JagString> CLIENTDROP;
    static jvm::Ref<JagString> MSG_SHIFTCLICK_ENABLED;
    static jvm::Ref<JagString> COMMAND_FPS;
    static jvm::Ref<JagString> BREAKCON;
    static jvm::Ref<JagString> MSG_TWEENING_DISABLED;
    static jvm::Ref<JagString> ERROR_TEST;
    static jvm::Ref<JagString> MSG_MEMORY_AFTER_CLEANUP;
    static jvm::Ref<JagString> PARTICLES;
    static jvm::Ref<JagString> RECT_DEBUG;
    static jvm::Ref<JagString> TELE;
    static jvm::Ref<JagString> WM0;
    static jvm::Ref<JagString> PCACHESIZE;
    static jvm::Ref<JagString> NOCLIP;
    static jvm::Ref<JagString> FPSOFF;
    static jvm::Ref<JagString> DEBUG_FPS;
    static jvm::Ref<JagString> DEBUG_MEMORY;
    static jvm::Ref<JagString> DEBUG_MEMORY_UNIT;
    static jvm::Ref<JagString> DEBUG_CAHE;
    static jvm::Ref<JagString> DEBUG_FPS2;
    static jvm::Ref<JagString> DEBUG_MEM;
    static jvm::Ref<JagString> DEBUG_MEM_UNIT;
    static jvm::Ref<JagString> DEBUG_CARD;
    static jvm::Ref<JagString> QA_OP_TEST;
    static jvm::Ref<JagString> TWEENING;
    static jvm::Ref<JagString> SHIFTCLICK;
    static jvm::Ref<JagString> CARDMEM;
    static jvm::Ref<JagString> MSG_TWEENING_ENABLED;
    static jvm::Ref<JagString> MSG_SHIFTCLICK_DISABLED;
    static jvm::Ref<JagString> RECT_DEBUG_EQUALS;
    static jvm::Ref<JagString> MSG_MODEL_CACHE_SIZE;
    static jvm::Ref<JagString> MSG_MEMORY_BEFORE_CLEANUP;
    static jvm::Ref<JagString> MSG_MEMORY;
    static jvm::Ref<JagString> GC;
    static jvm::Ref<JagString> CLIENTJS5DROP;
    static jvm::Ref<JagString> FPSON;
    static jvm::Ref<JagString> MM;
    static jvm::Ref<JagString> REPLACECANVAS;
    static jvm::Ref<JagString> REBUILD;
    static jvm::Ref<JagString> WM1;
    static jvm::Ref<JagString> WM2;
    static jvm::Ref<JagString> WM3;
    static bool displayFps;
    static bool shiftClick;
    static int rectDebug;
    static bool qaOpTest;
    static jvm::Ref<JagString> RELOADPLUGINS;

    Cheat();
    virtual ~Cheat();

    static void teleport(int tileX, int tileY, int plane);
    static void execute(jvm::Ref<JagString> command);
    static void sendCheatPacket(jvm::Ref<JagString> commandLine);

    static void clinit();
};

} // namespace rt4

#endif
