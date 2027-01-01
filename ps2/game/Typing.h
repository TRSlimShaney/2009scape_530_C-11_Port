#ifndef RT4_PS2_TYPING_H
#define RT4_PS2_TYPING_H

namespace rt4 {
class Client;
}

namespace typing {
#ifdef PROFILE
void work(rt4::Client& client);  // around each frame
#else
inline void work(rt4::Client&) {}
#endif
}

#endif
