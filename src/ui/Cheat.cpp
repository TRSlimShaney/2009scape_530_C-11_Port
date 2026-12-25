#include "platform/Smaa.h"
#include "ui/Cheat.h"

#include "cache/Js5NetQueue.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/Buffer.h"
#include "core/Text.h"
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

bool Cheat::displayFps = false;
bool Cheat::shiftClick;
int Cheat::rectDebug = 0;
bool Cheat::qaOpTest = false;

void Cheat::teleport(int tileX, int tileY, int plane) {
    Text command = "::tele " + Text::number(plane) + "," + Text::number(tileX >> 6) + "," + Text::number(tileY >> 6) + "," + Text::number(tileX & 0x3F) + "," + Text::number(tileY & 0x3F);
    jvm::println(command.toUtf8());
    execute(command);
}

void Cheat::execute(Text command) {
    // This port's own, so the server isn't told: "::smaa" shows the setting, "::smaa high" changes and
    // saves it, as the graphics options do.
    std::string own = command.toLowerCase().toUtf8();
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
        Chat::add(nullptr, 0, Text(reply));
        return;
    }
    int i = 0;
    int memory = 0;
    if (command.equalsIgnoreCase("::gc")) {
        client::unloadSoft();
        for (i = 0; i < 10; i++) {
        }
        memory = (int)(([&]() -> int64_t { int64_t seq1 = jvm::runtimeTotalMemory(); return seq1 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024));
        Chat::add(nullptr, 0, "mem=" + Text::number(memory) + " MB");
    }
    int j = 0;
    if (command.equalsIgnoreCase("::mm")) {
        client::unloadSoft();
        for (i = 0; i < 10; i++) {
        }
        memory = (int)(([&]() -> int64_t { int64_t seq2 = jvm::runtimeTotalMemory(); return seq2 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024));
        Chat::add(nullptr, 0, "Memory before cleanup=" + Text::number(memory) + " MB");
        Player::invalidateGlModels();
        client::unloadSoft();
        for (j = 0; j < 10; j++) {
        }
        memory = (int)(([&]() -> int64_t { int64_t seq3 = jvm::runtimeTotalMemory(); return seq3 - jvm::runtimeFreeMemory(); }()) / INT64_C(1024));
        Chat::add(nullptr, 0, "Memory after cleanup=" + Text::number(memory) + " MB");
    }
    if (command.equalsIgnoreCase("::pcachesize")) {
        Chat::add(nullptr, 0, "Number of player models in cache:" + Text::number(PlayerAppearance::getModelCacheSize()));
    }
    if (GlRenderer::enabled && command.equalsIgnoreCase("::cardmem")) {
        jvm::println((jvm::String("oncard_geometry:") + jvm::str(GlCleaner::onCardGeometry)));
        jvm::println((jvm::String("oncard_2d:") + jvm::str(GlCleaner::onCard2d)));
        jvm::println((jvm::String("oncard_texture:") + jvm::str(GlCleaner::onCardTexture)));
    }
    if (command.equalsIgnoreCase("::clientdrop")) {
        Protocol::handleConnectionLost();
    }
    if (command.equalsIgnoreCase("::clientjs5drop")) {
        client::js5NetQueue->quit();
    }
    if (command.equalsIgnoreCase("::serverjs5drop")) {
        client::js5NetQueue->drop();
    }
    if (command.equalsIgnoreCase("::breakcon")) {
        GameShell::signLink->breakConnection();
        Protocol::socket->breakConnection();
        client::js5NetQueue->breakConnection();
    }
    if (command.equalsIgnoreCase("::replacecanvas")) {
        GameShell::replaceCanvas = true;
    }
    if (command.equalsIgnoreCase("::rebuild")) {
        client::setGameState(25);
    }
    if (command.equalsIgnoreCase("::fpson")) {
        displayFps = true;
    }
    if (command.equalsIgnoreCase("::fpsoff")) {
        displayFps = false;
    }
    if (command.equalsIgnoreCase("::wm0")) {
        DisplayMode::setWindowMode(false, 0, -1, -1);
    }
    if (command.equalsIgnoreCase("::wm1")) {
        DisplayMode::setWindowMode(false, 1, -1, -1);
    }
    if (command.equalsIgnoreCase("::wm2")) {
        DisplayMode::setWindowMode(false, 2, -1, -1);
    }
    if (command.equalsIgnoreCase("::wm3")) {
        DisplayMode::setWindowMode(false, 3, 1024, 768);
    }
    if (command.equalsIgnoreCase("::noclip")) {
        for (i = 0; i < 4; i++) {
            for (memory = 1; memory < 103; memory++) {
                for (j = 1; j < 103; j++) {
                    PathFinder::collisionMaps[i]->flags[memory][j] = 0;
                }
            }
        }
    }
    if (command.startsWith("::setparticles")) {
        Preferences::setParticles(command.substring(15).toNumber());
        Preferences::write(GameShell::signLink);
        Preferences::sentToServer = false;
    }
    if (command.startsWith("::fps ") && client::modeWhere != 0) {
        GameShell::setFpsTarget(command.substring(6).toNumber());
    }
    if (command.equalsIgnoreCase("::errortest")) {
        throw jvm::RuntimeException();
    }
    if (command.startsWith("::rect_debug")) {
        rectDebug = command.substring(12).trim().toNumber();
        Chat::add(nullptr, 0, "rect_debug=" + Text::number(rectDebug));
    }
    if (command.equalsIgnoreCase("::qa_op_test")) {
        qaOpTest = true;
    }
    if (command.equalsIgnoreCase("::tween")) {
        if (SeqType::applyTweening) {
            SeqType::applyTweening = false;
            Chat::add(nullptr, 0, "Forced tweening disabled.");
        } else {
            SeqType::applyTweening = true;
            Chat::add(nullptr, 0, "Forced tweening ENABLED!");
        }
    }
    if (command.equalsIgnoreCase("::shiftclick")) {
        if (shiftClick) {
            jvm::println(Text("Shift-click disabled.").toUtf8());
            shiftClick = false;
        } else {
            jvm::println(Text("Shift-click ENABLED!").toUtf8());
            shiftClick = true;
        }
    }
    if (command.equalsIgnoreCase("::reloadplugins")) {
    }
    sendCheatPacket(command);
}

void Cheat::sendCheatPacket(Text commandLine) {
    Protocol::outboundBuffer->p1isaac(ClientProt::CLIENT_CHEAT);
    Protocol::outboundBuffer->p1(commandLine.length() - 1);
    Protocol::outboundBuffer->pjstr(commandLine.substring(2));
}

void Cheat::clinit() {
    shiftClick = GlobalConfig::USE_SHIFT_CLICK;
}

} // namespace rt4
