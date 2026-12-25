#include "rt4/UnlitMaterialRenderer.h"

#include "rt4/GlRenderer.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/Preferences.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

UnlitMaterialRenderer::UnlitMaterialRenderer() {
}

UnlitMaterialRenderer::~UnlitMaterialRenderer() {
}

void UnlitMaterialRenderer::bind() {
    if (Preferences::highDetailLighting) {
        GlRenderer::setLightingEnabled(false);
    }
}

int UnlitMaterialRenderer::getFlags() {
    return 0;
}

void UnlitMaterialRenderer::setArgument(int argument) {
}

void UnlitMaterialRenderer::unbind() {
    if (Preferences::highDetailLighting) {
        GlRenderer::setLightingEnabled(true);
    }
}

} // namespace rt4
