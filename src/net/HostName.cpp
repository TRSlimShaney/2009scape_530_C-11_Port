#include "net/HostName.h"

#include "core/OneThread.h"
#include "platform/Net.h"

namespace rt4 {

Ref<HostName> HostName::find(int address) {
    const Ref<HostName> host(new HostName(address));
    if (OneThread::isOn()) return host;  // the game would wait for it; the address does
    platform::network->start([host] {
        host->name_ = platform::network->hostName(host->address);
        host->isKnown_ = true;
    });
    return host;
}

Text HostName::text() const { return isKnown_ ? Text(name_.c_str()) : Text::ipAddress(address); }

} // namespace rt4
