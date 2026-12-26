#ifndef RT4_HOSTNAME_H
#define RT4_HOSTNAME_H

#include <atomic>
#include <string>

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

// The name of a computer on the internet, which takes a while to find out.
class HostName : public Object {
public:
    static Ref<HostName> find(int address);

    const int address;
    bool isKnown() const { return isKnown_; }
    Text text() const;  // the address, until the name is known

private:
    explicit HostName(int ofAddress) : address(ofAddress), isKnown_(false) {}

    std::string name_;
    std::atomic<bool> isKnown_;
};

} // namespace rt4

#endif
