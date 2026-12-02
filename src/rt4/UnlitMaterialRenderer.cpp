// rt4/UnlitMaterialRenderer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/UnlitMaterialRenderer.h"

#include "rt4/GlRenderer.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/Preferences.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- UnlitMaterialRenderer -------------------------------------------------

UnlitMaterialRenderer::UnlitMaterialRenderer() {
}

UnlitMaterialRenderer::~UnlitMaterialRenderer() {
}

// client!ue.b ()V
void UnlitMaterialRenderer::bind() {
    if (Preferences::highDetailLighting) {
        GlRenderer::setLightingEnabled(false);
    }
}

// client!ue.c ()I
jint UnlitMaterialRenderer::getFlags() {
    return 0;
}

// client!ue.a (I)V
void UnlitMaterialRenderer::setArgument(jint argument) {
}

// client!ue.a ()V
void UnlitMaterialRenderer::unbind() {
    if (Preferences::highDetailLighting) {
        GlRenderer::setLightingEnabled(true);
    }
}


} // namespace rt4
