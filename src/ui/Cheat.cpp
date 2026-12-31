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
#include "graphics/Rasteriser.h"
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

void say(Client& client, const Text& message) { client.chat.add(nullptr, 0, message); }

Text usedMemory() { return Text::number(GameShell::USED_MEMORY / 1024) + " MB"; }

void showMemory(Client& client, const Text&) {
    Caches::removeOld(client);
    say(client, "mem=" + usedMemory());
}

void cleanUpMemory(Client& client, const Text&) {
    Caches::removeOld(client);
    say(client, "Memory before cleanup=" + usedMemory());
    Caches::removeOld(client);
    say(client, "Memory after cleanup=" + usedMemory());
}

void showCardMemory(Client& client, const Text&) {
    if (!client.gl.enabled) return;
    printLine("oncard_geometry:" + std::to_string(client.glCleaner.onCardGeometry));
    printLine("oncard_2d:" + std::to_string(client.glCleaner.onCard2d));
    printLine("oncard_texture:" + std::to_string(client.glCleaner.onCardTexture));
}

void breakConnections(Client& client, const Text&) {
    Connection::refuseNew(client);
    client.protocol.socket->breakOff();
    client.archives.netQueue->breakConnection();
}

void walkThroughWalls(Client& client, const Text&) {
    for (int plane = 0; plane < 4; plane++) {
        for (int x = 1; x < 103; x++) for (int y = 1; y < 103; y++) client.pathFinder.collisionMaps.at(plane)->flags.at(x, y) = 0;
    }
}

void setParticles(Client& client, const Text& level) {
    client.preferences.particles = level.trim().toNumber();
    client.preferences.write();
    client.preferences.sentToServer = false;
}

void debugRectangles(Client& client, const Text& mode) {
    client.cheats.rectDebug = mode.trim().toNumber();
    say(client, "rect_debug=" + Text::number(client.cheats.rectDebug));
}

void toggleTweening(Client& client, const Text&) {
    client.seqTypes.applyTweening = !client.seqTypes.applyTweening;
    say(client, client.seqTypes.applyTweening ? "Forced tweening ENABLED!" : "Forced tweening disabled.");
}

void toggleShiftClick(Client& client, const Text&) {
    client.cheats.shiftClick = !client.cheats.shiftClick;
    printLine(client.cheats.shiftClick ? "Shift-click ENABLED!" : "Shift-click disabled.");
}

// Not in the original: what is seen now, for the test program for a PlayStation 2 (ps2/README.md)
void saveScene(Client& client, const Text&) {
    say(client, client.rasteriser.saveScene("scene.rt4s") ? "The scene goes to scene.rt4s." : "Only a client with -Drt4.console=sd -Drt4.depth can save its scene.");
}

const struct {
    const char* name;
    bool takesMore;  // something comes after it
    void (*run)(Client& client, const Text& rest);
} COMMANDS[] = {
    {"::gc", false, showMemory},
    {"::mm", false, cleanUpMemory},
    {"::pcachesize", false, [](Client& client, const Text&) { say(client, "Number of player models in cache:" + Text::number(client.playerModels.count())); }},
    {"::cardmem", false, showCardMemory},
    {"::clientdrop", false, [](Client& client, const Text&) { client.protocol.handleConnectionLost(); }},
    {"::clientjs5drop", false, [](Client& client, const Text&) { client.archives.netQueue->quit(); }},
    {"::serverjs5drop", false, [](Client& client, const Text&) { client.archives.netQueue->drop(); }},
    {"::breakcon", false, breakConnections},
    {"::replacecanvas", false, [](Client& client, const Text&) { client.replaceCanvas = true; }},
    {"::rebuild", false, [](Client& client, const Text&) { client.setState(Client::LOADING_MAP); }},
    {"::fpson", false, [](Client& client, const Text&) { client.cheats.displayFps = true; }},
    {"::fpsoff", false, [](Client& client, const Text&) { client.cheats.displayFps = false; }},
    {"::fps ", true, [](Client& client, const Text& rate) { if (client.modeWhere != 0) client.setFpsTarget(rate.toNumber()); }},
    {"::wm0", false, [](Client& client, const Text&) { client.displayMode.setWindowMode(false, 0, -1, -1); }},
    {"::wm1", false, [](Client& client, const Text&) { client.displayMode.setWindowMode(false, 1, -1, -1); }},
    {"::wm2", false, [](Client& client, const Text&) { client.displayMode.setWindowMode(false, 2, -1, -1); }},
    {"::wm3", false, [](Client& client, const Text&) { client.displayMode.setWindowMode(false, 3, 1024, 768); }},
    {"::noclip", false, walkThroughWalls},
    {"::setparticles", true, setParticles},
    {"::errortest", false, [](Client& client, const Text&) { throw Error(); }},
    {"::rect_debug", true, debugRectangles},
    {"::qa_op_test", false, [](Client& client, const Text&) { client.cheats.qaOpTest = true; }},
    {"::tween", false, toggleTweening},
    {"::shiftclick", false, toggleShiftClick},
    {"::savescene", false, saveScene},
};

// "::smaa" shows the setting; "::smaa high" changes and saves it, as the graphics options do.
void setSmaa(Client& client, const std::string& level) {
    platform::Smaa::Preset preset = platform::Smaa::preset();
    if (!level.empty() && !platform::Smaa::parse(level, preset)) return say(client, "Use ::smaa with off, low, medium, high or ultra");
    if (!level.empty()) client.smaaMenu.set(preset);
    say(client, Text("SMAA: ") + platform::Smaa::name(preset) + (client.gl.enabled ? "" : " but only high detail uses it"));
}

void sendToServer(Client& client, const Text& command) {
    client.protocol.outboundBuffer.p1isaac(ClientProt::CLIENT_CHEAT);
    client.protocol.outboundBuffer.p1(command.length() - 1);
    client.protocol.outboundBuffer.pjstr(command.substring(2));
}

} // namespace

void Cheat::execute(const Text& command) {
    // This one is the port's own, so the server isn't told.
    if (command.equalsIgnoreCase("::smaa")) return setSmaa(client_, "");
    if (command.startsWithIgnoreCase("::smaa ")) return setSmaa(client_, command.substring(7).toLowerCase().toUtf8());

    for (const auto& one : COMMANDS) {
        const Text name = one.name;
        if (one.takesMore ? command.startsWith(name) : command.equalsIgnoreCase(name)) one.run(client_, one.takesMore ? command.substring(name.length()) : Text());
    }
    sendToServer(client_, command);
}

void Cheat::teleport(int tileX, int tileY, int plane) {
    const Text command = "::tele " + Text::number(plane) + "," + Text::number(tileX >> 6) + "," + Text::number(tileY >> 6) + "," + Text::number(tileX & 63) + "," + Text::number(tileY & 63);
    printLine(command.toUtf8());
    execute(command);
}

bool Cheat::isTeleportKeyDown() {
    return client_.login.staffModLevel > 0 && client_.keyboard.pressedKeys.at(Keyboard::KEY_CTRL) && client_.keyboard.pressedKeys.at(Keyboard::KEY_SHIFT);
}

} // namespace rt4
