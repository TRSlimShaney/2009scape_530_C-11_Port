#include "world/Light.h"

#include "client/Client.h"
#include "core/Buffer.h"
#include "core/MathUtils.h"
#include "graphics/Rasteriser.h"
#include "graphics/ops/PerlinNoiseOp.h"
#include "world/LightMesh.h"

namespace rt4 {

namespace {

const Light::Flicker PRESETS[] = {
    {Light::STEADY, 2048, 2048, 0}, {Light::STEADY, 2048, 2048, 0},
    {Light::SINE, 2048, 2048, 0}, {Light::SINE, 4096, 2048, 0},
    {Light::SQUARE, 2048, 2048, 0}, {Light::SQUARE, 8192, 2048, 0},
    {Light::NOISE, 2048, 768, 1280}, {Light::NOISE, 4096, 768, 1280},
    {Light::NOISE, 2048, 1024, 1024}, {Light::NOISE, 4096, 1024, 1024},
    {Light::NOISE, 2048, 512, 1536}, {Light::NOISE, 4096, 512, 1536},
    {Light::SAWTOOTH, 2048, 2048, 0}, {Light::SAWTOOTH, 8192, 2048, 0},
    {Light::SINE, 2048, 768, 1280}, {Light::SINE, 4096, 512, 1536}, {Light::SINE, 8192, 256, 1792},
};

std::vector<int> makeNoise() {
    std::vector<int> noise(2048);
    PerlinNoiseOp perlin;
    perlin.frequencyX = perlin.frequencyY = 8;
    perlin.octaveCount = 4;
    perlin.seed = 35;
    perlin.persistence = 1638;
    perlin.prepare();
    perlin.drawRow(TextureSize(2048, 1), 0, noise.data());
    return noise;
}

// From 0 to 2048, at a time from 0 to 2047
int valueOf(int wave, int time) {
    static const std::vector<int> NOISE = makeNoise();
    switch (wave) {
        case Light::SINE: return (MathUtils::sin.at(time) >> 6) + 1024;
        case Light::SAWTOOTH: return time;
        case Light::NOISE: return NOISE[time] >> 1;
        case Light::SQUARE: return time < 1024 ? 0 : 2048;
        case Light::TRIANGLE: return (time < 1024 ? time : 2048 - time) * 2;
        default: return 2048;
    }
}

} // namespace

Light::Light(Client& client, Buffer& buffer) : diffuse{0.0f, 0.0f, 0.0f, 0.0f} {
    const int where = buffer.g1();
    level = where & 7;
    extendsUp = (where & 8) != 0;
    extendsDown = (where & 16) != 0;
    x = buffer.g2();
    y = buffer.g2();
    z = buffer.g2();
    radius = buffer.g1();
    for (int i = 0; i <= radius * 2; i++) {
        const int first = (int8_t)buffer.g1(), count = buffer.g1();
        rows.push_back({first, count});
    }
    color = client.rasteriser.palette.at(buffer.g2());
    const int packed = buffer.g1();
    phase = (packed >> 5) * 256;
    flickerPreset = packed & 31;
    flicker = flickerPreset < (int)(sizeof PRESETS / sizeof PRESETS[0]) ? PRESETS[flickerPreset] : PRESETS[0];
}

void Light::animate(int cycle, bool isStill) {
    const int value = isStill || isSteady ? 2048 : valueOf(flicker.wave, (phase + cycle * flicker.speed / 50) & 2047);
    brightness = (float)(flicker.least + (value * flicker.range >> 11)) / 2048.0f;
    const float scale = brightness / 255.0f;
    for (int i = 0; i < 3; i++) diffuse[i] = (float)(color >> (16 - i * 8) & 0xFF) * scale;
}

} // namespace rt4
