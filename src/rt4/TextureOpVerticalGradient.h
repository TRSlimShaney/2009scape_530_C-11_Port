#ifndef RT4_TEXTUREOPVERTICALGRADIENT_H
#define RT4_TEXTUREOPVERTICALGRADIENT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class TextureOpVerticalGradient : public TextureOp {
public:
    TextureOpVerticalGradient();
    virtual ~TextureOpVerticalGradient();

    virtual jvm::JArray<int> getMonochromeOutput(int y) override;
};

} // namespace rt4

#endif
