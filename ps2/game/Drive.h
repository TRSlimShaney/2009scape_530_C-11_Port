// The console's drives, in place of src/core/Files.cpp and src/cache/FileOnDisk.cpp: the hard drive, a USB stick, or a folder of
// the computer that an emulator runs on.
#ifndef RT4_PS2_GAME_DRIVE_H
#define RT4_PS2_GAME_DRIVE_H

#include <string>

namespace drive {

// The folder with the game's files, with a "/" at its end, or "" if there is none. program: where this program was started from.
// Waits for a stick to be ready. tell(text) says where it looks.
std::string findGame(const char* program, void (*tell)(const char* text));
void useFolder(const std::string& folder);  // names without a drive are in there

} // namespace drive

#endif
