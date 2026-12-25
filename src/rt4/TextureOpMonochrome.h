#ifndef RT4_TEXTUREOPMONOCHROME_H
#define RT4_TEXTUREOPMONOCHROME_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class TextureOpMonochrome : public TextureOp {
public:
    TextureOpMonochrome();
    virtual ~TextureOpMonochrome();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
