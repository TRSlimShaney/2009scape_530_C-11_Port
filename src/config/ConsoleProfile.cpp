#include "config/ConsoleProfile.h"

#include <cstdio>
#include <string>

#include "config/Preferences.h"
#include "core/PortFile.h"
#include "platform/Smaa.h"

namespace rt4 {

namespace {
const char* const FILE_NAME = "console.txt";
const char* const WIDE = "widescreen=on";
const std::string FRAME_LIMIT = "frameLimit=";
} // namespace

bool ConsoleProfile::isOn_ = false;
bool ConsoleProfile::isSd_ = false;
bool ConsoleProfile::isWide_ = false;
bool ConsoleProfile::hasLargeView_ = false;
int ConsoleProfile::frameLimit_ = 30;

void ConsoleProfile::read(const std::string& settings) {
    isWide_ = settings.find(WIDE) != std::string::npos;
    const size_t at = settings.find(FRAME_LIMIT);
    int limit = 0;
    if (at == std::string::npos || std::sscanf(settings.c_str() + at + FRAME_LIMIT.size(), "%d", &limit) != 1 || limit < 0 || (limit > 0 && limit < 15)) limit = 30;
    frameLimit_ = limit;
}

std::string ConsoleProfile::settings() { return (isWide_ ? WIDE : "widescreen=off") + ("\n" + FRAME_LIMIT) + std::to_string(frameLimit_) + "\n"; }

void ConsoleProfile::load() { read(PortFile::read(FILE_NAME)); }
void ConsoleProfile::save() { PortFile::write(FILE_NAME, settings()); }

void ConsoleProfile::apply(Preferences& p) {
    p.windowMode = isSd() ? 0 : 2;  // HD as large as the window
    p.windowWidth = p.windowHeight = 0;
    p.hudScale = 100;
    p.safeMode = false;
    p.frameLimit = isSd() && (frameLimit_ == 0 || frameLimit_ > 30) ? 30 : frameLimit_;  // the file may be from HD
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
}

} // namespace rt4
