// rt4/GlobalConfig.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlobalConfig.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlobalConfig ----------------------------------------------------------

jvm::Ref<jext::java_math_BigInteger> GlobalConfig::RSA_MODULUS;
jvm::Ref<jext::java_math_BigInteger> GlobalConfig::RSA_EXPONENT;
jvm::String GlobalConfig::EXTENDED_CONFIG_PATH = "config.json";
jvm::String GlobalConfig::DEFAULT_HOSTNAME = "test.2009scape.org";
jint GlobalConfig::DEFAULT_PORT = 43594;
jint GlobalConfig::ALTERNATE_PORT = 43593;
jboolean GlobalConfig::SELECT_DEFAULT_WORLD = true;
jboolean GlobalConfig::LOGIN_USE_STRINGS = true;
jboolean GlobalConfig::LOGIN_EXTRA_INFO = true;
jboolean GlobalConfig::LOGIN_FAKE_IDX28 = true;
jboolean GlobalConfig::USE_ISAAC = false;
jint GlobalConfig::TILE_DISTANCE = 56;
jint GlobalConfig::VIEW_DISTANCE;
jfloat GlobalConfig::VIEW_FADE_DISTANCE;
jboolean GlobalConfig::USE_SHIFT_CLICK = true;
jboolean GlobalConfig::USE_TWEENING = true;
jboolean GlobalConfig::BILINEAR_MINIMAP = true;
jboolean GlobalConfig::MOUSEWHEEL_ZOOM = true;
jint GlobalConfig::JS5_RESPONSE_TIMEOUT = 5000;
jint GlobalConfig::AUDIO_SAMPLE_RATE = 22050;

GlobalConfig::GlobalConfig() {
}

GlobalConfig::~GlobalConfig() {
}

// static initializers, in Java's textual order
void GlobalConfig::clinit() {
    RSA_MODULUS = jvm::jnew<jext::java_math_BigInteger>(jvm::String("96982303379631821170939875058071478695026608406924780574168393250855797534862289546229721580153879336741968220328805101128831071152160922518190059946555203865621183480223212969502122536662721687753974815205744569357388338433981424032996046420057284324856368815997832596174397728134370577184183004453899764051"));
    RSA_EXPONENT = jvm::jnew<jext::java_math_BigInteger>(jvm::String("65537"));
    VIEW_DISTANCE = GlobalConfig::TILE_DISTANCE * 128;
    VIEW_FADE_DISTANCE = ((jfloat)GlobalConfig::TILE_DISTANCE / 28.0f) * 256.0f;
}


} // namespace rt4
