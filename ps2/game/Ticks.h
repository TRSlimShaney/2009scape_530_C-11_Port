// What has to go on while the client makes a picture, which can take long: sound, the controller, and showing what is drawn. The
// client has one thread for itself and one that mixes the sound, which doesn't wait for the first. Both count references to objects,
// for which this processor has no safe way; so the second only ever begins where the first isn't just doing that (ps2/client/Atomics.c).
#ifndef RT4_PS2_GAME_TICKS_H
#define RT4_PS2_GAME_TICKS_H

#include <cstdint>

namespace ticks {

// The lower, the more important
enum { WATCHING_PRIORITY = 18, CONTROLLER_PRIORITY = 20, SENDING_PRIORITY = 24, MIXING_PRIORITY = 40, CONNECTING_PRIORITY = 60, GAME_PRIORITY = 80 };

void start();                         // out of the game's thread
bool isGameThread();
int gameThread();
void startThread(void (*run)(), int stack, int priority);
enum Kind { EVERY_PICTURE, SOON, SAFELY };  // of the television, 60 or 50 a second; 200 a second; the same, but see above
void wait(Kind kind);                 // until the next one. Only one thread can wait for each
uint32_t pictures();                  // of the television so far
// Whether the game still goes on: alive() says so each time. When it hasn't for so long, waitForSilence returns in the thread that
// called it, with what was running at some moments since.
void alive();
struct Moment { uint32_t thread, place, from; };
enum { MOMENTS = 48 };
const Moment* waitForSilence();
int silentFor();                      // in seconds
bool printProfile();                  // if it is built for that, and now and then
#ifdef PROFILE
struct Load {
    uint32_t all, nobody, game;  // samples, a thousand a second: together, with nothing to do, and in the game's thread
};
Load load();        // since the start
void forgetSamples();
void onlyCount();   // no more profiles are printed, and samples are taken more often
#endif

} // namespace ticks

#endif
