#ifndef RT4_TEXTUREOPCURVE_H
#define RT4_TEXTUREOPCURVE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpCurve : public TextureOp {
public:
    jvm::JArray<int> lastMarker;
    jvm::JArray<int> firstMarker;
    jvm::JArray<jvm::JArray<int> > markers;
    jvm::JArray<int16_t> lookupTable;
    int interpolationMode = 0;

    TextureOpCurve();
    virtual ~TextureOpCurve();

    void buildLookupTable();
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual void postDecode() override;
    void initExtrapolationMarkers();
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    jvm::JArray<int> getMarker(int index);
};

} // namespace rt4

#endif
