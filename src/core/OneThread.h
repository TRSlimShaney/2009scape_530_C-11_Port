// Not in the original: whether the client does everything on one thread but the sound, as a console does best, which has
// one processor and little room for stacks. On a computer it has several: -Drt4.oneThread turns it on, and -Drt4.oneThread=off off for a ConsoleProfile.
#ifndef RT4_ONETHREAD_H
#define RT4_ONETHREAD_H

namespace rt4 {

class OneThread {
public:
    static bool isOn() { return isOn_; }
    static void turn(bool on) { isOn_ = on; }  // before the client starts

private:
    static bool isOn_;
};

} // namespace rt4

#endif
