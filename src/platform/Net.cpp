#include "platform/Net.h"

#include <cstring>
#include <string>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
typedef int socklen_t;
#define RT4_CLOSESOCKET closesocket
#define RT4_INVALID ((intptr_t)INVALID_SOCKET)
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdlib>
#define RT4_CLOSESOCKET ::close
#define RT4_INVALID ((intptr_t)-1)
#endif

namespace {

#if defined(_WIN32)
struct WinsockInit {
    WinsockInit() { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); }
    ~WinsockInit() { WSACleanup(); }
};
void ensureNet() { static WinsockInit init; }
#else
void ensureNet() {}
#endif

class SocketInputStream : public jext::java_io_InputStream {
public:
    explicit SocketInputStream(jvm::Ref<jext::java_net_Socket> s) : s_(s) {}
    jint read() override {
        jbyte b;
        jint n = s_->recvSome(&b, 1);
        return n <= 0 ? -1 : (b & 0xFF);
    }
    jint read(const jvm::JArray<jbyte>& b, jint off, jint len) override {
        if (off < 0 || len < 0 || off > b.length() - len) throw jvm::IndexOutOfBoundsException();
        if (len == 0) return 0;
        return s_->recvSome(b.data() + off, len);
    }
    jint available() override { return s_->available(); }
    void close() override { s_->close(); }
private:
    jvm::Ref<jext::java_net_Socket> s_;
};

class SocketOutputStream : public jext::java_io_OutputStream {
public:
    explicit SocketOutputStream(jvm::Ref<jext::java_net_Socket> s) : s_(s) {}
    void write(jint b) override {
        jbyte c = (jbyte)b;
        s_->sendAll(&c, 1);
    }
    void write(const jvm::JArray<jbyte>& b, jint off, jint len) override {
        if (off < 0 || len < 0 || off > b.length() - len) throw jvm::IndexOutOfBoundsException();
        s_->sendAll(b.data() + off, len);
    }
    void close() override { s_->close(); }
private:
    jvm::Ref<jext::java_net_Socket> s_;
};

} // namespace

namespace jext {

jvm::Ref<java_net_Socket> java_net_Socket::connect(const jvm::String& host, jint port) {
    ensureNet();
    struct addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = nullptr;
    std::string ports = std::to_string(port);
    if (getaddrinfo(host.c_str(), ports.c_str(), &hints, &res) != 0 || !res) throw jvm::IOException("UnknownHostException: " + host);
    intptr_t fd = RT4_INVALID;
    for (struct addrinfo* a = res; a; a = a->ai_next) {
        fd = (intptr_t)socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd == RT4_INVALID) continue;
        if (::connect((decltype(socket(0, 0, 0)))fd, a->ai_addr, (socklen_t)a->ai_addrlen) == 0) break;
        RT4_CLOSESOCKET((decltype(socket(0, 0, 0)))fd);
        fd = RT4_INVALID;
    }
    freeaddrinfo(res);
    if (fd == RT4_INVALID) throw jvm::IOException("ConnectException: Connection refused");
    java_net_Socket* s = new java_net_Socket();
    s->fd_ = fd;
    return jvm::Ref<java_net_Socket>(s);
}

jvm::Ref<java_net_Socket> java_net_Socket::fromStreams(jvm::Ref<java_io_InputStream> in, jvm::Ref<java_io_OutputStream> out) {
    java_net_Socket* s = new java_net_Socket();
    s->in_ = in;
    s->out_ = out;
    return jvm::Ref<java_net_Socket>(s);
}

java_net_Socket::~java_net_Socket() { close(); }

void java_net_Socket::setSoTimeout(jint millis) { timeoutMs_ = millis; }

void java_net_Socket::setTcpNoDelay(jboolean on) {
    if (fd_ == -1) return;
    int v = on ? 1 : 0;
    setsockopt((decltype(socket(0, 0, 0)))fd_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&v), sizeof(v));
}

jvm::Ref<java_io_InputStream> java_net_Socket::getInputStream() {
    if (in_ != nullptr) return in_;
    return jvm::Ref<java_io_InputStream>(new SocketInputStream(jvm::Ref<java_net_Socket>(this)));
}

jvm::Ref<java_io_OutputStream> java_net_Socket::getOutputStream() {
    if (out_ != nullptr) return out_;
    return jvm::Ref<java_io_OutputStream>(new SocketOutputStream(jvm::Ref<java_net_Socket>(this)));
}

void java_net_Socket::close() {
    if (closed_.exchange(true)) return;
    if (fd_ != RT4_INVALID && fd_ != -1) {
#if defined(_WIN32)
        shutdown((SOCKET)fd_, SD_BOTH);
#else
        shutdown((int)fd_, SHUT_RDWR);
#endif
        RT4_CLOSESOCKET((decltype(socket(0, 0, 0)))fd_);
    }
}

jint java_net_Socket::recvSome(jbyte* dst, jint len) {
    if (closed_) throw jvm::IOException("SocketException: Socket closed");
    if (timeoutMs_ > 0) {
#if defined(_WIN32)
        WSAPOLLFD p;
        p.fd = (SOCKET)fd_;
        p.events = POLLRDNORM;
        p.revents = 0;
        int r = WSAPoll(&p, 1, timeoutMs_);
#else
        struct pollfd p;
        p.fd = (int)fd_;
        p.events = POLLIN;
        p.revents = 0;
        int r = poll(&p, 1, timeoutMs_);
#endif
        if (r == 0) throw jvm::IOException("SocketTimeoutException: Read timed out");
        if (r < 0) throw jvm::IOException("SocketException");
    }
    int n = recv((decltype(socket(0, 0, 0)))fd_, reinterpret_cast<char*>(dst), len, 0);
    if (n < 0) throw jvm::IOException("SocketException: Connection reset");
    if (n == 0) return -1;
    return n;
}

void java_net_Socket::sendAll(const jbyte* src, jint len) {
    if (closed_) throw jvm::IOException("SocketException: Socket closed");
    while (len > 0) {
#if defined(_WIN32)
        int n = send((SOCKET)fd_, reinterpret_cast<const char*>(src), len, 0);
#else
        int n = (int)send((int)fd_, reinterpret_cast<const char*>(src), (size_t)len, MSG_NOSIGNAL);
#endif
        if (n <= 0) throw jvm::IOException("SocketException: Broken pipe");
        src += n;
        len -= n;
    }
}

jint java_net_Socket::available() {
    if (closed_) throw jvm::IOException("SocketException: Socket closed");
#if defined(_WIN32)
    u_long n = 0;
    if (ioctlsocket((SOCKET)fd_, FIONREAD, &n) != 0) throw jvm::IOException("SocketException");
#else
    int n = 0;
    if (ioctl((int)fd_, FIONREAD, &n) != 0) throw jvm::IOException("SocketException");
#endif
    return (jint)n;
}

} // namespace jext

namespace platform {

jvm::String reverseDns(jint ip) {
    ensureNet();
    struct sockaddr_in a;
    std::memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl((uint32_t)ip);
    char host[NI_MAXHOST];
    if (getnameinfo(reinterpret_cast<struct sockaddr*>(&a), sizeof(a), host, sizeof(host), nullptr, 0, 0) == 0) return host;
    uint32_t u = (uint32_t)ip;
    return std::to_string(u >> 24) + "." + std::to_string((u >> 16) & 255) + "." + std::to_string((u >> 8) & 255) + "." + std::to_string(u & 255);
}

void openBrowser(const jvm::String& url) {
#if defined(_WIN32)
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
    std::string cmd = "open '" + url + "' &";
    if (std::system(cmd.c_str()) != 0) {}
#else
    std::string cmd = "xdg-open '" + url + "' &";
    if (std::system(cmd.c_str()) != 0) {}
#endif
}

} // namespace platform
