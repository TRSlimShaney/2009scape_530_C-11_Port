// The television: takes what the client's ChipPainter and its scene (Live) make, and sends it to the graphics chip (Chain), or on
// a PC to what stands for it. A picture is on the television as soon as it is complete.
#ifndef RT4_PS2_CLIENT_SCREEN_H
#define RT4_PS2_CLIENT_SCREEN_H

class Live;
namespace rt4 {
class ChipPainter;
class Client;
}

namespace screen {

void start(rt4::Client& client, const char* programs);  // the television shows it from now on
rt4::ChipPainter& painter();
Live& scene();
bool save(const char* path);  // on a PC, the last picture

} // namespace screen

#endif
