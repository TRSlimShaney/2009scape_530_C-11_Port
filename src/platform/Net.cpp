#include "platform/Net.h"

#include "core/Errors.h"
#include "core/OneThread.h"

#include <cstring>
#include <string>
#include <thread>


#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
typedef int socklen_t;
typedef u_long ByteCount;
const int SEND_FLAGS = 0;
#else
#include <arpa/inet.h>
#include <cerrno>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#define closesocket ::close
typedef int ByteCount;
const int SEND_FLAGS = MSG_NOSIGNAL;
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define WSAPOLLFD struct pollfd
#define WSAPoll poll
#define ioctlsocket ioctl
#endif

namespace platform {

namespace {

const int MAX_WAIT = 30000;  // milliseconds

void ensureStarted() {
#if defined(_WIN32)
    static const bool isStarted = [] {
        WSADATA data;
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    (void)isStarted;
#endif
}

class TcpSocket : public Socket {
public:
    explicit TcpSocket(SOCKET socket) : socket_(socket) {
        const int isOn = 1;
        setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&isOn), sizeof isOn);
    }
    ~TcpSocket() override {
        shutdown(socket_, 2);  // both ways
        closesocket(socket_);
    }

    int available() override {
        ByteCount count = 0;
        if (ioctlsocket(socket_, FIONREAD, &count) != 0) throw rt4::IoError("the connection failed");
        return (int)count;
    }

    int receive(int8_t* to, int length) override {
        WSAPOLLFD wait;
        wait.fd = socket_;
        wait.events = POLLIN;
        wait.revents = 0;
        if (WSAPoll(&wait, 1, MAX_WAIT) <= 0) throw rt4::IoError("nothing came");
        const int count = (int)recv(socket_, reinterpret_cast<char*>(to), length, 0);
        if (count < 0) throw rt4::IoError("the connection failed");
        return count;
    }

    void send(const int8_t* from, int length) override {
        while (length > 0) {
            const int count = (int)::send(socket_, reinterpret_cast<const char*>(from), length, SEND_FLAGS);
            if (count <= 0) throw rt4::IoError("the connection failed");
            from += count;
            length -= count;
        }
    }

    int sendSome(const int8_t* from, int length) override {
        setWaiting(false);
        const int count = (int)::send(socket_, reinterpret_cast<const char*>(from), length, SEND_FLAGS);
        const bool isFull = count < 0 && wouldWait();
        setWaiting(true);
        if (count <= 0 && !isFull) throw rt4::IoError("the connection failed");
        return isFull ? 0 : count;
    }

private:
    void setWaiting(bool waits) {
        ByteCount isOff = waits ? 0 : 1;
        if (ioctlsocket(socket_, FIONBIO, &isOff) != 0) throw rt4::IoError("the connection failed");
    }

    static bool wouldWait() {
#if defined(_WIN32)
        return WSAGetLastError() == WSAEWOULDBLOCK;
#else
        return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
    }

    const SOCKET socket_;
};

} // namespace

void Network::start(const std::function<void()>& job) {
    if (rt4::OneThread::isOn()) job();
    else std::thread(job).detach();
}

std::unique_ptr<Socket> Network::connect(const std::string& host, int port) {
    ensureStarted();
    addrinfo hints = addrinfo();
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* addresses = nullptr;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &addresses) != 0) throw rt4::IoError("unknown host " + host);
    SOCKET connected = INVALID_SOCKET;
    for (const addrinfo* address = addresses; address != nullptr && connected == INVALID_SOCKET; address = address->ai_next) {
        const SOCKET candidate = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (candidate == INVALID_SOCKET) continue;
        if (::connect(candidate, address->ai_addr, (socklen_t)address->ai_addrlen) == 0) connected = candidate;
        else closesocket(candidate);
    }
    freeaddrinfo(addresses);
    if (connected == INVALID_SOCKET) throw rt4::IoError("no connection to " + host);
    return std::unique_ptr<Socket>(new TcpSocket(connected));
}

std::string Network::hostName(int address) {
    ensureStarted();
    sockaddr_in in = sockaddr_in();
    in.sin_family = AF_INET;
    in.sin_addr.s_addr = htonl((uint32_t)address);
    char name[NI_MAXHOST];
    if (getnameinfo(reinterpret_cast<const sockaddr*>(&in), sizeof in, name, sizeof name, nullptr, 0, 0) == 0) return name;
    std::string numbers;
    for (int shift = 24; shift >= 0; shift -= 8) numbers += std::to_string((uint32_t)address >> shift & 255) + (shift == 0 ? "" : ".");
    return numbers;
}

std::vector<std::string> Network::addresses(const std::string& host) {
    ensureStarted();
    std::vector<std::string> all;
    addrinfo hints = addrinfo();
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &found) != 0) return all;
    for (const addrinfo* address = found; address != nullptr; address = address->ai_next) {
        char numbers[NI_MAXHOST];
        if (getnameinfo(address->ai_addr, (socklen_t)address->ai_addrlen, numbers, sizeof numbers, nullptr, 0, NI_NUMERICHOST) != 0) continue;
        const std::string text = numbers, prefix = "::ffff:";  // before one of the old kind, written as a new one
        all.push_back(text.compare(0, prefix.size(), prefix) == 0 ? text.substr(prefix.size()) : text);
    }
    freeaddrinfo(found);
    return all;
}

void Network::openBrowser(const std::string& url) {
#if defined(_WIN32)
    start([url] { ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL); });
#else
    (void)url;
#endif
}

static Network s_internet;
Network* network = &s_internet;

} // namespace platform
