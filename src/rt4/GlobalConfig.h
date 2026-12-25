#ifndef RT4_GLOBALCONFIG_H
#define RT4_GLOBALCONFIG_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GlobalConfig : public jvm::JObject {
public:
    static jvm::Ref<jext::java_math_BigInteger> RSA_MODULUS;  // initializer not ported
    static jvm::Ref<jext::java_math_BigInteger> RSA_EXPONENT;  // initializer not ported
    static jvm::String EXTENDED_CONFIG_PATH;
    static jvm::String DEFAULT_HOSTNAME;
    static int DEFAULT_PORT;
    static int ALTERNATE_PORT;
    static bool SELECT_DEFAULT_WORLD;
    static bool LOGIN_USE_STRINGS;
    static bool LOGIN_EXTRA_INFO;
    static bool LOGIN_FAKE_IDX28;
    static bool USE_ISAAC;
    static int TILE_DISTANCE;
    static int VIEW_DISTANCE;  // initializer not ported
    static float VIEW_FADE_DISTANCE;  // initializer not ported
    static bool USE_SHIFT_CLICK;
    static bool USE_TWEENING;
    static bool BILINEAR_MINIMAP;
    static bool MOUSEWHEEL_ZOOM;
    static int JS5_RESPONSE_TIMEOUT;
    static int AUDIO_SAMPLE_RATE;

    GlobalConfig();
    virtual ~GlobalConfig();

    static void clinit();
};

} // namespace rt4

#endif
