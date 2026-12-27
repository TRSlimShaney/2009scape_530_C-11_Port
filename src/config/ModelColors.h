#ifndef RT4_MODELCOLORS_H
#define RT4_MODELCOLORS_H

#include <cstdint>

#include "core/Array.h"

namespace rt4 {

class Client;
class Buffer;
class GlModel;
class RawModel;

// What an object, NPC... changes in its model: each colour and texture of the first list into the one of the
// second. Null without any.
struct ModelColors {
    Array<int16_t> from, to;
    Array<int8_t> palette;  // for the first colours: a number in Client::recolorPalette, instead of the one in to
    Array<int16_t> texturesFrom, texturesTo;

    // Reads a field of the configuration, or returns false when it isn't about this.
    bool decodeField(int field, Buffer& buffer);

    void apply(Client& client, RawModel& model) const;
    void applyWithoutPalette(Client& client, RawModel& model) const;
    void applyWithoutPalette(Client& client, GlModel& model) const;
};

} // namespace rt4

#endif
