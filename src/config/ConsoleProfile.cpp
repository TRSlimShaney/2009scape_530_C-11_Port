#include "config/ConsoleProfile.h"

#include <string>

#include "config/Preferences.h"
#include "core/PortFile.h"
#include "platform/Smaa.h"

namespace rt4 {

namespace {
const char* const FILE_NAME = "console.txt";
const char* const WIDE = "widescreen=on";
const char* const MAP_ALWAYS = "minimap=always";
const char* const LOGIN_PICTURE = "login=picture";
const char* const ROUGH_EDGES = "edges=rough";
} // namespace

bool ConsoleProfile::isOn_ = false;
bool ConsoleProfile::isSd_ = false;
bool ConsoleProfile::isWide_ = false;
bool ConsoleProfile::hasLargeView_ = false;
bool ConsoleProfile::isInGame_ = false;
bool ConsoleProfile::hasMapAlways_ = false;
bool ConsoleProfile::hasLoginScene_ = false;
bool ConsoleProfile::wantsLoginScene_ = true;
bool ConsoleProfile::hasSmoothEdges_ = true;

bool ConsoleProfile::setInGame(bool inGame) {
    const bool wasNative = isNative();
    isInGame_ = inGame;
    return isNative() != wasNative;
}

void ConsoleProfile::load() {
    const std::string saved = PortFile::read(FILE_NAME);
    isWide_ = saved.find(WIDE) != std::string::npos;
    hasMapAlways_ = saved.find(MAP_ALWAYS) != std::string::npos;
    wantsLoginScene_ = saved.find(LOGIN_PICTURE) == std::string::npos;
    hasSmoothEdges_ = saved.find(ROUGH_EDGES) == std::string::npos;
}

void ConsoleProfile::save() { PortFile::write(FILE_NAME, std::string(isWide_ ? WIDE : "widescreen=off") + "\n" + (hasMapAlways_ ? MAP_ALWAYS : "minimap=held") + "\n" + (wantsLoginScene_ ? "login=world" : LOGIN_PICTURE) + "\n" + (hasSmoothEdges_ ? "edges=smooth" : ROUGH_EDGES) + "\n"); }

void ConsoleProfile::fix(Preferences& p) {
    p.windowMode = isSd() ? 0 : 2;  // HD as large as the window
    p.windowWidth = p.windowHeight = 0;
    p.hudScale = 100;
    p.sdScaling = true;
    p.safeMode = false;
    if (p.frameLimit != SLOW && p.frameLimit != FAST) p.frameLimit = p.frameLimit > 0 && p.frameLimit < SLOW ? +SLOW : +FAST;
}

void ConsoleProfile::setFrameTarget(Preferences& p, int fps) {
    p.frameLimit = fps;
    p.renderDistance = fps == SLOW ? Preferences::DRAW_NEAR : Preferences::DRAW_TINY;
}

void ConsoleProfile::begin(Preferences& p) {
    setFrameTarget(p, SLOW);
    p.distanceFog = p.fogEnabled = true;  // hides how near the end is
    p.highDetailTextures = isSd();        // in low detail all are 64 pixels wide. A PlayStation 2 takes as long for 128.
    p.textureDetail = 1;
    p.antiAliasingMode = p.nextAntiAliasingMode = 0;
    p.smaa = platform::Smaa::OFF;
    platform::Smaa::setPreset(platform::Smaa::OFF);
    p.highDetailLighting = false;
    p.highWaterDetail = false;
    p.sceneryShadowsType = 0;             // but people and animals have theirs
    p.characterShadowsOn = true;
    p.showGroundDecorations = isSd();     // all of a kind share a light model there (LocModels)
    p.flickeringEffectsOn = false;
    p.particles = 0;
    fix(p);
}

} // namespace rt4
