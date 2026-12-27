#include "ui/Cheat.h"

#include <string>

#include "client/Archives.h"
#include "client/Caches.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "cache/Js5NetQueue.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "core/Packet.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "net/ClientProt.h"
#include "net/Connection.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "platform/Smaa.h"
#include "ui/Chat.h"
#include "ui/DisplayMode.h"
#include "ui/Keyboard.h"
#include "ui/SmaaMenu.h"
#include "world/PathFinder.h"
#include "world/PlayerAppearance.h"
#include "config/SeqTypeList.h"

namespace rt4 {


namespace {

void say(const Text& message) { theClient().chat.add(nullptr, 0, message); }

Text usedMemory() { return Text::number(GameShell::USED_MEMORY / 1024) + " MB"; }

void showMemory(const Text&) {
    Caches::removeOld();
    say("mem=" + usedMemory());
}

void cleanUpMemory(const Text&) {
    Caches::removeOld();
    say("Memory before cleanup=" + usedMemory());
    Caches::removeOld();
    say("Memory after cleanup=" + usedMemory());
}

void showCardMemory(const Text&) {
    if (!theClient().gl.enabled) return;
    printLine("oncard_geometry:" + std::to_string(theClient().glCleaner.onCardGeometry));
    printLine("oncard_2d:" + std::to_string(theClient().glCleaner.onCard2d));
    printLine("oncard_texture:" + std::to_string(theClient().glCleaner.onCardTexture));
}

void breakConnections(const Text&) {
    Connection::refuseNew();
    theClient().protocol.socket->breakOff();
    theClient().archives.netQueue->breakConnection();
}

void walkThroughWalls(const Text&) {
    for (int plane = 0; plane < 4; plane++) {
        for (int x = 1; x < 103; x++) for (int y = 1; y < 103; y++) theClient().pathFinder.collisionMaps.at(plane)->flags.at(x, y) = 0;
    }
}

void setParticles(const Text& level) {
    theClient().preferences.particles = level.trim().toNumber();
    theClient().preferences.write();
    theClient().preferences.sentToServer = false;
}

void debugRectangles(const Text& mode) {
    theClient().cheats.rectDebug = mode.trim().toNumber();
    say("rect_debug=" + Text::number(theClient().cheats.rectDebug));
}

void toggleTweening(const Text&) {
    theClient().seqTypes.applyTweening = !theClient().seqTypes.applyTweening;
    say(theClient().seqTypes.applyTweening ? "Forced tweening ENABLED!" : "Forced tweening disabled.");
}

void toggleShiftClick(const Text&) {
    theClient().cheats.shiftClick = !theClient().cheats.shiftClick;
    printLine(theClient().cheats.shiftClick ? "Shift-click ENABLED!" : "Shift-click disabled.");
}

const struct {
    const char* name;
    bool takesMore;  // something comes after it
    void (*run)(const Text& rest);
} COMMANDS[] = {
    {"::gc", false, showMemory},
    {"::mm", false, cleanUpMemory},
    {"::pcachesize", false, [](const Text&) { say("Number of player models in cache:" + Text::number(PlayerAppearance::getModelCacheSize())); }},
    {"::cardmem", false, showCardMemory},
    {"::clientdrop", false, [](const Text&) { theClient().protocol.handleConnectionLost(); }},
    {"::clientjs5drop", false, [](const Text&) { theClient().archives.netQueue->quit(); }},
    {"::serverjs5drop", false, [](const Text&) { theClient().archives.netQueue->drop(); }},
    {"::breakcon", false, breakConnections},
    {"::replacecanvas", false, [](const Text&) { theClient().replaceCanvas = true; }},
    {"::rebuild", false, [](const Text&) { theClient().setState(Client::LOADING_MAP); }},
    {"::fpson", false, [](const Text&) { theClient().cheats.displayFps = true; }},
    {"::fpsoff", false, [](const Text&) { theClient().cheats.displayFps = false; }},
    {"::fps ", true, [](const Text& rate) { if (theClient().modeWhere != 0) theClient().setFpsTarget(rate.toNumber()); }},
    {"::wm0", false, [](const Text&) { theClient().displayMode.setWindowMode(false, 0, -1, -1); }},
    {"::wm1", false, [](const Text&) { theClient().displayMode.setWindowMode(false, 1, -1, -1); }},
    {"::wm2", false, [](const Text&) { theClient().displayMode.setWindowMode(false, 2, -1, -1); }},
    {"::wm3", false, [](const Text&) { theClient().displayMode.setWindowMode(false, 3, 1024, 768); }},
    {"::noclip", false, walkThroughWalls},
    {"::setparticles", true, setParticles},
    {"::errortest", false, [](const Text&) { throw Error(); }},
    {"::rect_debug", true, debugRectangles},
    {"::qa_op_test", false, [](const Text&) { theClient().cheats.qaOpTest = true; }},
    {"::tween", false, toggleTweening},
    {"::shiftclick", false, toggleShiftClick},
};

// "::smaa" shows the setting; "::smaa high" changes and saves it, as the graphics options do.
void setSmaa(const std::string& level) {
    platform::Smaa::Preset preset = platform::Smaa::preset();
    if (!level.empty() && !platform::Smaa::parse(level, preset)) return say("Use ::smaa with off, low, medium, high or ultra");
    if (!level.empty()) theClient().smaaMenu.set(preset);
    say(Text("SMAA: ") + platform::Smaa::name(preset) + (theClient().gl.enabled ? "" : " but only high detail uses it"));
}

void sendToServer(const Text& command) {
    theClient().protocol.outboundBuffer.p1isaac(ClientProt::CLIENT_CHEAT);
    theClient().protocol.outboundBuffer.p1(command.length() - 1);
    theClient().protocol.outboundBuffer.pjstr(command.substring(2));
}

} // namespace

void Cheat::execute(const Text& command) {
    // This one is the port's own, so the server isn't told.
    if (command.equalsIgnoreCase("::smaa")) return setSmaa("");
    if (command.startsWithIgnoreCase("::smaa ")) return setSmaa(command.substring(7).toLowerCase().toUtf8());

    for (const auto& one : COMMANDS) {
        const Text name = one.name;
        if (one.takesMore ? command.startsWith(name) : command.equalsIgnoreCase(name)) one.run(one.takesMore ? command.substring(name.length()) : Text());
    }
    sendToServer(command);
}

void Cheat::teleport(int tileX, int tileY, int plane) {
    const Text command = "::tele " + Text::number(plane) + "," + Text::number(tileX >> 6) + "," + Text::number(tileY >> 6) + "," + Text::number(tileX & 63) + "," + Text::number(tileY & 63);
    printLine(command.toUtf8());
    execute(command);
}

bool Cheat::isTeleportKeyDown() {
    return theClient().login.staffModLevel > 0 && theClient().keyboard.pressedKeys.at(Keyboard::KEY_CTRL) && theClient().keyboard.pressedKeys.at(Keyboard::KEY_SHIFT);
}

} // namespace rt4
