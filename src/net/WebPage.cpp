#include "net/WebPage.h"

#include "jvm/jdk.h"
#include "platform/Net.h"

namespace rt4 {

void WebPage::open(const Text& address) {
    const std::string url = jvm::newStringLatin1(address.toByteArray());
    static const char* const ALLOWED = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789?&=,.%+-_#:/*";
    const bool isWeb = url.compare(0, 7, "http://") == 0 || url.compare(0, 8, "https://") == 0;
    if (isWeb && url.find_first_not_of(ALLOWED) == std::string::npos) platform::network->openBrowser(url);
}

} // namespace rt4
