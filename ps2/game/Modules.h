// The console's own processor for drives, controllers, sound and the network (the IOP) needs programs for each of these. They are in
// this program, from the kit's ps2_drivers.
#ifndef RT4_PS2_GAME_MODULES_H
#define RT4_PS2_GAME_MODULES_H

namespace modules {

void startAnew();     // whatever the program before had there is gone
void loadDrives();    // the hard drive and USB sticks; and a folder of the computer, in an emulator
void loadDevices();   // controllers and sound

} // namespace modules

#endif
