#ifndef RT4_PLATFORM_NET_H
#define RT4_PLATFORM_NET_H

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace platform {

// A connection to another computer. Throws jvm::IOException when it fails.
class Socket {
public:
    virtual ~Socket() {}
    virtual int available() = 0;                      // the bytes that have come
    virtual int receive(int8_t* to, int length) = 0;  // waits for at least one, but not longer than 30 s; 0 at the end
    virtual void send(const int8_t* from, int length) = 0;
    virtual bool sendsAtOnce() const { return false; }  // or may have to wait for the other computer
};

// What the game wants from the internet. Tests have a stand-in.
class Network {
public:
    virtual ~Network() {}
    virtual void start(const std::function<void()>& job);  // on another thread, for the next two, which may take long
    virtual std::unique_ptr<Socket> connect(const std::string& host, int port);
    virtual std::string hostName(int address);  // or the address itself, if it has no name
    virtual void openBrowser(const std::string& url);  // on Windows only
};
extern Network* network;

} // namespace platform

#endif
