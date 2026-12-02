// rt4/GlobalJsonConfig.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlobalJsonConfig.h"

#include "rt4/GlobalConfig.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlobalJsonConfig ------------------------------------------------------

jvm::Ref<GlobalJsonConfig> GlobalJsonConfig::instance;

GlobalJsonConfig::GlobalJsonConfig() {
    this->mouseWheelZoom = GlobalConfig::MOUSEWHEEL_ZOOM;  // field initializer
}

GlobalJsonConfig::~GlobalJsonConfig() {
}

void GlobalJsonConfig::load(jvm::String path) {
    RT4_NOT_PORTED("GlobalJsonConfig.load(String)");
    /* Java:
    {
        Gson gson = new Gson();

        try {
            instance = gson.fromJson(new FileReader(path), GlobalJsonConfig.class);
        } catch (Exception ex) {
            System.err.println("No config.json file, using defaults");
        }
    }
    */
}


} // namespace rt4
