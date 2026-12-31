#include "config/ConsoleProfile.h"

#include <string>

#include "config/Preferences.h"
#include "core/PortFile.h"
#include "platform/Smaa.h"

namespace rt4 {

namespace {
const char* const FILE_NAME = "console.txt";
const char* const WIDE = "widescreen=on";
} // namespace

bool ConsoleProfile::isOn_ = false;
bool ConsoleProfile::isSd_ = false;
bool ConsoleProfile::isWide_ = false;
bool ConsoleProfile::hasLargeView_ = false;

void ConsoleProfile::load() { isWide_ = PortFile::read(FILE_NAME).find(WIDE) != std::string::npos; }
void ConsoleProfile::save() { PortFile::write(FILE_NAME, isWide_ ? std::string(WIDE) + "\n" : "widescreen=off\n"); }

void ConsoleProfile::fix(Preferences& p) {
    p.windowMode = isSd() ? 0 : 2;  // HD as large as the window
    p.windowWidth = p.windowHeight = 0;
    p.hudScale = 100;
    p.sdScaling = true;
    p.safeMode = false;
    if (isSd() && (p.frameLimit < 15 || p.frameLimit > 30)) p.frameLimit = 30;
}

void ConsoleProfile::begin(Preferences& p) {
    p.frameLimit = 30;
    p.renderDistance = Preferences::DRAW_TINY;
    p.distanceFog = p.fogEnabled = true;  // hides how near the end is
    p.highDetailTextures = false;         // all are 64 pixels wide
    p.textureDetail = 1;
    p.antiAliasingMode = p.nextAntiAliasingMode = 0;
    p.smaa = platform::Smaa::OFF;
    platform::Smaa::setPreset(platform::Smaa::OFF);
    p.highDetailLighting = false;
    p.highWaterDetail = false;
    p.sceneryShadowsType = 0;
    p.showGroundDecorations = false;
    p.flickeringEffectsOn = false;
    p.particles = 0;
    fix(p);
}

} // namespace rt4
