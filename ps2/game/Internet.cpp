// platform/Net.h for the console's network adapter: an address from the router (DHCP), and the kit's own TCP/IP, which runs here
// and not on the console's second processor.
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <delaythread.h>
#include <kernel.h>
#include <netdb.h>
extern "C" {
#include <netman.h>  // it doesn't say so itself
}
#include <ps2_network_driver.h>
#include <ps2ip.h>
#include <sys/select.h>
#include <unistd.h>

#include "Ticks.h"
#include "core/Errors.h"
#include "core/PortFile.h"
#include "platform/Net.h"

extern "C" int _ps2sdk_ioctl(int file, int request, void* data);  // ps2sdkapi.h doesn't say that it is C

// The kit's thread that takes what arrives has 64 places for it, one for each packet however small, and when all are taken it asks
// again and again without a pause. It comes before the game's thread, which would empty them: the game stood still for good after
// a server had sent many small packets while a map was loaded. So it pauses; the adapter keeps what comes meanwhile, or it is sent again.
extern "C" int __real_NetManRegisterNetworkStack(const NetManNetProtStack* stack);

namespace {

void* (*s_takePlace)(unsigned int size, void** content);

void* takePlaceOrPause(unsigned int size, void** content) {
    void* const place = s_takePlace(size, content);
    if (place == nullptr) DelayThread(2000);
    return place;
}

} // namespace

// build.sh has the linker use this one.
extern "C" int __wrap_NetManRegisterNetworkStack(const NetManNetProtStack* stack) {
    NetManNetProtStack ours = *stack;
    s_takePlace = ours.AllocRxPacket;
    ours.AllocRxPacket = takePlaceOrPause;
    return __real_NetManRegisterNetworkStack(&ours);
}

namespace platform {

namespace {

// The kit passes these on as they are, but its own header for sockets has other numbers than its TCP/IP.
enum { LWIP_SOCKET_LEVEL = 0xFFF, LWIP_WITHOUT_WAITING = 8 };

const int MOST_WAIT = 30;     // seconds, for what should come
const int MOST_CONNECT = 10;
const int MOST_LINK = 5;      // for the cable, while the game loads
const int MOST_ADDRESS = 15;  // for the router's answer, when there is a cable

// The kit's threads for the internet would come after the game's, which doesn't pause while it loads. So the game's is the last one
// while they start, and then they are put before it.
struct GameWaits {
    GameWaits() { ChangeThreadPriority(ticks::gameThread(), 125); }
    ~GameWaits();
};

GameWaits::~GameWaits() {
    for (int thread = 1; thread < 256; thread++) {
        ee_thread_status_t status;
        if (thread == ticks::gameThread() || ReferThreadStatus(thread, &status) < 0 || status.status == THS_DORMANT) continue;
        if (status.current_priority < ticks::GAME_PRIORITY || status.current_priority > 126) continue;  // the last one is the kernel's own
        std::printf("internet: thread %d had priority %d\n", thread, status.current_priority);
        ChangeThreadPriority(thread, ticks::CONNECTING_PRIORITY - 1);
    }
    ChangeThreadPriority(ticks::gameThread(), ticks::GAME_PRIORITY);
}

// What network.txt says, such as "address=192.168.1.50"; 0 if it doesn't
in_addr_t wantedAddress(const std::string& text, const std::string& name) {
    const size_t at = text.find(name + "=");
    unsigned a, b, c, d;
    if (at == std::string::npos || std::sscanf(text.c_str() + at + name.size() + 1, "%u.%u.%u.%u", &a, &b, &c, &d) != 4) return 0;
    return htonl(a << 24 | b << 16 | c << 8 | d);
}

bool hasCable() { return NetManIoctl(NETMAN_NETIF_IOCTL_GET_LINK_STATUS, nullptr, 0, nullptr, 0) == NETMAN_NETIF_ETH_LINK_STATE_UP; }

// Within some seconds; at once if there is no cable
bool hasAddress() {
    for (int tries = 0; tries < MOST_ADDRESS * 10 && hasCable(); tries++) {
        ip4_addr address = {}, mask = {}, gateway = {};
        if (eeip_get_current_config(&address, &mask, &gateway) >= 0 && address.addr != 0) return true;
        DelayThread(100 * 1000);
    }
    return false;
}

// Looked at again for the next connection if it doesn't work: the cable may have been put in since. Without one the kit's TCP/IP isn't
// even started. And it is only set up once: the kit would add the adapter to its list a second time, which then goes round in a circle.
// Whatever goes through that never ends, and the game stood still.
void ensureStarted() {
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    static bool isLoaded = false, isSetUp = false, isReady = false, isMissing = false;
    if (isReady) return;
    if (isSetUp) {
        isReady = hasAddress();
        if (!isReady) throw rt4::IoError("no network");
        return;
    }
    if (isMissing) throw rt4::IoError("no network adapter");
    const GameWaits waits;
    if (!isLoaded) {
        const int result = init_network_driver(true);
        std::printf("internet: modules: %d\n", result);
        isMissing = result != EEIP_INIT_STATUS_OK;  // another try would say that all is well
        if (isMissing) throw rt4::IoError("no network adapter");
        isLoaded = true;
        NetManInit();
        for (int tries = 0; tries < MOST_LINK * 10 && !hasCable(); tries++) DelayThread(100 * 1000);  // it takes a moment to be seen
    }
    const bool isConnected = hasCable();
    std::printf("internet: cable: %d\n", isConnected);
    if (!isConnected) throw rt4::IoError("no network cable");
    eeip_network_config_t wanted;
    eeip_network_config_default_dhcp(&wanted);
    const std::string text = rt4::PortFile::read("network.txt");
    wanted.ip.addr = wantedAddress(text, "address");
    if (wanted.ip.addr != 0) {
        wanted.use_dhcp = false;
        wanted.netmask.addr = wantedAddress(text, "mask");
        wanted.gateway.addr = wantedAddress(text, "gateway");
        if (wanted.netmask.addr == 0) wanted.netmask.addr = htonl(0xFFFFFF00);
    }
    wanted.timeout_seconds = MOST_ADDRESS;
    isSetUp = true;
    const int result = configure_eeip_network(&wanted);
    std::printf("internet: address: %d\n", result);
    ip_addr_t names = {};
    names.addr = wantedAddress(text, "names");
    if (!wanted.use_dhcp) dns_setserver(0, &names);
    isReady = result == EEIP_NET_STATUS_OK || (result == EEIP_NET_STATUS_DHCP_TIMEOUT && hasAddress());
    if (!isReady) throw rt4::IoError("no network");
}

// Whether something can be read, or written, within this time
bool isReadyWithin(int socket, bool toRead, int seconds) {
    fd_set wanted;
    FD_ZERO(&wanted);
    FD_SET(socket, &wanted);
    timeval most = {};
    most.tv_sec = seconds;
    return ::select(socket + 1, toRead ? &wanted : nullptr, toRead ? nullptr : &wanted, nullptr, &most) > 0;
}

void setWaiting(int socket, bool waits) {
    unsigned long isOff = waits ? 0 : 1;
    if (_ps2sdk_ioctl(socket, FIONBIO, &isOff) != 0) throw rt4::IoError("the connection failed");
}

class TcpSocket : public Socket {
public:
    explicit TcpSocket(int socket) : socket_(socket) {
        const int isOn = 1;
        ::setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY, &isOn, sizeof isOn);
    }
    ~TcpSocket() override {
        ::shutdown(socket_, 2);
        ::close(socket_);
    }

    // The kit's TCP/IP can't tell how much has come. So it is fetched here, as much as there is.
    int available() override {
        while (!isAtEnd_ && left() < MOST_KEPT) {
            if (from_ > 0 && from_ == (int)kept_.size()) {
                kept_.clear();
                from_ = 0;
            }
            int8_t part[2048];
            const int count = (int)::recv(socket_, part, sizeof part, LWIP_WITHOUT_WAITING);
            if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
            if (count < 0) throw rt4::IoError("the connection failed (" + std::to_string(errno) + ")");
            isAtEnd_ = count == 0;
            if (from_ > MOST_KEPT) {
                kept_.erase(kept_.begin(), kept_.begin() + from_);
                from_ = 0;
            }
            kept_.insert(kept_.end(), part, part + count);
        }
        return left();
    }

    int receive(int8_t* to, int length) override {
        if (available() == 0 && !isAtEnd_) {
            if (!isReadyWithin(socket_, true, MOST_WAIT)) throw rt4::IoError("nothing came");
            available();
        }
        const int count = std::min(length, left());
        std::copy(kept_.begin() + from_, kept_.begin() + from_ + count, to);
        from_ += count;
        return count;
    }

    void send(const int8_t* from, int length) override {
        while (length > 0) {
            const int count = (int)::send(socket_, from, (size_t)length, 0);
            if (count <= 0) throw rt4::IoError("the connection failed");
            from += count;
            length -= count;
        }
    }

    int sendSome(const int8_t* from, int length) override {
        const int count = (int)::send(socket_, from, (size_t)length, LWIP_WITHOUT_WAITING);
        if (count > 0) return count;
        int error = 0;
        socklen_t size = sizeof error;
        if (!isReadyWithin(socket_, false, 0)) return 0;  // it is full
        if (::getsockopt(socket_, LWIP_SOCKET_LEVEL, SO_ERROR, &error, &size) != 0 || error != 0) throw rt4::IoError("the connection failed");
        return 0;
    }

private:
    enum { MOST_KEPT = 64 * 1024 };  // the game's longest message is shorter

    int left() const { return (int)kept_.size() - from_; }

    const int socket_;
    std::vector<int8_t> kept_;
    int from_ = 0;  // what is before it has been read
    bool isAtEnd_ = false;
};

in_addr_t addressOf(const std::string& host) {
    unsigned a, b, c, d;
    char more;
    if (std::sscanf(host.c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &more) == 4 && (a | b | c | d) < 256) return htonl(a << 24 | b << 16 | c << 8 | d);
    const hostent* const found = ::gethostbyname(host.c_str());
    if (found == nullptr || found->h_addr_list[0] == nullptr) throw rt4::IoError("unknown host " + host);
    in_addr_t address;
    std::memcpy(&address, found->h_addr_list[0], sizeof address);
    return address;
}

std::string inNumbers(uint32_t address) {  // the first number highest
    std::string numbers;
    for (int shift = 24; shift >= 0; shift -= 8) numbers += std::to_string(address >> shift & 255) + (shift == 0 ? "" : ".");
    return numbers;
}

} // namespace

// An address takes some seconds, and a connection that nobody answers too: the game goes on meanwhile.
// Before the game's thread, which doesn't pause at all while it loads.
void Network::start(const std::function<void()>& job) {
    ChangeThreadPriority(ticks::gameThread(), 125);  // or the new one wouldn't even begin
    std::thread([job] {
        ChangeThreadPriority(GetThreadId(), ticks::CONNECTING_PRIORITY);
        ChangeThreadPriority(ticks::gameThread(), ticks::GAME_PRIORITY);
        job();
    }).detach();
}

std::unique_ptr<Socket> Network::connect(const std::string& host, int port) {
    isMissing_ = true;  // should that throw
    ensureStarted();
    isMissing_ = false;
    sockaddr_in to = {};
    to.sin_len = sizeof to;
    to.sin_family = AF_INET;
    to.sin_port = htons((uint16_t)port);
    to.sin_addr.s_addr = addressOf(host);
    const int socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket < 0) throw rt4::IoError("no more connections");
    try {
        setWaiting(socket, false);
        int error = 0;
        socklen_t size = sizeof error;
        ::connect(socket, reinterpret_cast<const sockaddr*>(&to), sizeof to);
        const bool isConnected = isReadyWithin(socket, false, MOST_CONNECT) && ::getsockopt(socket, LWIP_SOCKET_LEVEL, SO_ERROR, &error, &size) == 0 && error == 0;
        std::printf("internet: %s:%d: %s %d\n", host.c_str(), port, isConnected ? "connected" : "failed", error);
        if (!isConnected) throw rt4::IoError("no connection to " + host);
        setWaiting(socket, true);
    } catch (const rt4::IoError&) {
        ::close(socket);
        throw;
    }
    return std::unique_ptr<Socket>(new TcpSocket(socket));
}

std::string Network::hostName(int address) { return inNumbers((uint32_t)address); }

std::vector<std::string> Network::addresses(const std::string& host) {
    try {
        ensureStarted();
        return std::vector<std::string>(1, inNumbers(ntohl(addressOf(host))));
    } catch (const rt4::IoError&) {
        return std::vector<std::string>();
    }
}

void Network::openBrowser(const std::string&) {}

static Network s_internet;
Network* network = &s_internet;

} // namespace platform
