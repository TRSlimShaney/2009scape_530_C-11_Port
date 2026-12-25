#include "graphics/UnlitMaterialRenderer.h"

#include "config/Preferences.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialRenderer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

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
