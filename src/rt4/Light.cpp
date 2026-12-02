// rt4/Light.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Light.h"

#include "rt4/Buffer.h"
#include "rt4/LightMesh.h"
#include "rt4/MathUtils.h"
#include "rt4/Rasteriser.h"
#include "rt4/Texture.h"
#include "rt4/TextureOpPerlinNoise.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Light -----------------------------------------------------------------

jvm::JArray<jint> Light::NOISE;

// client!gi.<init> (Lclient!wa;)V
Light::Light(jvm::Ref<Buffer> buf) {
    this->diffuse = jvm::JArray<jfloat>(4);  // field initializer
    if (Light::NOISE == nullptr) {
        Light::init();
    }
    this->level = buf->g1();
    this->extendsDown = (this->level & 0x10) != 0;
    this->extendsUp = (this->level & 0x8) != 0;
    this->level &= 0x7;
    this->x = buf->g2();
    this->y = buf->g2();
    this->z = buf->g2();
    this->radius = buf->g1();
    this->computeAttenuation();
    this->spanProfile = jvm::JArray<jshort>(this->radius * 2 + 1);
    jint i = 0;
    for (i = 0; i < this->spanProfile.length(); i++) {
        this->spanProfile[i] = (jshort)buf->g2();
    }
    this->color = Rasteriser::palette[buf->g2()];
    jint packed = buf->g1();
    this->animationPhase = (packed & 0xE0) << 3;
    this->animationPreset = packed & 0x1F;
    if (this->animationPreset != 31) {
        this->initAnimationPreset();
    }
}

Light::~Light() {
}

// client!gk.b (B)V
void Light::init() {
    Light::NOISE = Light::craeteNoise(0.4f);
}

// client!qk.a (ZIIIIFII)[I
jvm::JArray<jint> Light::craeteNoise(jfloat persistence) {
    jvm::JArray<jint> noise = jvm::JArray<jint>(2048);
    jvm::Ref<TextureOpPerlinNoise> perlin = jvm::jnew<TextureOpPerlinNoise>();
    perlin->frequencyX = 8;
    perlin->octaveCount = 4;
    perlin->seed = 35;
    perlin->frequencyY = 8;
    perlin->persistence = jvm::f2i((persistence * 4096.0f));
    perlin->normalizeOutput = true;
    perlin->postDecode();
    Texture::setSize(1, 2048);
    perlin->getNoiseRow(0, noise);
    return noise;
}

// client!gi.a (BIIII)V
void Light::setFlickerParams(jint type, jint speed, jint min_, jint max_) {
    this->flickerType = type;
    this->alphaMin = min_;
    this->alphaMax = max_;
    this->flickerSpeed = speed;
}

// client!gi.a (I)V
void Light::computeAttenuation() {
    jint range = (this->radius << 7) + 64;
    this->quadraticAttenuation = 1.0f / (jfloat)(range * range);
}

// client!gi.a (ZII)V
void Light::updateAnimation(jboolean disableFlicker, jint time_) {
    jint t = (this->animationPhase + time_ * this->flickerSpeed / 50) & 0x7FF;
    jint type = this->flickerType;
    jint alpha = 0;
    if (type == 1) {
        alpha = (MathUtils::sin[t] >> 6) + 1024;
    } else if (type == 3) {
        alpha = Light::NOISE[t] >> 1;
    } else if (type == 4) {
        alpha = (t >> 10) << 11;
    } else if (type == 2) {
        alpha = t;
    } else if (type == 5) {
        alpha = (t < 1024 ? t : 2048 - t) << 1;
    } else {
        alpha = 2048;
    }
    if (disableFlicker || this->matchesStaticLightOverride) {
        alpha = 2048;
    }
    this->alpha = (jfloat)(this->alphaMax + ((alpha * this->alphaMin) >> 11)) / 2048.0f;
    jfloat colorScale = this->alpha / 255.0f;
    this->diffuse[0] = (jfloat)((this->color >> 16) & 0xFF) * colorScale;
    this->diffuse[2] = colorScale * (jfloat)(this->color & 0xFF);
    this->diffuse[1] = (jfloat)((this->color >> 8) & 0xFF) * colorScale;
}

// client!gi.c (I)V
void Light::initAnimationPreset() {
    jint preset = this->animationPreset;
    if (preset == 2) {
        this->alphaMin = 2048;
        this->alphaMax = 0;
        this->flickerType = 1;
        this->flickerSpeed = 2048;
    } else if (preset == 3) {
        this->alphaMax = 0;
        this->flickerSpeed = 4096;
        this->flickerType = 1;
        this->alphaMin = 2048;
    } else if (preset == 4) {
        this->alphaMax = 0;
        this->alphaMin = 2048;
        this->flickerType = 4;
        this->flickerSpeed = 2048;
    } else if (preset == 5) {
        this->flickerType = 4;
        this->alphaMin = 2048;
        this->flickerSpeed = 8192;
        this->alphaMax = 0;
    } else if (preset == 12) {
        this->alphaMin = 2048;
        this->flickerType = 2;
        this->flickerSpeed = 2048;
        this->alphaMax = 0;
    } else if (preset == 13) {
        this->flickerSpeed = 8192;
        this->alphaMin = 2048;
        this->flickerType = 2;
        this->alphaMax = 0;
    } else if (preset == 10) {
        this->alphaMin = 512;
        this->flickerType = 3;
        this->alphaMax = 1536;
        this->flickerSpeed = 2048;
    } else if (preset == 11) {
        this->flickerType = 3;
        this->flickerSpeed = 4096;
        this->alphaMin = 512;
        this->alphaMax = 1536;
    } else if (preset == 6) {
        this->alphaMin = 768;
        this->alphaMax = 1280;
        this->flickerType = 3;
        this->flickerSpeed = 2048;
    } else if (preset == 7) {
        this->alphaMin = 768;
        this->alphaMax = 1280;
        this->flickerSpeed = 4096;
        this->flickerType = 3;
    } else if (preset == 8) {
        this->flickerSpeed = 2048;
        this->flickerType = 3;
        this->alphaMin = 1024;
        this->alphaMax = 1024;
    } else if (preset == 9) {
        this->flickerSpeed = 4096;
        this->alphaMax = 1024;
        this->alphaMin = 1024;
        this->flickerType = 3;
    } else if (preset == 14) {
        this->flickerSpeed = 2048;
        this->alphaMax = 1280;
        this->flickerType = 1;
        this->alphaMin = 768;
    } else if (preset == 15) {
        this->alphaMin = 512;
        this->flickerSpeed = 4096;
        this->alphaMax = 1536;
        this->flickerType = 1;
    } else if (preset == 16) {
        this->flickerSpeed = 8192;
        this->alphaMax = 1792;
        this->flickerType = 1;
        this->alphaMin = 256;
    } else {
        this->flickerSpeed = 2048;
        this->alphaMax = 0;
        this->alphaMin = 2048;
        this->flickerType = 0;
    }
}


} // namespace rt4
