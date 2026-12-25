#include "rt4/Preferences.h"

#include "platform/Smaa.h"
#include "rt4/Buffer.h"
#include "rt4/FileOnDisk.h"
#include "rt4/GameShell.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SceneGraph.h"
#include "rt4/SignLink.h"
#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int Preferences::antiAliasingMode = 0;
bool Preferences::safeMode = false;
int Preferences::brightness = 3;
bool Preferences::removeRoofsSelectively = true;
bool Preferences::stereo = true;
bool Preferences::highWaterDetail = true;
int Preferences::windowMode = 0;
int Preferences::smaa = -1;
int Preferences::frameLimit = 0;
int Preferences::textureDetail = 1;
bool Preferences::sdScaling = true;
int Preferences::hudScale = 100;
int Preferences::tweening = 0;
int Preferences::windowWidth = 0;
int Preferences::windowHeight = 0;
int Preferences::fullScreenHeight = 0;
bool Preferences::showGroundDecorations = true;
bool Preferences::flickeringEffectsOn = true;
bool Preferences::manyIdleAnimations = true;
int Preferences::ambientSoundsVolume = 127;
bool Preferences::fogEnabled = true;
bool Preferences::characterShadowsOn = true;
int Preferences::fullScreenWidth = 0;
int Preferences::sceneryShadowsType = 2;
bool Preferences::manyGroundTextures = true;
bool Preferences::highDetailLighting = true;
int Preferences::musicVolume = 255;
bool Preferences::highDetailTextures = true;
int Preferences::soundEffectVolume = 127;
int Preferences::lastWorldId = 0;
int Preferences::buildArea = 0;
bool Preferences::allLevelsVisible = true;
bool Preferences::keyboardCameraEnabled;
bool Preferences::cursorsEnabled = true;
bool Preferences::hdr = false;
int Preferences::favoriteWorlds = 0;
bool Preferences::sentToServer = true;
int Preferences::particles = 2;

Preferences::Preferences() {
}

Preferences::~Preferences() {
}

void Preferences::write(jvm::Ref<SignLink> signLink) {
    jvm::Ref<FileOnDisk> file = nullptr;
    try {
        jvm::Ref<PrivilegedRequest> request = signLink->openPreferences(jvm::String("runescape"));
        while (request->status == 0) {
            ThreadUtils::sleep(INT64_C(1));
        }
        if (request->status == 1) {
            file = jvm::jcast<FileOnDisk>(request->result);
            jvm::Ref<Buffer> buf = encode(file->length());  // the file isn't made shorter: what is past its new end would be read
            file->write(buf->data, buf->offset, 0);
        }
    } catch (const jvm::Exception&) {
    }
    try {
        if (file != nullptr) {
            file->close();
        }
    } catch (const jvm::Exception&) {
    }
}

void Preferences::read(jvm::Ref<SignLink> signLink) {
    brightness = 3;
    setAllVisibleLevels(true);
    removeRoofsSelectively = true;
    stereo = true;
    highWaterDetail = true;
    windowMode = 0;
    fullScreenHeight = 0;
    showGroundDecorations = true;
    flickeringEffectsOn = true;
    manyIdleAnimations = true;
    ambientSoundsVolume = 127;
    fogEnabled = true;
    characterShadowsOn = true;
    fullScreenWidth = 0;
    sceneryShadowsType = 2;
    manyGroundTextures = true;
    highDetailLighting = true;
    musicVolume = 255;
    highDetailTextures = true;
    antiAliasingMode = 0;
    jvm::Ref<FileOnDisk> file = nullptr;
    soundEffectVolume = 127;
    if (GameShell::maxMemory >= 96) {
        setParticles(2);
    } else {
        setParticles(0);
    }
    lastWorldId = 0;
    buildArea = 0;
    keyboardCameraEnabled = false;
    cursorsEnabled = true;
    safeMode = false;
    hdr = false;
    favoriteWorlds = 0;
    try {
        jvm::Ref<PrivilegedRequest> request = signLink->openPreferences(jvm::String("runescape"));
        while (request->status == 0) {
            ThreadUtils::sleep(INT64_C(1));
        }
        if (request->status == 1) {
            file = jvm::jcast<FileOnDisk>(request->result);
            jvm::JArray<int8_t> data = jvm::JArray<int8_t>((int)file->length());
            int bytesRead = 0;
            for (int offset = 0; offset < data.length(); offset += bytesRead) {
                bytesRead = file->read(offset, data.length() - offset, data);
                if (bytesRead == -1) {
                    throw jvm::IOException(jvm::String("EOF"));
                }
            }
            Preferences::decode(jvm::jnew<Buffer>(data));
        }
    } catch (const jvm::Exception&) {
    }
    try {
        if (file != nullptr) {
            file->close();
        }
    } catch (const jvm::Exception&) {
    }
}

void Preferences::setAllVisibleLevels(bool visible) {
    allLevelsVisible = visible;
    SceneGraph::levelsHidden = !SceneGraph::allLevelsAreVisible();
}

void Preferences::setParticles(int value) {
    particles = value;
}

int Preferences::getParticleSetting() {
    return particles;
}

void Preferences::decode(jvm::Ref<Buffer> buffer) {
    if (buffer->data.length() - buffer->offset < 1) {
        return;
    }
    int version = buffer->g1();
    if ((version < 0) || (version > 11)) {
        return;
    }
    int8_t len = 0;
    if (version == 11) {
        len = (int8_t)33;
    } else if (version == 10) {
        len = (int8_t)32;
    } else if (version == 9) {
        len = (int8_t)31;
    } else if (version == 8) {
        len = (int8_t)30;
    } else if (version == 7) {
        len = (int8_t)29;
    } else if (version == 6) {
        len = (int8_t)28;
    } else if (version == 5) {
        len = (int8_t)28;
    } else if (version == 4) {
        len = (int8_t)24;
    } else if (version == 3) {
        len = (int8_t)23;
    } else if (version == 2) {
        len = (int8_t)22;
    } else if (version == 1) {
        len = (int8_t)23;
    } else {
        len = (int8_t)19;
    }
    if (buffer->data.length() - buffer->offset < len) {
        return;
    }
    brightness = buffer->g1();
    if (brightness < 1) {
        brightness = 1;
    } else if (brightness > 4) {
        brightness = 4;
    }
    setAllVisibleLevels(buffer->g1() == 1);
    removeRoofsSelectively = buffer->g1() == 1;
    showGroundDecorations = buffer->g1() == 1;
    highDetailTextures = buffer->g1() == 1;
    manyIdleAnimations = buffer->g1() == 1;
    flickeringEffectsOn = buffer->g1() == 1;
    manyGroundTextures = buffer->g1() == 1;
    characterShadowsOn = buffer->g1() == 1;
    sceneryShadowsType = buffer->g1();
    if (sceneryShadowsType > 2) {
        sceneryShadowsType = 2;
    }
    if (version < 2) {
        highDetailLighting = buffer->g1() == 1;
        buffer->g1();
    } else {
        highDetailLighting = buffer->g1() == 1;
    }
    highWaterDetail = buffer->g1() == 1;
    fogEnabled = buffer->g1() == 1;
    windowMode = buffer->g1();
    if (windowMode > 2) {
        windowMode = 2;
    }
    antiAliasingMode = windowMode;
    stereo = buffer->g1() == 1;
    soundEffectVolume = buffer->g1();
    if (soundEffectVolume > 127) {
        soundEffectVolume = 127;
    }
    musicVolume = buffer->g1();
    ambientSoundsVolume = buffer->g1();
    if (ambientSoundsVolume > 127) {
        ambientSoundsVolume = 127;
    }
    if (version >= 1) {
        fullScreenWidth = buffer->g2();
        fullScreenHeight = buffer->g2();
    }
    if (version >= 3 && version < 6) {
        buffer->g1();
    }
    if (version >= 4) {
        int particles = buffer->g1();
        if (GameShell::maxMemory < 96) {
            particles = 0;
        }
        setParticles(particles);
    }
    if (version >= 5) {
        lastWorldId = buffer->g4();
    }
    if (version >= 6) {
        favoriteWorlds = buffer->g1();
    }
    if (version >= 7) {
        safeMode = buffer->g1() == 1;
    }
    if (version >= 8) {
        keyboardCameraEnabled = buffer->g1() == 1;
    }
    if (version >= 9) {
        buildArea = buffer->g1();
    }
    if (version >= 10) {
        hdr = buffer->g1() != 0;
    }
    if (version >= 11) {
        cursorsEnabled = buffer->g1() != 0;
    }
    // Not in Java, whose client ignores the extra bytes: SMAA's (255 for none chosen), then the
    // port menu's. -Drt4.smaa and -DclientFps go over the saved settings.
    if (version == 11 && buffer->offset < buffer->data.length()) {
        int preset = buffer->g1();
        if (preset <= platform::Smaa::ULTRA) {
            smaa = preset;
            if (jvm::getPropertyOrEmpty("rt4.smaa").empty()) {
                platform::Smaa::setPreset((platform::Smaa::Preset)preset);
            }
        }
        if (buffer->data.length() - buffer->offset >= 6) {
            frameLimit = buffer->g2();
            windowWidth = buffer->g2();
            windowHeight = buffer->g2();
        }
        if (buffer->offset < buffer->data.length()) {
            int detail = buffer->g1();
            textureDetail = detail == 2 || detail == 4 ? detail : 1;
        }
        if (buffer->offset < buffer->data.length()) {
            sdScaling = buffer->g1() != 0;
        }
        if (buffer->offset < buffer->data.length()) {
            int scale = buffer->g1() * 5;
            hudScale = scale >= 100 && scale <= 400 ? scale : 100;
        }
        if (buffer->offset < buffer->data.length()) {
            int tweening = buffer->g1();
            Preferences::tweening = tweening <= 2 ? tweening : 0;
        }
    }
}

jvm::Ref<Buffer> Preferences::encode(int64_t atLeast) {
    // Java's 34 bytes until one of the port's own settings is chosen
    const bool animation = tweening != 0 || atLeast > 44, hud = animation || hudScale != 100 || atLeast > 43, scaling = hud || !sdScaling || atLeast > 42, detail = scaling || textureDetail != 1 || atLeast > 41;
    const bool menu = detail || atLeast > 35 || frameLimit != 0 || windowWidth != 0;
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(animation ? 45 : hud ? 44 : scaling ? 43 : detail ? 42 : menu ? 41 : smaa == -1 ? 34 : 35);
    buf->p1(11);
    buf->p1(brightness);
    buf->p1(allLevelsVisible ? 1 : 0);
    buf->p1(removeRoofsSelectively ? 1 : 0);
    buf->p1(showGroundDecorations ? 1 : 0);
    buf->p1(highDetailTextures ? 1 : 0);
    buf->p1(manyIdleAnimations ? 1 : 0);
    buf->p1(flickeringEffectsOn ? 1 : 0);
    buf->p1(manyGroundTextures ? 1 : 0);
    buf->p1(characterShadowsOn ? 1 : 0);
    buf->p1(sceneryShadowsType);
    buf->p1(highDetailLighting ? 1 : 0);
    buf->p1(highWaterDetail ? 1 : 0);
    buf->p1(fogEnabled ? 1 : 0);
    buf->p1(windowMode);
    buf->p1(stereo ? 1 : 0);
    buf->p1(soundEffectVolume);
    buf->p1(musicVolume);
    buf->p1(ambientSoundsVolume);
    buf->p2(fullScreenWidth);
    buf->p2(fullScreenHeight);
    buf->p1(getParticleSetting());
    buf->p4(lastWorldId);
    buf->p1(favoriteWorlds);
    buf->p1(safeMode ? 1 : 0);
    buf->p1(keyboardCameraEnabled ? 1 : 0);
    buf->p1(buildArea);
    buf->p1(hdr ? 1 : 0);
    buf->p1(cursorsEnabled ? 1 : 0);
    if (menu || smaa != -1) {
        buf->p1(smaa);
    }
    if (menu) {
        buf->p2(frameLimit);
        buf->p2(windowWidth);
        buf->p2(windowHeight);
    }
    if (detail) {
        buf->p1(textureDetail);
    }
    if (scaling) {
        buf->p1(sdScaling ? 1 : 0);
    }
    if (hud) {
        buf->p1(hudScale / 5);
    }
    if (animation) {
        buf->p1(tweening);
    }
    return buf;
}

int Preferences::toInt() {
    return ((stereo ? 1 : 0) << 19) + (((fogEnabled ? 1 : 0) << 16) + ((highWaterDetail ? 1 : 0) << 15) + ((highDetailLighting ? 1 : 0) << 13) + ((characterShadowsOn ? 1 : 0) << 10) + ((manyGroundTextures ? 1 : 0) << 9) + ((manyIdleAnimations ? 1 : 0) << 7) + ((highDetailTextures ? 1 : 0) << 6) + ((showGroundDecorations ? 1 : 0) << 5) + (((allLevelsVisible ? 1 : 0) << 3) + (brightness & 0x7) - (-((removeRoofsSelectively ? 1 : 0) << 4) + -((flickeringEffectsOn ? 1 : 0) << 8)) - (-((sceneryShadowsType & 0x3) << 11) + -((soundEffectVolume == 0 ? 0 : 1) << 20) - (((musicVolume == 0 ? 0 : 1) << 21) + ((ambientSoundsVolume == 0 ? 0 : 1) << 22)))) + (getParticleSetting() << 23));
}

} // namespace rt4
