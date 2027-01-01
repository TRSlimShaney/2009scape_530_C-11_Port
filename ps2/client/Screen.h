// The television: takes what the client's ChipPainter and its scene (Live) make, and sends it to the graphics chip (Chain), or on
// a PC to what stands for it. A picture is on the television as soon as it is complete.
#ifndef RT4_PS2_CLIENT_SCREEN_H
#define RT4_PS2_CLIENT_SCREEN_H

#include "platform/Window.h"

class Live;
namespace rt4 {
class ChipPainter;
class Client;
}

namespace screen {

void start(rt4::Client& client, const char* programs);  // the television shows it from now on
rt4::ChipPainter& painter();
Live& scene();
// A picture that isn't made by the chip, such as the login screen, as large as the television shows, but for its edges. Nothing
// happens right after one that the chip made: the client shows its own then, too, which has nothing in it.
void showPlain(const int* pixels, int width, int height);
// Onto the picture that is shown, for what the client only draws parts of anew. Places are in a picture of this size.
void fill(const platform::Window::Box& area, int width, int height, int rgb);
void sendFills();  // if there were any since the last time
bool save(const char* path);  // on a PC, the last picture

} // namespace screen

#endif
