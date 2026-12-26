// Moves the models in the interfaces.
#ifndef RT4_UI_INTERFACEANIMATION_H
#define RT4_UI_INTERFACEANIMATION_H

namespace rt4 {

class InterfaceAnimation {
public:
    static void restart(int interfaceId);
    static void update(int interfaceId);  // by the cycles since the last frame; also those opened in it
};

} // namespace rt4

#endif
