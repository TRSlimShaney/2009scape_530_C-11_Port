#ifndef RT4_SMOOTHMOTION_H
#define RT4_SMOOTHMOTION_H

namespace rt4 {

// Not in the original, where everything moves in the game's 50 steps a second, however many frames are drawn.
// This draws people and the camera on their way from where they were before the last step to where they are,
// so they are shown up to a step late. The game itself never sees those places.
class SmoothMotion {
public:
    static void beforeStep();            // remembers where everything is
    static void setPart(double newPart); // of the last step, that is over now. Until this is called there is no smoothing
    static bool isOn();
    static double part();                // 1 if it's off
    static double between(double from, double to) { return from + (to - from) * part(); }
    static double turnBetween(double from, double to);  // angles, the short way round

    // While there is one, people are at the places to draw them at.
    class Scope {
    public:
        Scope();
        ~Scope();
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    };
};

} // namespace rt4

#endif
