#include "platform/Smaa.h"
#include "ui/Cheat.h"

#include "cache/Js5NetQueue.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/Packet.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "net/BufferedSocket.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "net/SignLink.h"
#include "ui/Chat.h"
#include "ui/DisplayMode.h"
#include "ui/SmaaMenu.h"
#include "world/CollisionMap.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<JagString> Cheat::JS5DROP;
Ref<JagString> Cheat::CLIENTDROP;
Ref<JagString> Cheat::MSG_SHIFTCLICK_ENABLED;
Ref<JagString> Cheat::COMMAND_FPS;
Ref<JagString> Cheat::BREAKCON;
Ref<JagString> Cheat::MSG_TWEENING_DISABLED;
Ref<JagString> Cheat::ERROR_TEST;
Ref<JagString> Cheat::MSG_MEMORY_AFTER_CLEANUP;
Ref<JagString> Cheat::PARTICLES;
Ref<JagString> Cheat::RECT_DEBUG;
Ref<JagString> Cheat::TELE;
Ref<JagString> Cheat::WM0;
Ref<JagString> Cheat::PCACHESIZE;
Ref<JagString> Cheat::NOCLIP;
Ref<JagString> Cheat::FPSOFF;
Ref<JagString> Cheat::DEBUG_FPS;
Ref<JagString> Cheat::DEBUG_MEMORY;
Ref<JagString> Cheat::DEBUG_MEMORY_UNIT;
Ref<JagString> Cheat::DEBUG_CAHE;
Ref<JagString> Cheat::DEBUG_FPS2;
Ref<JagString> Cheat::DEBUG_MEM;
Ref<JagString> Cheat::DEBUG_MEM_UNIT;
Ref<JagString> Cheat::DEBUG_CARD;
Ref<JagString> Cheat::QA_OP_TEST;
Ref<JagString> Cheat::TWEENING;
Ref<JagString> Cheat::SHIFTCLICK;
Ref<JagString> Cheat::CARDMEM;
Ref<JagString> Cheat::MSG_TWEENING_ENABLED;
Ref<JagString> Cheat::MSG_SHIFTCLICK_DISABLED;
Ref<JagString> Cheat::RECT_DEBUG_EQUALS;
Ref<JagString> Cheat::MSG_MODEL_CACHE_SIZE;
Ref<JagString> Cheat::MSG_MEMORY_BEFORE_CLEANUP;
Ref<JagString> Cheat::MSG_MEMORY;
Ref<JagString> Cheat::GC;
Ref<JagString> Cheat::CLIENTJS5DROP;
Ref<JagString> Cheat::FPSON;
Ref<JagString> Cheat::MM;
Ref<JagString> Cheat::REPLACECANVAS;
Ref<JagString> Cheat::REBUILD;
Ref<JagString> Cheat::WM1;
Ref<JagString> Cheat::WM2;
Ref<JagString> Cheat::WM3;
bool Cheat::displayFps = false;
bool Cheat::shiftClick;
int Cheat::rectDebug = 0;
bool Cheat::qaOpTest = false;
Ref<JagString> Cheat::RELOADPLUGINS;

void Cheat::teleport(int tileX, int tileY, int plane) {
    Ref<JagString> command = JagString::concatenate(JArray<Ref<JagString>>{TELE, JagString::parseInt(plane), JagString::COMMA, JagString::parseInt(tileX >> 6), JagString::COMMA, JagString::parseInt(tileY >> 6), JagString::COMMA, JagString::parseInt(tileX & 0x3F), JagString::COMMA, JagString::parseInt(tileY & 0x3F)});
    command->print();
    execute(command);
}

void Cheat::execute(Ref<JagString> command) {
    // This port's own, so the server isn't told: "::smaa" shows the setting, "::smaa high" changes and
    // saves it, as the graphics options do.
    std::string own = command->toLowerCase()->toString();
    if (own == "::smaa" || own.compare(0, 7, "::smaa ") == 0) {
        platform::Smaa::Preset preset = platform::Smaa::preset();
        std::string reply;
        if (own.size() > 7 && !platform::Smaa::parse(own.substr(7), preset)) {
            reply = "Use ::smaa with off, low, medium, high or ultra";
        } else {
            if (own.size() > 7) SmaaMenu::set(preset);
            reply = std::string("SMAA: ") + platform::Smaa::name(preset);
            if (!GlRenderer::enabled) reply += " but only high detail uses it";
        }
        Chat::add(nullptr, 0, JagString::text(reply));
        return;
    }
    int i = 0;
    int memory = 0;
    if (command->equalsIgnoreCase(GC)) {
        client::unloadSoft();
        for (i = 0; i < 10; i++) {
        }
        memory = (int)(([&]() -> int64_t { int64_t seq1 = jvm::runtimeTotalMemory(); return seq1 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024));
        Chat::add(nullptr, 0, JagString::concatenate(JArray<Ref<JagString>>{MSG_MEMORY, JagString::parseInt(memory), DEBUG_MEM_UNIT}));
    }
    int j = 0;
    if (command->equalsIgnoreCase(MM)) {
        client::unloadSoft();
        for (i = 0; i < 10; i++) {
        }
        memory = (int)(([&]() -> int64_t { int64_t seq2 = jvm::runtimeTotalMemory(); return seq2 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024));
        Chat::add(nullptr, 0, JagString::concatenate(JArray<Ref<JagString>>{MSG_MEMORY_BEFORE_CLEANUP, JagString::parseInt(memory), DEBUG_MEM_UNIT}));
        Player::invalidateGlModels();
        client::unloadSoft();
        for (j = 0; j < 10; j++) {
        }
        memory = (int)(([&]() -> int64_t { int64_t seq3 = jvm::runtimeTotalMemory(); return seq3 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024));
        Chat::add(nullptr, 0, JagString::concatenate(JArray<Ref<JagString>>{MSG_MEMORY_AFTER_CLEANUP, JagString::parseInt(memory), DEBUG_MEM_UNIT}));
    }
    if (command->equalsIgnoreCase(PCACHESIZE)) {
        Chat::add(nullptr, 0, JagString::concatenate(JArray<Ref<JagString>>{MSG_MODEL_CACHE_SIZE, JagString::parseInt(PlayerAppearance::getModelCacheSize())}));
    }
    if (GlRenderer::enabled && command->equalsIgnoreCase(CARDMEM)) {
        jvm::println((jvm::String("oncard_geometry:") + jvm::str(GlCleaner::onCardGeometry)));
        jvm::println((jvm::String("oncard_2d:") + jvm::str(GlCleaner::onCard2d)));
        jvm::println((jvm::String("oncard_texture:") + jvm::str(GlCleaner::onCardTexture)));
    }
    if (command->equalsIgnoreCase(CLIENTDROP)) {
        Protocol::handleConnectionLost();
    }
    if (command->equalsIgnoreCase(CLIENTJS5DROP)) {
        client::js5NetQueue->quit();
    }
    if (command->equalsIgnoreCase(JS5DROP)) {
        client::js5NetQueue->drop();
    }
    if (command->equalsIgnoreCase(BREAKCON)) {
        GameShell::signLink->breakConnection();
        Protocol::socket->breakConnection();
        client::js5NetQueue->breakConnection();
    }
    if (command->equalsIgnoreCase(REPLACECANVAS)) {
        GameShell::replaceCanvas = true;
    }
    if (command->equalsIgnoreCase(REBUILD)) {
        client::setGameState(25);
    }
    if (command->equalsIgnoreCase(FPSON)) {
        displayFps = true;
    }
    if (command->equalsIgnoreCase(FPSOFF)) {
        displayFps = false;
    }
    if (command->equalsIgnoreCase(WM0)) {
        DisplayMode::setWindowMode(false, 0, -1, -1);
    }
    if (command->equalsIgnoreCase(WM1)) {
        DisplayMode::setWindowMode(false, 1, -1, -1);
    }
    if (command->equalsIgnoreCase(WM2)) {
        DisplayMode::setWindowMode(false, 2, -1, -1);
    }
    if (command->equalsIgnoreCase(WM3)) {
        DisplayMode::setWindowMode(false, 3, 1024, 768);
    }
    if (command->equalsIgnoreCase(NOCLIP)) {
        for (i = 0; i < 4; i++) {
            for (memory = 1; memory < 103; memory++) {
                for (j = 1; j < 103; j++) {
                    PathFinder::collisionMaps[i]->flags[memory][j] = 0;
                }
            }
        }
    }
    if (command->startsWith(PARTICLES)) {
        Preferences::setParticles(command->substring(15)->parseInt());
        Preferences::write(GameShell::signLink);
        Preferences::sentToServer = false;
    }
    if (command->startsWith(COMMAND_FPS) && client::modeWhere != 0) {
        GameShell::setFpsTarget(command->substring(6)->parseInt());
    }
    if (command->equalsIgnoreCase(ERROR_TEST)) {
        throw jvm::RuntimeException();
    }
    if (command->startsWith(RECT_DEBUG)) {
        rectDebug = command->substring(12)->trim()->parseInt();
        Chat::add(nullptr, 0, JagString::concatenate(JArray<Ref<JagString>>{RECT_DEBUG_EQUALS, JagString::parseInt(rectDebug)}));
    }
    if (command->equalsIgnoreCase(QA_OP_TEST)) {
        qaOpTest = true;
    }
    if (command->equalsIgnoreCase(TWEENING)) {
        if (SeqType::applyTweening) {
            SeqType::applyTweening = false;
            Chat::add(nullptr, 0, MSG_TWEENING_DISABLED);
        } else {
            SeqType::applyTweening = true;
            Chat::add(nullptr, 0, MSG_TWEENING_ENABLED);
        }
    }
    if (command->equalsIgnoreCase(SHIFTCLICK)) {
        if (shiftClick) {
            MSG_SHIFTCLICK_DISABLED->print();
            shiftClick = false;
        } else {
            MSG_SHIFTCLICK_ENABLED->print();
            shiftClick = true;
        }
    }
    if (command->equalsIgnoreCase(RELOADPLUGINS)) {
    }
    sendCheatPacket(command);
}

void Cheat::sendCheatPacket(Ref<JagString> commandLine) {
    Protocol::outboundBuffer->p1isaac(ClientProt::CLIENT_CHEAT);
    Protocol::outboundBuffer->p1(commandLine->length() - 1);
    Protocol::outboundBuffer->pjstr(commandLine->substring(2));
}

void Cheat::clinit() {
    JS5DROP = JagString::text("::serverjs5drop");
    CLIENTDROP = JagString::text("::clientdrop");
    MSG_SHIFTCLICK_ENABLED = JagString::text("Shift-click ENABLED!");
    COMMAND_FPS = JagString::text("::fps ");
    BREAKCON = JagString::text("::breakcon");
    MSG_TWEENING_DISABLED = JagString::text("Forced tweening disabled.");
    ERROR_TEST = JagString::text("::errortest");
    MSG_MEMORY_AFTER_CLEANUP = JagString::text("Memory after cleanup=");
    PARTICLES = JagString::text("::setparticles");
    RECT_DEBUG = JagString::text("::rect_debug");
    TELE = JagString::text("::tele ");
    WM0 = JagString::text("::wm0");
    PCACHESIZE = JagString::text("::pcachesize");
    NOCLIP = JagString::text("::noclip");
    FPSOFF = JagString::text("::fpsoff");
    DEBUG_FPS = JagString::text("FPS: ");
    DEBUG_MEMORY = JagString::text("RAM: ");
    DEBUG_MEMORY_UNIT = JagString::text(" MB");
    DEBUG_CAHE = JagString::text("Cache: ");
    DEBUG_FPS2 = JagString::text("FPS: ");
    DEBUG_MEM = JagString::text("RAM: ");
    DEBUG_MEM_UNIT = JagString::text(" MB");
    DEBUG_CARD = JagString::text("GPU: ");
    QA_OP_TEST = JagString::text("::qa_op_test");
    TWEENING = JagString::text("::tween");
    SHIFTCLICK = JagString::text("::shiftclick");
    CARDMEM = JagString::text("::cardmem");
    MSG_TWEENING_ENABLED = JagString::text("Forced tweening ENABLED!");
    MSG_SHIFTCLICK_DISABLED = JagString::text("Shift-click disabled.");
    RECT_DEBUG_EQUALS = JagString::text("rect_debug=");
    MSG_MODEL_CACHE_SIZE = JagString::text("Number of player models in cache:");
    MSG_MEMORY_BEFORE_CLEANUP = JagString::text("Memory before cleanup=");
    MSG_MEMORY = JagString::text("mem=");
    GC = JagString::text("::gc");
    CLIENTJS5DROP = JagString::text("::clientjs5drop");
    FPSON = JagString::text("::fpson");
    MM = JagString::text("::mm");
    REPLACECANVAS = JagString::text("::replacecanvas");
    REBUILD = JagString::text("::rebuild");
    WM1 = JagString::text("::wm1");
    WM2 = JagString::text("::wm2");
    WM3 = JagString::text("::wm3");
    shiftClick = GlobalConfig::USE_SHIFT_CLICK;
    RELOADPLUGINS = JagString::text("::reloadplugins");
}

} // namespace rt4
