#ifndef RT4_LIGHT_H
#define RT4_LIGHT_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class LightMesh;

class Light : public jvm::JObject {
public:
    static jvm::JArray<int> NOISE;
    bool extendsDown{};
    int alphaMax{};
    int flickerType{};
    int z{};
    int radius{};
    int alphaMin{};
    int x{};
    int level{};
    int animationPreset{};
    jvm::JArray<int16_t> spanProfile;
    float alpha{};
    int y{};
    int flickerSpeed{};
    float quadraticAttenuation{};
    bool extendsUp{};
    jvm::Ref<LightMesh> mesh;
    int color{};
    int animationPhase{};
    bool onBridge = false;
    bool matchesStaticLightOverride = false;
    jvm::JArray<float> diffuse;

    explicit Light(jvm::Ref<Buffer> buf);
    virtual ~Light();

    static void init();
    static jvm::JArray<int> craeteNoise(float persistence);
    void setFlickerParams(int type, int speed, int min_, int max_);
    void computeAttenuation();
    void updateAnimation(bool disableFlicker, int time_);
    void initAnimationPreset();
};

} // namespace rt4

#endif
