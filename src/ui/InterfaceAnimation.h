// Moves the models in the interfaces.
#ifndef RT4_UI_INTERFACEANIMATION_H
#define RT4_UI_INTERFACEANIMATION_H

namespace rt4 {

class Client;

class InterfaceAnimation {
public:
    static void restart(Client& client, int interfaceId);
    static void update(Client& client, int interfaceId);  // by the cycles since the last frame; also those opened in it
};

} // namespace rt4

#endif
