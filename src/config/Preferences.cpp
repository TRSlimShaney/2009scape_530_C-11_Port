#include "config/Preferences.h"

#include "client/Client.h"
#include <algorithm>

#include "cache/FileOnDisk.h"
#include "cache/UserFolder.h"
#include "core/Array.h"
#include "core/Owned.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/Options.h"
#include "platform/Smaa.h"
#include "world/SceneGraph.h"

namespace rt4 {

int Preferences::brightness = 3;
bool Preferences::allLevelsVisible = true;
bool Preferences::removeRoofsSelectively = true;
bool Preferences::showGroundDecorations = true;
bool Preferences::highDetailTextures = true;
bool Preferences::manyIdleAnimations = true;
bool Preferences::flickeringEffectsOn = true;
bool Preferences::manyGroundTextures = true;
bool Preferences::characterShadowsOn = true;
int Preferences::sceneryShadowsType = 2;
bool Preferences::highDetailLighting = true;
bool Preferences::highWaterDetail = true;
bool Preferences::fogEnabled = true;
int Preferences::particles = 2;
int Preferences::antiAliasingMode = 0;
int Preferences::nextAntiAliasingMode = 0;
int Preferences::windowMode = 0;
int Preferences::fullScreenWidth = 0;
int Preferences::fullScreenHeight = 0;
bool Preferences::cursorsEnabled = true;
bool Preferences::keyboardCameraEnabled = false;
bool Preferences::stereo = true;
int Preferences::soundEffectVolume = 127;
int Preferences::musicVolume = 255;
int Preferences::ambientSoundsVolume = 127;
int Preferences::lastWorldId = 0;
bool Preferences::safeMode = false;
bool Preferences::hdr = false;
int Preferences::buildArea = 0;
int Preferences::smaa = -1;
int Preferences::frameLimit = 0;
int Preferences::windowWidth = 0;
int Preferences::windowHeight = 0;
int Preferences::textureDetail = 1;
bool Preferences::sdScaling = true;
int Preferences::hudScale = 100;
int Preferences::tweening = 0;
bool Preferences::smoothMotion = true;
bool Preferences::sentToServer = true;

namespace {

typedef Preferences P;

const int VERSION = 11;
const int LENGTHS[VERSION + 1] = {19, 23, 22, 23, 24, 28, 28, 29, 30, 31, 32, 33};  // of each version, after its number

// How long the file is with each of the port's own settings, which come after the original's
enum { JAVA = 34, SMAA = 35, WINDOW = 41, TEXTURES = 42, SCALING = 43, HUD = 44, TWEENING = 45, MOTION = 46 };

struct Reader {
    Buffer& buffer;

    void byte(int& value, int least = 0, int most = 255) { value = std::max(least, std::min(buffer.g1(), most)); }
    void flag(bool& value) { value = buffer.g1() == 1; }
    void two(int& value) { value = buffer.g2(); }
    void four(int& value) { value = buffer.g4(); }
    void unused() { buffer.g1(); }
};

struct Writer {
    Buffer& buffer;

    void byte(int value, int = 0, int = 255) { buffer.p1(value); }
    void flag(bool value) { buffer.p1(value ? 1 : 0); }
    void two(int value) { buffer.p2(value); }
    void four(int value) { buffer.p4(value); }
    void unused() { buffer.p1(0); }
};

// Every setting in the order of the file, to read or to write it. Older versions have fewer.
template <typename File> void exchange(File file, int version) {
    file.byte(P::brightness, 1, 4);
    file.flag(P::allLevelsVisible);
    file.flag(P::removeRoofsSelectively);
    file.flag(P::showGroundDecorations);
    file.flag(P::highDetailTextures);
    file.flag(P::manyIdleAnimations);
    file.flag(P::flickeringEffectsOn);
    file.flag(P::manyGroundTextures);
    file.flag(P::characterShadowsOn);
    file.byte(P::sceneryShadowsType, 0, 2);
    file.flag(P::highDetailLighting);
    if (version < 2) file.unused();
    file.flag(P::highWaterDetail);
    file.flag(P::fogEnabled);
    file.byte(P::nextAntiAliasingMode, 0, 2);
    file.flag(P::stereo);
    file.byte(P::soundEffectVolume, 0, 127);
    file.byte(P::musicVolume);
    file.byte(P::ambientSoundsVolume, 0, 127);
    if (version >= 1) {
        file.two(P::fullScreenWidth);
        file.two(P::fullScreenHeight);
    }
    if (version >= 3 && version < 6) file.unused();
    if (version >= 4) file.byte(P::particles);
    if (version >= 5) file.four(P::lastWorldId);
    if (version >= 6) file.byte(P::windowMode);
    if (version >= 7) file.flag(P::safeMode);
    if (version >= 8) file.flag(P::keyboardCameraEnabled);
    if (version >= 9) file.byte(P::buildArea);
    if (version >= 10) file.flag(P::hdr);
    if (version >= 11) file.flag(P::cursorsEnabled);
}

// The port's own, as many as fit: the original client ignores what is after its settings.
template <typename File> void exchangeOwn(File file, int length) {
    if (length >= SMAA) {
        int preset = P::smaa & 0xFF;  // 255 for none
        file.byte(preset);
        P::smaa = preset <= platform::Smaa::ULTRA ? preset : -1;
    }
    if (length >= WINDOW) {
        file.two(P::frameLimit);
        file.two(P::windowWidth);
        file.two(P::windowHeight);
    }
    if (length >= TEXTURES) {
        file.byte(P::textureDetail);
        if (P::textureDetail != 2 && P::textureDetail != 4) P::textureDetail = 1;
    }
    if (length >= SCALING) file.flag(P::sdScaling);
    if (length >= HUD) {
        int fifth = P::hudScale / 5;
        file.byte(fifth);
        P::hudScale = fifth >= 20 && fifth <= 80 ? fifth * 5 : 100;
    }
    if (length >= TWEENING) {
        file.byte(P::tweening);
        if (P::tweening > 2) P::tweening = 0;
    }
    if (length >= MOTION) file.flag(P::smoothMotion);
}

} // namespace

void Preferences::decode(Buffer& buffer) {
    const int length = buffer.data.length() - buffer.offset;
    if (length < 1) return;
    const int version = buffer.g1();
    if (version > VERSION || length - 1 < LENGTHS[version]) return;
    exchange(Reader{buffer}, version);
    setAllVisibleLevels(allLevelsVisible);
    antiAliasingMode = nextAntiAliasingMode;
    if (version < VERSION) return;
    exchangeOwn(Reader{buffer}, length);
    // The option goes over the saved setting.
    if (smaa != -1 && options::get("rt4.smaa").empty()) platform::Smaa::setPreset((platform::Smaa::Preset)smaa);
}

Buffer Preferences::encode(int64_t atLeast) {
    // The original's length until one of the port's own settings is chosen
    const int needed = !smoothMotion ? MOTION : tweening != 0 ? TWEENING : hudScale != 100 ? HUD : !sdScaling ? SCALING : textureDetail != 1 ? TEXTURES
                     : frameLimit != 0 || windowWidth != 0 ? WINDOW : smaa != -1 ? SMAA : JAVA;
    int length = MOTION;
    for (const int each : {TWEENING, HUD, SCALING, TEXTURES, WINDOW, SMAA, JAVA}) {
        if (each >= needed && each >= atLeast) length = each;
    }
    Buffer buffer(length);
    buffer.p1(VERSION);
    exchange(Writer{buffer}, VERSION);
    exchangeOwn(Writer{buffer}, length);
    return buffer;
}

void Preferences::write() {
    const Owned<FileOnDisk> file = UserFolder::openPreferences();
    if (file == nullptr) return;
    try {
        const Buffer out = encode(file->length());  // the file isn't made shorter: what is past its new end would be read
        file->write(0, out.data.data(), out.offset);
    } catch (const Error&) {
    }
}

void Preferences::read() {
    setAllVisibleLevels(allLevelsVisible);
    const Owned<FileOnDisk> file = UserFolder::openPreferences();
    if (file == nullptr) return;
    try {
        const Array<int8_t> data((int)file->length());
        file->readFully(0, data.data(), data.length());
        Buffer buffer(data);
        decode(buffer);
    } catch (const Error&) {
    }
}

void Preferences::setAllVisibleLevels(bool visible) {
    allLevelsVisible = visible;
    theClient().scene.levelsHidden = !theClient().scene.allLevelsAreVisible();
}

int Preferences::toBits() {
    return (brightness & 0x7) | allLevelsVisible << 3 | removeRoofsSelectively << 4 | showGroundDecorations << 5 | highDetailTextures << 6 |
           manyIdleAnimations << 7 | flickeringEffectsOn << 8 | manyGroundTextures << 9 | characterShadowsOn << 10 | (sceneryShadowsType & 0x3) << 11 |
           highDetailLighting << 13 | highWaterDetail << 15 | fogEnabled << 16 | stereo << 19 | (soundEffectVolume != 0) << 20 |
           (musicVolume != 0) << 21 | (ambientSoundsVolume != 0) << 22 | particles << 23;
}

} // namespace rt4
