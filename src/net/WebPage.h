#ifndef RT4_WEBPAGE_H
#define RT4_WEBPAGE_H

#include "core/Text.h"

namespace rt4 {

class WebPage {
public:
    static void open(const Text& address);  // in the user's browser, if it is the address of a web page
};

} // namespace rt4

#endif
