#include "config/GlobalConfig.h"

#include "core/RsaKey.h"

namespace rt4 {

bool GlobalConfig::keepsMistakes = false;
const char* const GlobalConfig::EXTENDED_CONFIG_PATH = "config.json";
const char* const GlobalConfig::DEFAULT_HOSTNAME = "test.2009scape.org";
constexpr float GlobalConfig::VIEW_FADE_DISTANCE;
bool GlobalConfig::USE_ISAAC = false;

const RsaKey& GlobalConfig::rsaKey() {
    static const RsaKey key(
        "96982303379631821170939875058071478695026608406924780574168393250855797534862289546229721580153879336741"
        "968220328805101128831071152160922518190059946555203865621183480223212969502122536662721687753974815205744"
        "569357388338433981424032996046420057284324856368815997832596174397728134370577184183004453899764051",
        65537);
    return key;
}

} // namespace rt4
