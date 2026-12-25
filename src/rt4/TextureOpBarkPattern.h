#ifndef RT4_TEXTUREOPBARKPATTERN_H
#define RT4_TEXTUREOPBARKPATTERN_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpBarkPattern : public TextureOp {
public:
    int cornerSize{};
    int maxHeight = 819;
    int cornerMode = 0;
    int maxWidth = 2048;
    int roundness = 1024;
    int minWidth = 1024;
    int minHeight = 409;
    int brightnessVariation = 1024;
    int roundnessVariation = 1024;
    int seed = 0;

    TextureOpBarkPattern();
    virtual ~TextureOpBarkPattern();

    virtual void postDecode() override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    void renderBranch(int startY, jvm::Ref<jvm::JRandom> rng, int x, int width, int height, jvm::JArray<jvm::JArray<int> > allRows);
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
};

} // namespace rt4

#endif
