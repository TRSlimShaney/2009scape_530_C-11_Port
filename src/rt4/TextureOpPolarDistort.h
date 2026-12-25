#ifndef RT4_TEXTUREOPPOLARDISTORT_H
#define RT4_TEXTUREOPPOLARDISTORT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpPolarDistort : public TextureOp {
public:
    int amplitude = 32768;

    TextureOpPolarDistort();
    virtual ~TextureOpPolarDistort();

    virtual JArray<JArray<int>> getColorOutput(int row) override;
    virtual JArray<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    virtual void postDecode() override;
};

} // namespace rt4

#endif
