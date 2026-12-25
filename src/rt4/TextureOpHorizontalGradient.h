#ifndef RT4_TEXTUREOPHORIZONTALGRADIENT_H
#define RT4_TEXTUREOPHORIZONTALGRADIENT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class TextureOpHorizontalGradient : public TextureOp {
public:
    TextureOpHorizontalGradient();
    virtual ~TextureOpHorizontalGradient();

    virtual jvm::JArray<int> getMonochromeOutput(int y) override;
};

} // namespace rt4

#endif
