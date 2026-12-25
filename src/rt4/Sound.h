#ifndef RT4_SOUND_H
#define RT4_SOUND_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Sound : public Node {  // Java abstract class
public:
    int position{};

    Sound();
    virtual ~Sound();

};

} // namespace rt4

#endif
