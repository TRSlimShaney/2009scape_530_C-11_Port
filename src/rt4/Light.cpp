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

jvm::JArray<int> Light::NOISE;

Light::Light(jvm::Ref<Buffer> buf) {
    diffuse = jvm::JArray<float>(4);
    if (NOISE == nullptr) {
        Light::init();
    }
    level = buf->g1();
    extendsDown = (level & 0x10) != 0;
    extendsUp = (level & 0x8) != 0;
    level &= 0x7;
    x = buf->g2();
    y = buf->g2();
    z = buf->g2();
    radius = buf->g1();
    computeAttenuation();
    spanProfile = jvm::JArray<int16_t>(radius * 2 + 1);
    int i = 0;
    for (i = 0; i < spanProfile.length(); i++) {
        spanProfile[i] = (int16_t)buf->g2();
    }
    color = Rasteriser::palette[buf->g2()];
    int packed = buf->g1();
    animationPhase = (packed & 0xE0) << 3;
    animationPreset = packed & 0x1F;
    if (animationPreset != 31) {
        initAnimationPreset();
    }
}

Light::~Light() {
}

void Light::init() {
    NOISE = craeteNoise(0.4f);
}

jvm::JArray<int> Light::craeteNoise(float persistence) {
    jvm::JArray<int> noise = jvm::JArray<int>(2048);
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

void Light::setFlickerParams(int type, int speed, int min_, int max_) {
    flickerType = type;
    alphaMin = min_;
    alphaMax = max_;
    flickerSpeed = speed;
}

void Light::computeAttenuation() {
    int range = (radius << 7) + 64;
    quadraticAttenuation = 1.0f / (float)(range * range);
}

void Light::updateAnimation(bool disableFlicker, int time_) {
    int t = (animationPhase + time_ * flickerSpeed / 50) & 0x7FF;
    int type = flickerType;
    int alpha = 0;
    if (type == 1) {
        alpha = (MathUtils::sin[t] >> 6) + 1024;
    } else if (type == 3) {
        alpha = NOISE[t] >> 1;
    } else if (type == 4) {
        alpha = (t >> 10) << 11;
    } else if (type == 2) {
        alpha = t;
    } else if (type == 5) {
        alpha = (t < 1024 ? t : 2048 - t) << 1;
    } else {
        alpha = 2048;
    }
    if (disableFlicker || matchesStaticLightOverride) {
        alpha = 2048;
    }
    this->alpha = (float)(alphaMax + ((alpha * alphaMin) >> 11)) / 2048.0f;
    float colorScale = this->alpha / 255.0f;
    diffuse[0] = (float)((color >> 16) & 0xFF) * colorScale;
    diffuse[2] = colorScale * (float)(color & 0xFF);
    diffuse[1] = (float)((color >> 8) & 0xFF) * colorScale;
}

void Light::initAnimationPreset() {
    int preset = animationPreset;
    if (preset == 2) {
        alphaMin = 2048;
        alphaMax = 0;
        flickerType = 1;
        flickerSpeed = 2048;
    } else if (preset == 3) {
        alphaMax = 0;
        flickerSpeed = 4096;
        flickerType = 1;
        alphaMin = 2048;
    } else if (preset == 4) {
        alphaMax = 0;
        alphaMin = 2048;
        flickerType = 4;
        flickerSpeed = 2048;
    } else if (preset == 5) {
        flickerType = 4;
        alphaMin = 2048;
        flickerSpeed = 8192;
        alphaMax = 0;
    } else if (preset == 12) {
        alphaMin = 2048;
        flickerType = 2;
        flickerSpeed = 2048;
        alphaMax = 0;
    } else if (preset == 13) {
        flickerSpeed = 8192;
        alphaMin = 2048;
        flickerType = 2;
        alphaMax = 0;
    } else if (preset == 10) {
        alphaMin = 512;
        flickerType = 3;
        alphaMax = 1536;
        flickerSpeed = 2048;
    } else if (preset == 11) {
        flickerType = 3;
        flickerSpeed = 4096;
        alphaMin = 512;
        alphaMax = 1536;
    } else if (preset == 6) {
        alphaMin = 768;
        alphaMax = 1280;
        flickerType = 3;
        flickerSpeed = 2048;
    } else if (preset == 7) {
        alphaMin = 768;
        alphaMax = 1280;
        flickerSpeed = 4096;
        flickerType = 3;
    } else if (preset == 8) {
        flickerSpeed = 2048;
        flickerType = 3;
        alphaMin = 1024;
        alphaMax = 1024;
    } else if (preset == 9) {
        flickerSpeed = 4096;
        alphaMax = 1024;
        alphaMin = 1024;
        flickerType = 3;
    } else if (preset == 14) {
        flickerSpeed = 2048;
        alphaMax = 1280;
        flickerType = 1;
        alphaMin = 768;
    } else if (preset == 15) {
        alphaMin = 512;
        flickerSpeed = 4096;
        alphaMax = 1536;
        flickerType = 1;
    } else if (preset == 16) {
        flickerSpeed = 8192;
        alphaMax = 1792;
        flickerType = 1;
        alphaMin = 256;
    } else {
        flickerSpeed = 2048;
        alphaMax = 0;
        alphaMin = 2048;
        flickerType = 0;
    }
}

} // namespace rt4
