// rt4/Cheat.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Cheat.h"

#include "rt4/Buffer.h"
#include "rt4/BufferedSocket.h"
#include "rt4/Chat.h"
#include "rt4/ClientProt.h"
#include "rt4/CollisionMap.h"
#include "rt4/DisplayMode.h"
#include "rt4/GameShell.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/JagString.h"
#include "rt4/Js5NetQueue.h"
#include "rt4/Packet.h"
#include "rt4/PathFinder.h"
#include "rt4/Player.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/Preferences.h"
#include "rt4/Protocol.h"
#include "rt4/SeqType.h"
#include "rt4/SignLink.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Cheat -----------------------------------------------------------------

jvm::Ref<JagString> Cheat::JS5DROP;
jvm::Ref<JagString> Cheat::CLIENTDROP;
jvm::Ref<JagString> Cheat::MSG_SHIFTCLICK_ENABLED;
jvm::Ref<JagString> Cheat::COMMAND_FPS;
jvm::Ref<JagString> Cheat::BREAKCON;
jvm::Ref<JagString> Cheat::MSG_TWEENING_DISABLED;
jvm::Ref<JagString> Cheat::ERROR_TEST;
jvm::Ref<JagString> Cheat::MSG_MEMORY_AFTER_CLEANUP;
jvm::Ref<JagString> Cheat::PARTICLES;
jvm::Ref<JagString> Cheat::RECT_DEBUG;
jvm::Ref<JagString> Cheat::TELE;
jvm::Ref<JagString> Cheat::WM0;
jvm::Ref<JagString> Cheat::PCACHESIZE;
jvm::Ref<JagString> Cheat::NOCLIP;
jvm::Ref<JagString> Cheat::FPSOFF;
jvm::Ref<JagString> Cheat::DEBUG_FPS;
jvm::Ref<JagString> Cheat::DEBUG_MEMORY;
jvm::Ref<JagString> Cheat::DEBUG_MEMORY_UNIT;
jvm::Ref<JagString> Cheat::DEBUG_CAHE;
jvm::Ref<JagString> Cheat::DEBUG_FPS2;
jvm::Ref<JagString> Cheat::DEBUG_MEM;
jvm::Ref<JagString> Cheat::DEBUG_MEM_UNIT;
jvm::Ref<JagString> Cheat::DEBUG_CARD;
jvm::Ref<JagString> Cheat::QA_OP_TEST;
jvm::Ref<JagString> Cheat::TWEENING;
jvm::Ref<JagString> Cheat::SHIFTCLICK;
jvm::Ref<JagString> Cheat::CARDMEM;
jvm::Ref<JagString> Cheat::MSG_TWEENING_ENABLED;
jvm::Ref<JagString> Cheat::MSG_SHIFTCLICK_DISABLED;
jvm::Ref<JagString> Cheat::RECT_DEBUG_EQUALS;
jvm::Ref<JagString> Cheat::MSG_MODEL_CACHE_SIZE;
jvm::Ref<JagString> Cheat::MSG_MEMORY_BEFORE_CLEANUP;
jvm::Ref<JagString> Cheat::MSG_MEMORY;
jvm::Ref<JagString> Cheat::GC;
jvm::Ref<JagString> Cheat::CLIENTJS5DROP;
jvm::Ref<JagString> Cheat::FPSON;
jvm::Ref<JagString> Cheat::MM;
jvm::Ref<JagString> Cheat::REPLACECANVAS;
jvm::Ref<JagString> Cheat::REBUILD;
jvm::Ref<JagString> Cheat::WM1;
jvm::Ref<JagString> Cheat::WM2;
jvm::Ref<JagString> Cheat::WM3;
jboolean Cheat::displayFps = false;
jboolean Cheat::shiftClick;
jint Cheat::rectDebug = 0;
jboolean Cheat::qaOpTest = false;
jvm::Ref<JagString> Cheat::RELOADPLUGINS;

Cheat::Cheat() {
}

Cheat::~Cheat() {
}

// client!en.a (IIIB)V
void Cheat::teleport(jint tileX, jint tileY, jint plane) {
    jvm::Ref<JagString> command = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Cheat::TELE, JagString::parseInt(plane), JagString::COMMA, JagString::parseInt(tileX >> 6), JagString::COMMA, JagString::parseInt(tileY >> 6), JagString::COMMA, JagString::parseInt(tileX & 0x3F), JagString::COMMA, JagString::parseInt(tileY & 0x3F)});
    command->print();
    Cheat::execute(command);
}

// client!k.a (Lclient!na;Z)V
void Cheat::execute(jvm::Ref<JagString> command) {
    RT4_NOT_PORTED("Cheat.execute(JagString)");
    /* Java:
    {
        PluginRepository.ProcessCommand(command);
        // if (LoginManager.staffModLevel >= 2) {
            int i;
            int memory;
            Runtime runtime;
            if (command.equalsIgnoreCase(GC)) {
                client.unloadSoft();
                for (i = 0; i < 10; i++) {
                    System.gc();
                }
                runtime = Runtime.getRuntime();
                memory = (int) ((runtime.totalMemory() - runtime.freeMemory()) / 1024L);
                Chat.add(null, 0, JagString.concatenate(new JagString[]{MSG_MEMORY, JagString.parseInt(memory), DEBUG_MEM_UNIT}));
            }
            int j;
            if (command.equalsIgnoreCase(MM)) {
                client.unloadSoft();
                for (i = 0; i < 10; i++) {
                    System.gc();
                }
                runtime = Runtime.getRuntime();
                memory = (int) ((runtime.totalMemory() - runtime.freeMemory()) / 1024L);
                Chat.add(null, 0, JagString.concatenate(new JagString[]{MSG_MEMORY_BEFORE_CLEANUP, JagString.parseInt(memory), DEBUG_MEM_UNIT}));
                Player.invalidateGlModels();
                client.unloadSoft();
                for (j = 0; j < 10; j++) {
                    System.gc();
                }
                memory = (int) ((runtime.totalMemory() - runtime.freeMemory()) / 1024L);
                Chat.add(null, 0, JagString.concatenate(new JagString[]{MSG_MEMORY_AFTER_CLEANUP, JagString.parseInt(memory), DEBUG_MEM_UNIT}));
            }
            if (command.equalsIgnoreCase(PCACHESIZE)) {
                Chat.add(null, 0, JagString.concatenate(new JagString[]{MSG_MODEL_CACHE_SIZE, JagString.parseInt(PlayerAppearance.getModelCacheSize())}));
            }
            if (GlRenderer.enabled && command.equalsIgnoreCase(CARDMEM)) {
                System.out.println("oncard_geometry:" + GlCleaner.onCardGeometry);
                System.out.println("oncard_2d:" + GlCleaner.onCard2d);
                System.out.println("oncard_texture:" + GlCleaner.onCardTexture);
            }
            if (command.equalsIgnoreCase(CLIENTDROP)) {
                Protocol.handleConnectionLost();
            }
            if (command.equalsIgnoreCase(CLIENTJS5DROP)) {
                client.js5NetQueue.quit();
            }
            if (command.equalsIgnoreCase(JS5DROP)) {
                client.js5NetQueue.drop();
            }
            if (command.equalsIgnoreCase(BREAKCON)) {
                GameShell.signLink.breakConnection();
                Protocol.socket.breakConnection();
                client.js5NetQueue.breakConnection();
            }
            if (command.equalsIgnoreCase(REPLACECANVAS)) {
                GameShell.replaceCanvas = true;
            }
            if (command.equalsIgnoreCase(REBUILD)) {
                client.setGameState(25);
            }
            if (command.equalsIgnoreCase(FPSON)) {
                displayFps = true;
            }
            if (command.equalsIgnoreCase(FPSOFF)) {
                displayFps = false;
            }
            if (command.equalsIgnoreCase(WM0)) {
                DisplayMode.setWindowMode(false, 0, -1, -1);
            }
            if (command.equalsIgnoreCase(WM1)) {
                DisplayMode.setWindowMode(false, 1, -1, -1);
            }
            if (command.equalsIgnoreCase(WM2)) {
                DisplayMode.setWindowMode(false, 2, -1, -1);
            }
            if (command.equalsIgnoreCase(WM3)) {
                DisplayMode.setWindowMode(false, 3, 1024, 768);
            }
            if (command.equalsIgnoreCase(NOCLIP)) {
                for (i = 0; i < 4; i++) {
                    for (memory = 1; memory < 103; memory++) {
                        for (j = 1; j < 103; j++) {
                            PathFinder.collisionMaps[i].flags[memory][j] = 0;
                        }
                    }
                }
            }
            if (command.startsWith(PARTICLES)) {
                Preferences.setParticles(command.substring(15).parseInt());
                Preferences.write(GameShell.signLink);
                Preferences.sentToServer = false;
            }
            if (command.startsWith(COMMAND_FPS) && client.modeWhere != 0) {
                GameShell.setFpsTarget(command.substring(6).parseInt());
            }
            if (command.equalsIgnoreCase(ERROR_TEST)) {
                throw new RuntimeException();
            }
            if (command.startsWith(RECT_DEBUG)) {
                rectDebug = command.substring(12).trim().parseInt();
                Chat.add(null, 0, JagString.concatenate(new JagString[]{RECT_DEBUG_EQUALS, JagString.parseInt(rectDebug)}));
            }
            if (command.equalsIgnoreCase(QA_OP_TEST)) {
                qaOpTest = true;
            }
            if (command.equalsIgnoreCase(TWEENING)) {
                if (SeqType.applyTweening) {
                    SeqType.applyTweening = false;
                    Chat.add(null, 0, MSG_TWEENING_DISABLED);
                } else {
                    SeqType.applyTweening = true;
                    Chat.add(null, 0, MSG_TWEENING_ENABLED);
                }
            }
            if (command.equalsIgnoreCase(SHIFTCLICK)) {
                if (shiftClick) {
                    MSG_SHIFTCLICK_DISABLED.print();
                    shiftClick = false;
                } else {
                    MSG_SHIFTCLICK_ENABLED.print();
                    shiftClick = true;
                }
            }

        if (command.equalsIgnoreCase(RELOADPLUGINS)) {
            PluginRepository.reloadPlugins();
        }
        //}
        sendCheatPacket(command);
    }
    */
}

void Cheat::sendCheatPacket(jvm::Ref<JagString> commandLine) {
    Protocol::outboundBuffer->p1isaac(ClientProt::CLIENT_CHEAT);
    Protocol::outboundBuffer->p1(commandLine->length() - 1);
    Protocol::outboundBuffer->pjstr(commandLine->substring(2));
}

// static initializers, in Java's textual order
void Cheat::clinit() {
    JS5DROP = JagString::parse(jvm::String("::serverjs5drop"));
    CLIENTDROP = JagString::parse(jvm::String("::clientdrop"));
    MSG_SHIFTCLICK_ENABLED = JagString::parse(jvm::String("Shift)2click ENABLED(Q"));
    COMMAND_FPS = JagString::parse(jvm::String("::fps "));
    BREAKCON = JagString::parse(jvm::String("::breakcon"));
    MSG_TWEENING_DISABLED = JagString::parse(jvm::String("Forced tweening disabled)3"));
    ERROR_TEST = JagString::parse(jvm::String("::errortest"));
    MSG_MEMORY_AFTER_CLEANUP = JagString::parse(jvm::String("Memory after cleanup="));
    PARTICLES = JagString::parse(jvm::String("::setparticles"));
    RECT_DEBUG = JagString::parse(jvm::String("::rect_debug"));
    TELE = JagString::parse(jvm::String("::tele "));
    WM0 = JagString::parse(jvm::String("::wm0"));
    PCACHESIZE = JagString::parse(jvm::String("::pcachesize"));
    NOCLIP = JagString::parse(jvm::String("::noclip"));
    FPSOFF = JagString::parse(jvm::String("::fpsoff"));
    DEBUG_FPS = JagString::parse(jvm::String("FPS: "));
    DEBUG_MEMORY = JagString::parse(jvm::String("RAM: "));
    DEBUG_MEMORY_UNIT = JagString::parse(jvm::String(" MB"));
    DEBUG_CAHE = JagString::parse(jvm::String("Cache: "));
    DEBUG_FPS2 = JagString::parse(jvm::String("FPS: "));
    DEBUG_MEM = JagString::parse(jvm::String("RAM: "));
    DEBUG_MEM_UNIT = JagString::parse(jvm::String(" MB"));
    DEBUG_CARD = JagString::parse(jvm::String("GPU: "));
    QA_OP_TEST = JagString::parse(jvm::String("::qa_op_test"));
    TWEENING = JagString::parse(jvm::String("::tween"));
    SHIFTCLICK = JagString::parse(jvm::String("::shiftclick"));
    CARDMEM = JagString::parse(jvm::String("::cardmem"));
    MSG_TWEENING_ENABLED = JagString::parse(jvm::String("Forced tweening ENABLED(Q"));
    MSG_SHIFTCLICK_DISABLED = JagString::parse(jvm::String("Shift)2click disabled)3"));
    RECT_DEBUG_EQUALS = JagString::parse(jvm::String("rect_debug="));
    MSG_MODEL_CACHE_SIZE = JagString::parse(jvm::String("Number of player models in cache:"));
    MSG_MEMORY_BEFORE_CLEANUP = JagString::parse(jvm::String("Memory before cleanup="));
    MSG_MEMORY = JagString::parse(jvm::String("mem="));
    GC = JagString::parse(jvm::String("::gc"));
    CLIENTJS5DROP = JagString::parse(jvm::String("::clientjs5drop"));
    FPSON = JagString::parse(jvm::String("::fpson"));
    MM = JagString::parse(jvm::String("::mm"));
    REPLACECANVAS = JagString::parse(jvm::String("::replacecanvas"));
    REBUILD = JagString::parse(jvm::String("::rebuild"));
    WM1 = JagString::parse(jvm::String("::wm1"));
    WM2 = JagString::parse(jvm::String("::wm2"));
    WM3 = JagString::parse(jvm::String("::wm3"));
    shiftClick = GlobalConfig::USE_SHIFT_CLICK;
    RELOADPLUGINS = JagString::parse(jvm::String("::reloadplugins"));
}


} // namespace rt4
