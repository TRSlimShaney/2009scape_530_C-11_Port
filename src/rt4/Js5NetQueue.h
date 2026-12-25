#ifndef RT4_JS5NETQUEUE_H
#define RT4_JS5NETQUEUE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class BufferedSocket;
class Js5NetRequest;
class SecondaryLinkedList;

class Js5NetQueue : public jvm::JObject {
public:
    int64_t previousLoop{};
    jvm::Ref<BufferedSocket> socket;
    int latency{};
    jvm::Ref<Js5NetRequest> current;
    jvm::Ref<SecondaryLinkedList> pendingUrgentRequests;
    jvm::Ref<SecondaryLinkedList> inFlightUrgentRequests;
    jvm::Ref<SecondaryLinkedList> pendingPrefetchRequests;
    jvm::Ref<SecondaryLinkedList> inFlightPrefetchRequests;
    jvm::Ref<Buffer> outBuffer;
    int8_t encryptionKey = (int8_t)0;
    std::atomic<int> errors{0};
    std::atomic<int> response{0};
    jvm::Ref<Buffer> inBuffer;

    Js5NetQueue();
    virtual ~Js5NetQueue();

    bool isPrefetchRequestQueueFull();
    bool loop();
    void drop();
    int getPrefetchRequestCount();
    void writeLoggedIn(bool loggedIn);
    void breakConnection();
    void start(bool loggedIn, jvm::Ref<BufferedSocket> socket);
    bool isUrgentRequestQueueFull();
    void rekey();
    int getUrgentRequestCount();
    void quit();
    jvm::Ref<Js5NetRequest> read(int archive, int8_t trailerLen, int group, bool urgent);
    void sendPing();
};

} // namespace rt4

#endif
