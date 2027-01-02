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
#include "config/ConsoleProfile.h"
#include "config/GlobalConfig.h"
#include "platform/Smaa.h"
#include "world/SceneGraph.h"

namespace rt4 {


namespace {

typedef Preferences P;

const int VERSION = 11;
const int LENGTHS[VERSION + 1] = {19, 23, 22, 23, 24, 28, 28, 29, 30, 31, 32, 33};  // of each version, after its number

// How long the file is with each of the port's own settings, which come after the original's
enum { JAVA = 34, SMAA = 35, WINDOW = 41, TEXTURES = 42, SCALING = 43, HUD = 44, TWEENING = 45, MOTION = 46, DISTANCE = 47, FOG = 48, SD_WINDOW = 49 };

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
template <typename File> void exchange(Client& client, File file, int version) {
    file.byte(client.preferences.brightness, 1, 4);
    file.flag(client.preferences.allLevelsVisible);
    file.flag(client.preferences.removeRoofsSelectively);
    file.flag(client.preferences.showGroundDecorations);
    file.flag(client.preferences.highDetailTextures);
    file.flag(client.preferences.manyIdleAnimations);
    file.flag(client.preferences.flickeringEffectsOn);
    file.flag(client.preferences.manyGroundTextures);
    file.flag(client.preferences.characterShadowsOn);
    file.byte(client.preferences.sceneryShadowsType, 0, 2);
    file.flag(client.preferences.highDetailLighting);
    if (version < 2) file.unused();
    file.flag(client.preferences.highWaterDetail);
    file.flag(client.preferences.fogEnabled);
    file.byte(client.preferences.nextAntiAliasingMode, 0, 2);
    file.flag(client.preferences.stereo);
    file.byte(client.preferences.soundEffectVolume, 0, 127);
    file.byte(client.preferences.musicVolume);
    file.byte(client.preferences.ambientSoundsVolume, 0, 127);
    if (version >= 1) {
        file.two(client.preferences.fullScreenWidth);
        file.two(client.preferences.fullScreenHeight);
    }
    if (version >= 3 && version < 6) file.unused();
    if (version >= 4) file.byte(client.preferences.particles);
    if (version >= 5) file.four(client.preferences.lastWorldId);
    if (version >= 6) file.byte(client.preferences.windowMode);
    if (version >= 7) file.flag(client.preferences.safeMode);
    if (version >= 8) file.flag(client.preferences.keyboardCameraEnabled);
    if (version >= 9) file.byte(client.preferences.buildArea);
    if (version >= 10) file.flag(client.preferences.hdr);
    if (version >= 11) file.flag(client.preferences.cursorsEnabled);
}

// The port's own, as many as fit: the original client ignores what is after its settings.
template <typename File> void exchangeOwn(Client& client, File file, int length) {
    if (length >= SMAA) {
        int preset = client.preferences.smaa & 0xFF;  // 255 for none
        file.byte(preset);
        client.preferences.smaa = preset <= platform::Smaa::ULTRA ? preset : -1;
    }
    if (length >= WINDOW) {
        file.two(client.preferences.frameLimit);
        file.two(client.preferences.windowWidth);
        file.two(client.preferences.windowHeight);
    }
    if (length >= TEXTURES) {
        file.byte(client.preferences.textureDetail);
        if (client.preferences.textureDetail != 2 && client.preferences.textureDetail != 4) client.preferences.textureDetail = 1;
    }
    if (length >= SCALING) file.flag(client.preferences.sdScaling);
    if (length >= HUD) {
        int fifth = client.preferences.hudScale / 5;
        file.byte(fifth);
        client.preferences.hudScale = fifth >= 20 && fifth <= 80 ? fifth * 5 : 100;
    }
    if (length >= TWEENING) {
        file.byte(client.preferences.tweening);
        if (client.preferences.tweening > 2) client.preferences.tweening = 0;
    }
    if (length >= MOTION) file.flag(client.preferences.smoothMotion);
    if (length >= DISTANCE) {
        file.byte(client.preferences.renderDistance);
        if (client.preferences.renderDistance > P::DRAW_NORMAL) client.preferences.renderDistance = P::DRAW_NORMAL;
    }
    if (length >= FOG) file.flag(client.preferences.distanceFog);
    if (length >= SD_WINDOW) file.flag(client.preferences.sdResizable);
}

} // namespace

int Preferences::viewTiles() const {
    // The camera is up to 17 tiles from the player, who has to stay before the fog
    static const int TILES[] = {20, 26, 36, GlobalConfig::TILE_DISTANCE};
    return TILES[renderDistance];
}

int Preferences::sdViewTiles() const {
    static const int TILES[] = {15, 18, 21, GlobalConfig::SD_TILE_DISTANCE};  // and here up to 14 tiles
    return TILES[renderDistance];
}

bool Preferences::decode(Buffer& buffer) {
    const int length = buffer.data.length() - buffer.offset;
    if (length < 1) return false;
    const int version = buffer.g1();
    if (version > VERSION || length - 1 < LENGTHS[version]) return false;
    exchange(client_, Reader{buffer}, version);
    setAllVisibleLevels(allLevelsVisible);
    antiAliasingMode = nextAntiAliasingMode;
    if (version < VERSION) return true;
    exchangeOwn(client_, Reader{buffer}, length);
    // The option goes over the saved setting.
    if (smaa != -1 && options::get("rt4.smaa").empty()) platform::Smaa::setPreset((platform::Smaa::Preset)smaa);
    return true;
}

Buffer Preferences::encode(int64_t atLeast) {
    // The original's length until one of the port's own settings is chosen
    const int needed = sdResizable ? SD_WINDOW : !distanceFog ? FOG : renderDistance != DRAW_NORMAL ? DISTANCE : !smoothMotion ? MOTION : tweening != 0 ? TWEENING : hudScale != 100 ? HUD : !sdScaling ? SCALING : textureDetail != 1 ? TEXTURES
                     : frameLimit != 0 || windowWidth != 0 ? WINDOW : smaa != -1 ? SMAA : JAVA;
    int length = SD_WINDOW;
    for (const int each : {FOG, DISTANCE, MOTION, TWEENING, HUD, SCALING, TEXTURES, WINDOW, SMAA, JAVA}) {
        if (each >= needed && each >= atLeast) length = each;
    }
    Buffer buffer(length);
    buffer.p1(VERSION);
    exchange(client_, Writer{buffer}, VERSION);
    exchangeOwn(client_, Writer{buffer}, length);
    return buffer;
}

void Preferences::write() {
    const bool isConsole = ConsoleProfile::isOn();
    const Owned<FileOnDisk> file = isConsole ? UserFolder::openPreferences(ConsoleProfile::preferencesFile()) : UserFolder::openPreferences();
    if (file == nullptr) return;
    try {
        const Buffer out = encode(isConsole ? +FOG : file->length());  // the file isn't made shorter: what is past its new end would be read
        file->write(0, out.data.data(), out.offset);
    } catch (const Error&) {
    }
}

void Preferences::read() {
    setAllVisibleLevels(allLevelsVisible);
    if (!ConsoleProfile::isOn()) {
        readFile(UserFolder::openPreferences());
        return;
    }
    // A computer's settings aren't a console's, even if they are in the same folder.
    if (readFile(UserFolder::openPreferences(ConsoleProfile::preferencesFile()))) ConsoleProfile::fix(*this);
    else ConsoleProfile::begin(*this);
}

bool Preferences::readFile(const Owned<FileOnDisk>& file) {
    if (file == nullptr) return false;
    try {
        const Array<int8_t> data((int)file->length());
        file->readFully(0, data.data(), data.length());
        Buffer buffer(data);
        return decode(buffer);
    } catch (const Error&) {
        return false;
    }
}

void Preferences::setAllVisibleLevels(bool visible) {
    allLevelsVisible = visible;
    client_.scene.levelsHidden = !client_.scene.allLevelsAreVisible();
}

int Preferences::toBits() {
    return (brightness & 0x7) | allLevelsVisible << 3 | removeRoofsSelectively << 4 | showGroundDecorations << 5 | highDetailTextures << 6 |
           manyIdleAnimations << 7 | flickeringEffectsOn << 8 | manyGroundTextures << 9 | characterShadowsOn << 10 | (sceneryShadowsType & 0x3) << 11 |
           highDetailLighting << 13 | highWaterDetail << 15 | fogEnabled << 16 | stereo << 19 | (soundEffectVolume != 0) << 20 |
           (musicVolume != 0) << 21 | (ambientSoundsVolume != 0) << 22 | particles << 23;
}

} // namespace rt4
