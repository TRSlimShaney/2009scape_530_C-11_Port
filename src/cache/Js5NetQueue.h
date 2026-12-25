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
    Ref<BufferedSocket> socket;
    int latency{};
    Ref<Js5NetRequest> current;
    Ref<SecondaryLinkedList> pendingUrgentRequests;
    Ref<SecondaryLinkedList> inFlightUrgentRequests;
    Ref<SecondaryLinkedList> pendingPrefetchRequests;
    Ref<SecondaryLinkedList> inFlightPrefetchRequests;
    Ref<Buffer> outBuffer;
    int8_t encryptionKey = (int8_t)0;
    std::atomic<int> errors{0};
    std::atomic<int> response{0};
    Ref<Buffer> inBuffer;

    Js5NetQueue();
    virtual ~Js5NetQueue();

    bool isPrefetchRequestQueueFull();
    bool loop();
    void drop();
    int getPrefetchRequestCount();
    void writeLoggedIn(bool loggedIn);
    void breakConnection();
    void start(bool loggedIn, Ref<BufferedSocket> socket);
    bool isUrgentRequestQueueFull();
    void rekey();
    int getUrgentRequestCount();
    void quit();
    Ref<Js5NetRequest> read(int archive, int8_t trailerLen, int group, bool urgent);
    void sendPing();
};

} // namespace rt4

#endif
