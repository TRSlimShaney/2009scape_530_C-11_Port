#ifndef RT4_LOADINGBAR_H
#define RT4_LOADINGBAR_H

#include "core/Object.h"


namespace rt4 {

class Client;
class Font;

class LoadingBar {
public:
    static void render(Client& client, bool drawBackground, const Ref<Font>& font);
};

} // namespace rt4

#endif
