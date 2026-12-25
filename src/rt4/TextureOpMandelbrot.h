#ifndef RT4_TEXTUREOPMANDELBROT_H
#define RT4_TEXTUREOPMANDELBROT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpMandelbrot : public TextureOp {
public:
    int zoom = 1365;
    int offsetY = 0;
    int offsetX = 0;
    int maxIterations = 20;

    TextureOpMandelbrot();
    virtual ~TextureOpMandelbrot();

    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
