// The game's files for the test. On the PC they are the real ones, and what the client reads of them is noted, so that just that
// can be put into a pack; the PlayStation 2 has the pack in its memory, so the time of a drive isn't in the results.
#ifndef RT4_PS2_CLIENT_DISK_H
#define RT4_PS2_CLIENT_DISK_H

#include <cstdint>
#include <string>
#include <vector>

namespace disk {
extern int missing, written;  // reads of what isn't in the pack; writes, which go nowhere
extern bool keepsAll;  // or a part of the pack goes when it was read as often as on the PC
void useFolder(const std::string& folder);
void usePack(const uint8_t* pack);  // copies it: it may lie where the heap comes later. A part gives its memory back when it was read as often as on the PC.
std::vector<uint8_t> makePack();    // of what was read since useFolder
}

#endif
