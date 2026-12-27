#ifndef RT4_GLOBALCONFIG_H
#define RT4_GLOBALCONFIG_H

namespace rt4 {

class RsaKey;

// What is fixed for this client, whatever the player's preferences.
class GlobalConfig {
public:
    static const char* const EXTENDED_CONFIG_PATH;
    static const char* const DEFAULT_HOSTNAME;
    static const RsaKey& rsaKey();
    // Two mistakes of the original that its recorded results contain: a login or a change of world that fails 1
    // time in 14, and people who vanish when only a part of a body is animated. Only the tests that compare
    // with those results turn this on.
    bool keepsMistakes = false;
    static const int MOST_ENCRYPTED = 130;  // bytes, with it: a length, a sign and 1024 bits

    enum : int {
        DEFAULT_PORT = 43594,
        ALTERNATE_PORT = 43593,
        TILE_DISTANCE = 56,  // how far HD draws
        VIEW_DISTANCE = TILE_DISTANCE * 128,
        AUDIO_SAMPLE_RATE = 22050,
    };
    static constexpr float VIEW_FADE_DISTANCE = TILE_DISTANCE / 28.0f * 256.0f;

    static constexpr bool LOGIN_USE_STRINGS = true;
    static constexpr bool LOGIN_EXTRA_INFO = true;
    static constexpr bool LOGIN_FAKE_IDX28 = true;
    static constexpr bool USE_SHIFT_CLICK = true;
    static constexpr bool USE_TWEENING = true;
    bool USE_ISAAC = false;  // the 2009scape servers don't; the tests do
};

} // namespace rt4

#endif
