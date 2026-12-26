#ifndef RT4_LOADINGBAR_H
#define RT4_LOADINGBAR_H

#include "core/Object.h"


namespace rt4 {

class Font;

class LoadingBar {
public:
    static void render(bool drawBackground, const Ref<Font>& font);
};

} // namespace rt4

#endif
