#ifndef RT4_CHEAT_H
#define RT4_CHEAT_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Cheat : public jvm::JObject {
public:
    static Ref<JagString> JS5DROP;
    static Ref<JagString> CLIENTDROP;
    static Ref<JagString> MSG_SHIFTCLICK_ENABLED;
    static Ref<JagString> COMMAND_FPS;
    static Ref<JagString> BREAKCON;
    static Ref<JagString> MSG_TWEENING_DISABLED;
    static Ref<JagString> ERROR_TEST;
    static Ref<JagString> MSG_MEMORY_AFTER_CLEANUP;
    static Ref<JagString> PARTICLES;
    static Ref<JagString> RECT_DEBUG;
    static Ref<JagString> TELE;
    static Ref<JagString> WM0;
    static Ref<JagString> PCACHESIZE;
    static Ref<JagString> NOCLIP;
    static Ref<JagString> FPSOFF;
    static Ref<JagString> DEBUG_FPS;
    static Ref<JagString> DEBUG_MEMORY;
    static Ref<JagString> DEBUG_MEMORY_UNIT;
    static Ref<JagString> DEBUG_CAHE;
    static Ref<JagString> DEBUG_FPS2;
    static Ref<JagString> DEBUG_MEM;
    static Ref<JagString> DEBUG_MEM_UNIT;
    static Ref<JagString> DEBUG_CARD;
    static Ref<JagString> QA_OP_TEST;
    static Ref<JagString> TWEENING;
    static Ref<JagString> SHIFTCLICK;
    static Ref<JagString> CARDMEM;
    static Ref<JagString> MSG_TWEENING_ENABLED;
    static Ref<JagString> MSG_SHIFTCLICK_DISABLED;
    static Ref<JagString> RECT_DEBUG_EQUALS;
    static Ref<JagString> MSG_MODEL_CACHE_SIZE;
    static Ref<JagString> MSG_MEMORY_BEFORE_CLEANUP;
    static Ref<JagString> MSG_MEMORY;
    static Ref<JagString> GC;
    static Ref<JagString> CLIENTJS5DROP;
    static Ref<JagString> FPSON;
    static Ref<JagString> MM;
    static Ref<JagString> REPLACECANVAS;
    static Ref<JagString> REBUILD;
    static Ref<JagString> WM1;
    static Ref<JagString> WM2;
    static Ref<JagString> WM3;
    static bool displayFps;
    static bool shiftClick;
    static int rectDebug;
    static bool qaOpTest;
    static Ref<JagString> RELOADPLUGINS;

    Cheat();
    virtual ~Cheat();

    static void teleport(int tileX, int tileY, int plane);
    static void execute(Ref<JagString> command);
    static void sendCheatPacket(Ref<JagString> commandLine);

    static void clinit();
};

} // namespace rt4

#endif
