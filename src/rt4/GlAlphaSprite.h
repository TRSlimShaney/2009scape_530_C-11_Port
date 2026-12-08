// rt4/GlAlphaSprite.java -> C++11. Hand-ported.
#ifndef RT4_GLALPHASPRITE_H
#define RT4_GLALPHASPRITE_H

#include "jvm/jvm.h"
#include "rt4/GlSprite.h"

namespace rt4 {

class SoftwareSprite;

// client!el
class GlAlphaSprite : public GlSprite {  // Java class
public:
    GlAlphaSprite(jint width, jint height, jint offsetX, jint offsetY, jint innerWidth, jint innerHeight, jvm::JArray<jint> pixels);  // client!el.<init> (IIIIII[I)V
    explicit GlAlphaSprite(jvm::Ref<SoftwareSprite> sprite);  // client!el.<init> (Lclient!mm;)V
    virtual ~GlAlphaSprite();

    virtual void uploadPixels(jvm::JArray<jint> pixels) override;  // client!el.a ([I)V
};

} // namespace rt4

#endif
