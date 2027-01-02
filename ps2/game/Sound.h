#ifndef RT4_PS2_GAME_SOUND_H
#define RT4_PS2_GAME_SOUND_H

namespace sound {
void start();      // when its module is there, and the ticks
void startChip();  // it plays the notes of songs by itself, if its module is there (ChipPlayer.cpp)
void report();  // if it is built for that (ticks::printProfile)
}

#endif
