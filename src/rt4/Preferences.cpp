// rt4/Preferences.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Preferences -----------------------------------------------------------

jint Preferences::antiAliasingMode = 0;
jboolean Preferences::safeMode = false;
jint Preferences::brightness = 3;
jboolean Preferences::removeRoofsSelectively = true;
jboolean Preferences::stereo = true;
jboolean Preferences::highWaterDetail = true;
jint Preferences::windowMode = 0;
jint Preferences::smaa = -1;
jint Preferences::frameLimit = 0;
jint Preferences::textureDetail = 1;
jboolean Preferences::sdScaling = true;
jint Preferences::hudScale = 100;
jint Preferences::tweening = 0;
jint Preferences::windowWidth = 0;
jint Preferences::windowHeight = 0;
jint Preferences::fullScreenHeight = 0;
jboolean Preferences::showGroundDecorations = true;
jboolean Preferences::flickeringEffectsOn = true;
jboolean Preferences::manyIdleAnimations = true;
jint Preferences::ambientSoundsVolume = 127;
jboolean Preferences::fogEnabled = true;
jboolean Preferences::characterShadowsOn = true;
jint Preferences::fullScreenWidth = 0;
jint Preferences::sceneryShadowsType = 2;
jboolean Preferences::manyGroundTextures = true;
jboolean Preferences::highDetailLighting = true;
jint Preferences::musicVolume = 255;
jboolean Preferences::highDetailTextures = true;
jint Preferences::soundEffectVolume = 127;
jint Preferences::lastWorldId = 0;
jint Preferences::buildArea = 0;
jboolean Preferences::allLevelsVisible = true;
jboolean Preferences::keyboardCameraEnabled;
jboolean Preferences::cursorsEnabled = true;
jboolean Preferences::hdr = false;
jint Preferences::favoriteWorlds = 0;
jboolean Preferences::sentToServer = true;
jint Preferences::particles = 2;

Preferences::Preferences() {
}

Preferences::~Preferences() {
}

// client!qh.a (Lsignlink!ll;B)V
void Preferences::write(jvm::Ref<SignLink> signLink) {
    jvm::Ref<FileOnDisk> file = nullptr;
    try {
        jvm::Ref<PrivilegedRequest> request = signLink->openPreferences(jvm::String("runescape"));
        while (request->status == 0) {
            ThreadUtils::sleep(INT64_C(1));
        }
        if (request->status == 1) {
            file = jvm::jcast<FileOnDisk>(request->result);
            jvm::Ref<Buffer> buf = Preferences::encode(file->length());  // the file isn't made shorter: what is past its new end would be read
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

// client!gf.a (Lsignlink!ll;I)V
void Preferences::read(jvm::Ref<SignLink> signLink) {
    Preferences::brightness = 3;
    Preferences::setAllVisibleLevels(true);
    Preferences::removeRoofsSelectively = true;
    Preferences::stereo = true;
    Preferences::highWaterDetail = true;
    Preferences::windowMode = 0;
    Preferences::fullScreenHeight = 0;
    Preferences::showGroundDecorations = true;
    Preferences::flickeringEffectsOn = true;
    Preferences::manyIdleAnimations = true;
    Preferences::ambientSoundsVolume = 127;
    Preferences::fogEnabled = true;
    Preferences::characterShadowsOn = true;
    Preferences::fullScreenWidth = 0;
    Preferences::sceneryShadowsType = 2;
    Preferences::manyGroundTextures = true;
    Preferences::highDetailLighting = true;
    Preferences::musicVolume = 255;
    Preferences::highDetailTextures = true;
    Preferences::antiAliasingMode = 0;
    jvm::Ref<FileOnDisk> file = nullptr;
    Preferences::soundEffectVolume = 127;
    if (GameShell::maxMemory >= 96) {
        Preferences::setParticles(2);
    } else {
        Preferences::setParticles(0);
    }
    Preferences::lastWorldId = 0;
    Preferences::buildArea = 0;
    Preferences::keyboardCameraEnabled = false;
    Preferences::cursorsEnabled = true;
    Preferences::safeMode = false;
    Preferences::hdr = false;
    Preferences::favoriteWorlds = 0;
    try {
        jvm::Ref<PrivilegedRequest> request = signLink->openPreferences(jvm::String("runescape"));
        while (request->status == 0) {
            ThreadUtils::sleep(INT64_C(1));
        }
        if (request->status == 1) {
            file = jvm::jcast<FileOnDisk>(request->result);
            jvm::JArray<jbyte> data = jvm::JArray<jbyte>((jint)file->length());
            jint bytesRead = 0;
            for (jint offset = 0; offset < data.length(); offset += bytesRead) {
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

// client!ec.a (IZ)V
void Preferences::setAllVisibleLevels(jboolean visible) {
    Preferences::allLevelsVisible = visible;
    SceneGraph::levelsHidden = !SceneGraph::allLevelsAreVisible();
}

// client!ga.b (I)V
void Preferences::setParticles(jint value) {
    Preferences::particles = value;
}

// client!ga.c ()I
jint Preferences::getParticleSetting() {
    return Preferences::particles;
}

// client!kk.b (Lclient!wa;I)V
void Preferences::decode(jvm::Ref<Buffer> buffer) {
    if (buffer->data.length() - buffer->offset < 1) {
        return;
    }
    jint version = buffer->g1();
    if ((version < 0) || (version > 11)) {
        return;
    }
    jbyte len = 0;
    if (version == 11) {
        len = (jbyte)33;
    } else if (version == 10) {
        len = (jbyte)32;
    } else if (version == 9) {
        len = (jbyte)31;
    } else if (version == 8) {
        len = (jbyte)30;
    } else if (version == 7) {
        len = (jbyte)29;
    } else if (version == 6) {
        len = (jbyte)28;
    } else if (version == 5) {
        len = (jbyte)28;
    } else if (version == 4) {
        len = (jbyte)24;
    } else if (version == 3) {
        len = (jbyte)23;
    } else if (version == 2) {
        len = (jbyte)22;
    } else if (version == 1) {
        len = (jbyte)23;
    } else {
        len = (jbyte)19;
    }
    if (buffer->data.length() - buffer->offset < len) {
        return;
    }
    Preferences::brightness = buffer->g1();
    if (Preferences::brightness < 1) {
        Preferences::brightness = 1;
    } else if (Preferences::brightness > 4) {
        Preferences::brightness = 4;
    }
    Preferences::setAllVisibleLevels(buffer->g1() == 1);
    Preferences::removeRoofsSelectively = buffer->g1() == 1;
    Preferences::showGroundDecorations = buffer->g1() == 1;
    Preferences::highDetailTextures = buffer->g1() == 1;
    Preferences::manyIdleAnimations = buffer->g1() == 1;
    Preferences::flickeringEffectsOn = buffer->g1() == 1;
    Preferences::manyGroundTextures = buffer->g1() == 1;
    Preferences::characterShadowsOn = buffer->g1() == 1;
    Preferences::sceneryShadowsType = buffer->g1();
    if (Preferences::sceneryShadowsType > 2) {
        Preferences::sceneryShadowsType = 2;
    }
    if (version < 2) {
        Preferences::highDetailLighting = buffer->g1() == 1;
        buffer->g1();
    } else {
        Preferences::highDetailLighting = buffer->g1() == 1;
    }
    Preferences::highWaterDetail = buffer->g1() == 1;
    Preferences::fogEnabled = buffer->g1() == 1;
    Preferences::windowMode = buffer->g1();
    if (Preferences::windowMode > 2) {
        Preferences::windowMode = 2;
    }
    Preferences::antiAliasingMode = Preferences::windowMode;
    Preferences::stereo = buffer->g1() == 1;
    Preferences::soundEffectVolume = buffer->g1();
    if (Preferences::soundEffectVolume > 127) {
        Preferences::soundEffectVolume = 127;
    }
    Preferences::musicVolume = buffer->g1();
    Preferences::ambientSoundsVolume = buffer->g1();
    if (Preferences::ambientSoundsVolume > 127) {
        Preferences::ambientSoundsVolume = 127;
    }
    if (version >= 1) {
        Preferences::fullScreenWidth = buffer->g2();
        Preferences::fullScreenHeight = buffer->g2();
    }
    if (version >= 3 && version < 6) {
        buffer->g1();
    }
    if (version >= 4) {
        jint particles = buffer->g1();
        if (GameShell::maxMemory < 96) {
            particles = 0;
        }
        Preferences::setParticles(particles);
    }
    if (version >= 5) {
        Preferences::lastWorldId = buffer->g4();
    }
    if (version >= 6) {
        Preferences::favoriteWorlds = buffer->g1();
    }
    if (version >= 7) {
        Preferences::safeMode = buffer->g1() == 1;
    }
    if (version >= 8) {
        Preferences::keyboardCameraEnabled = buffer->g1() == 1;
    }
    if (version >= 9) {
        Preferences::buildArea = buffer->g1();
    }
    if (version >= 10) {
        Preferences::hdr = buffer->g1() != 0;
    }
    if (version >= 11) {
        Preferences::cursorsEnabled = buffer->g1() != 0;
    }
    // Not in Java, whose client ignores the extra bytes: SMAA's (255 for none chosen), then the
    // port menu's. -Drt4.smaa and -DclientFps go over the saved settings.
    if (version == 11 && buffer->offset < buffer->data.length()) {
        jint preset = buffer->g1();
        if (preset <= platform::Smaa::ULTRA) {
            Preferences::smaa = preset;
            if (jvm::getPropertyOrEmpty("rt4.smaa").empty()) {
                platform::Smaa::setPreset((platform::Smaa::Preset)preset);
            }
        }
        if (buffer->data.length() - buffer->offset >= 6) {
            Preferences::frameLimit = buffer->g2();
            Preferences::windowWidth = buffer->g2();
            Preferences::windowHeight = buffer->g2();
        }
        if (buffer->offset < buffer->data.length()) {
            jint detail = buffer->g1();
            Preferences::textureDetail = detail == 2 || detail == 4 ? detail : 1;
        }
        if (buffer->offset < buffer->data.length()) {
            Preferences::sdScaling = buffer->g1() != 0;
        }
        if (buffer->offset < buffer->data.length()) {
            jint scale = buffer->g1() * 5;
            Preferences::hudScale = scale >= 100 && scale <= 400 ? scale : 100;
        }
        if (buffer->offset < buffer->data.length()) {
            jint tweening = buffer->g1();
            Preferences::tweening = tweening <= 2 ? tweening : 0;
        }
    }
}

// client!dl.a (B)Lclient!wa;
jvm::Ref<Buffer> Preferences::encode(jlong atLeast) {
    // Java's 34 bytes until one of the port's own settings is chosen
    const jboolean animation = Preferences::tweening != 0 || atLeast > 44, hud = animation || Preferences::hudScale != 100 || atLeast > 43, scaling = hud || !Preferences::sdScaling || atLeast > 42, detail = scaling || Preferences::textureDetail != 1 || atLeast > 41;
    const jboolean menu = detail || atLeast > 35 || Preferences::frameLimit != 0 || Preferences::windowWidth != 0;
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(animation ? 45 : hud ? 44 : scaling ? 43 : detail ? 42 : menu ? 41 : Preferences::smaa == -1 ? 34 : 35);
    buf->p1(11);
    buf->p1(Preferences::brightness);
    buf->p1(Preferences::allLevelsVisible ? 1 : 0);
    buf->p1(Preferences::removeRoofsSelectively ? 1 : 0);
    buf->p1(Preferences::showGroundDecorations ? 1 : 0);
    buf->p1(Preferences::highDetailTextures ? 1 : 0);
    buf->p1(Preferences::manyIdleAnimations ? 1 : 0);
    buf->p1(Preferences::flickeringEffectsOn ? 1 : 0);
    buf->p1(Preferences::manyGroundTextures ? 1 : 0);
    buf->p1(Preferences::characterShadowsOn ? 1 : 0);
    buf->p1(Preferences::sceneryShadowsType);
    buf->p1(Preferences::highDetailLighting ? 1 : 0);
    buf->p1(Preferences::highWaterDetail ? 1 : 0);
    buf->p1(Preferences::fogEnabled ? 1 : 0);
    buf->p1(Preferences::windowMode);
    buf->p1(Preferences::stereo ? 1 : 0);
    buf->p1(Preferences::soundEffectVolume);
    buf->p1(Preferences::musicVolume);
    buf->p1(Preferences::ambientSoundsVolume);
    buf->p2(Preferences::fullScreenWidth);
    buf->p2(Preferences::fullScreenHeight);
    buf->p1(Preferences::getParticleSetting());
    buf->p4(Preferences::lastWorldId);
    buf->p1(Preferences::favoriteWorlds);
    buf->p1(Preferences::safeMode ? 1 : 0);
    buf->p1(Preferences::keyboardCameraEnabled ? 1 : 0);
    buf->p1(Preferences::buildArea);
    buf->p1(Preferences::hdr ? 1 : 0);
    buf->p1(Preferences::cursorsEnabled ? 1 : 0);
    if (menu || Preferences::smaa != -1) {
        buf->p1(Preferences::smaa);
    }
    if (menu) {
        buf->p2(Preferences::frameLimit);
        buf->p2(Preferences::windowWidth);
        buf->p2(Preferences::windowHeight);
    }
    if (detail) {
        buf->p1(Preferences::textureDetail);
    }
    if (scaling) {
        buf->p1(Preferences::sdScaling ? 1 : 0);
    }
    if (hud) {
        buf->p1(Preferences::hudScale / 5);
    }
    if (animation) {
        buf->p1(Preferences::tweening);
    }
    return buf;
}

// client!lf.c (I)I
jint Preferences::toInt() {
    return ((Preferences::stereo ? 1 : 0) << 19) + (((Preferences::fogEnabled ? 1 : 0) << 16) + ((Preferences::highWaterDetail ? 1 : 0) << 15) + ((Preferences::highDetailLighting ? 1 : 0) << 13) + ((Preferences::characterShadowsOn ? 1 : 0) << 10) + ((Preferences::manyGroundTextures ? 1 : 0) << 9) + ((Preferences::manyIdleAnimations ? 1 : 0) << 7) + ((Preferences::highDetailTextures ? 1 : 0) << 6) + ((Preferences::showGroundDecorations ? 1 : 0) << 5) + (((Preferences::allLevelsVisible ? 1 : 0) << 3) + (Preferences::brightness & 0x7) - (-((Preferences::removeRoofsSelectively ? 1 : 0) << 4) + -((Preferences::flickeringEffectsOn ? 1 : 0) << 8)) - (-((Preferences::sceneryShadowsType & 0x3) << 11) + -((Preferences::soundEffectVolume == 0 ? 0 : 1) << 20) - (((Preferences::musicVolume == 0 ? 0 : 1) << 21) + ((Preferences::ambientSoundsVolume == 0 ? 0 : 1) << 22)))) + (Preferences::getParticleSetting() << 23));
}


} // namespace rt4
