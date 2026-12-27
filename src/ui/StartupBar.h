#ifndef RT4_STARTUPBAR_H
#define RT4_STARTUPBAR_H

#include "core/Text.h"

namespace rt4 {

class Client;

// How far the client is with loading, before it has its own fonts and pictures.
class StartupBar {
public:
    static void draw(Client& client, bool isEverything, const Text& title, const Text& text, int percent);
};

} // namespace rt4

#endif
