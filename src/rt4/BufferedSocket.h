#ifndef RT4_BUFFEREDSOCKET_H
#define RT4_BUFFEREDSOCKET_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class PrivilegedRequest;
class SignLink;

class BufferedSocket : public jext::java_lang_Runnable {
public:
    jvm::JArray<int8_t> buffer;
    jvm::Ref<PrivilegedRequest> thread;
    int readPointer = 0;
    int writePointer = 0;
    bool closed = false;
    bool error = false;
    jvm::Ref<SignLink> signLink;
    jvm::Ref<jext::java_net_Socket> socket;
    jvm::Ref<jext::java_io_InputStream> in;
    jvm::Ref<jext::java_io_OutputStream> out;

    BufferedSocket(jvm::Ref<jext::java_net_Socket> socket, jvm::Ref<SignLink> signLink);
    virtual ~BufferedSocket();

    void run();
    void read(int off, int len, jvm::JArray<int8_t> b);
    int read();
    void write(jvm::JArray<int8_t> src, int len);
    void finalize();
    int available();
    void checkError();
    void breakConnection();
    void close();
};

} // namespace rt4

#endif
