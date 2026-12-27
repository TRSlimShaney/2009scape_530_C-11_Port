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
    file.byte(theClient().preferences.brightness, 1, 4);
    file.flag(theClient().preferences.allLevelsVisible);
    file.flag(theClient().preferences.removeRoofsSelectively);
    file.flag(theClient().preferences.showGroundDecorations);
    file.flag(theClient().preferences.highDetailTextures);
    file.flag(theClient().preferences.manyIdleAnimations);
    file.flag(theClient().preferences.flickeringEffectsOn);
    file.flag(theClient().preferences.manyGroundTextures);
    file.flag(theClient().preferences.characterShadowsOn);
    file.byte(theClient().preferences.sceneryShadowsType, 0, 2);
    file.flag(theClient().preferences.highDetailLighting);
    if (version < 2) file.unused();
    file.flag(theClient().preferences.highWaterDetail);
    file.flag(theClient().preferences.fogEnabled);
    file.byte(theClient().preferences.nextAntiAliasingMode, 0, 2);
    file.flag(theClient().preferences.stereo);
    file.byte(theClient().preferences.soundEffectVolume, 0, 127);
    file.byte(theClient().preferences.musicVolume);
    file.byte(theClient().preferences.ambientSoundsVolume, 0, 127);
    if (version >= 1) {
        file.two(theClient().preferences.fullScreenWidth);
        file.two(theClient().preferences.fullScreenHeight);
    }
    if (version >= 3 && version < 6) file.unused();
    if (version >= 4) file.byte(theClient().preferences.particles);
    if (version >= 5) file.four(theClient().preferences.lastWorldId);
    if (version >= 6) file.byte(theClient().preferences.windowMode);
    if (version >= 7) file.flag(theClient().preferences.safeMode);
    if (version >= 8) file.flag(theClient().preferences.keyboardCameraEnabled);
    if (version >= 9) file.byte(theClient().preferences.buildArea);
    if (version >= 10) file.flag(theClient().preferences.hdr);
    if (version >= 11) file.flag(theClient().preferences.cursorsEnabled);
}

// The port's own, as many as fit: the original client ignores what is after its settings.
template <typename File> void exchangeOwn(File file, int length) {
    if (length >= SMAA) {
        int preset = theClient().preferences.smaa & 0xFF;  // 255 for none
        file.byte(preset);
        theClient().preferences.smaa = preset <= platform::Smaa::ULTRA ? preset : -1;
    }
    if (length >= WINDOW) {
        file.two(theClient().preferences.frameLimit);
        file.two(theClient().preferences.windowWidth);
        file.two(theClient().preferences.windowHeight);
    }
    if (length >= TEXTURES) {
        file.byte(theClient().preferences.textureDetail);
        if (theClient().preferences.textureDetail != 2 && theClient().preferences.textureDetail != 4) theClient().preferences.textureDetail = 1;
    }
    if (length >= SCALING) file.flag(theClient().preferences.sdScaling);
    if (length >= HUD) {
        int fifth = theClient().preferences.hudScale / 5;
        file.byte(fifth);
        theClient().preferences.hudScale = fifth >= 20 && fifth <= 80 ? fifth * 5 : 100;
    }
    if (length >= TWEENING) {
        file.byte(theClient().preferences.tweening);
        if (theClient().preferences.tweening > 2) theClient().preferences.tweening = 0;
    }
    if (length >= MOTION) file.flag(theClient().preferences.smoothMotion);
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
