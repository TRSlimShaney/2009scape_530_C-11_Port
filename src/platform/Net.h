// java.net.Socket (TCP, blocking, with SO_TIMEOUT) on BSD sockets / Winsock, plus the other
// network-ish services SignLink offers: reverse DNS and opening a URL in the browser.
#ifndef RT4_PLATFORM_NET_H
#define RT4_PLATFORM_NET_H

#include <atomic>
#include "jvm/jvm.h"
#include "jvm/jdk.h"

namespace jext {

class java_net_Socket : public virtual jvm::JObject {
public:
    // new Socket(InetAddress.getByName(host), port): resolves and connects, or throws IOException.
    static jvm::Ref<java_net_Socket> connect(const jvm::String& host, int port);
    // A socket that is not connected anywhere and reads and writes the given streams. Java code can
    // subclass Socket to do this; the oracle tests use it to feed the client a server's packets.
    static jvm::Ref<java_net_Socket> fromStreams(jvm::Ref<java_io_InputStream> in, jvm::Ref<java_io_OutputStream> out);
    virtual ~java_net_Socket();

    void setSoTimeout(int millis);
    void setTcpNoDelay(bool on);
    jvm::Ref<java_io_InputStream> getInputStream();
    jvm::Ref<java_io_OutputStream> getOutputStream();
    void close();

    // used by the streams
    int recvSome(int8_t* dst, int len);   // bytes read, -1 at end of stream; throws IOException
    void sendAll(const int8_t* src, int len);
    int available();

private:
    java_net_Socket() : fd_(-1), timeoutMs_(0), closed_(false) {}
    intptr_t fd_;
    int timeoutMs_;
    std::atomic<bool> closed_;
    jvm::Ref<java_io_InputStream> in_;     // fromStreams only
    jvm::Ref<java_io_OutputStream> out_;
};

} // namespace jext

namespace platform {

// InetAddress.getByName(ip as an int).getHostName(): the host name, or the dotted address.
jvm::String reverseDns(int ip);

// Opens a URL in the system browser (SignLink request 16).
void openBrowser(const jvm::String& url);

} // namespace platform

#endif
