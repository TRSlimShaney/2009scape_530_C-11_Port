#include "cache/Js5NetQueue.h"

#include <algorithm>
#include <cstdint>

#include "core/Errors.h"
#include "cache/Js5NetRequest.h"
#include "core/Buffer.h"
#include "core/MonotonicClock.h"
#include "core/Object.h"
#include "core/Random.h"
#include "net/Connection.h"

namespace rt4 {

namespace {
const int HEADER = 8;
const int MAX_SILENCE = 30000;
}

Js5NetQueue::Js5NetQueue() : header_(makeOwned<Buffer>(HEADER)) {
}

Js5NetQueue::~Js5NetQueue() = default;

void Js5NetQueue::close() {
    if (connection_ == nullptr) return;
    try {
        connection_->close();
    } catch (const Error&) {
    }
    connection_ = nullptr;
}

void Js5NetQueue::fail() {
    close();
    response = NO_CONNECTION;
    errors++;
}

void Js5NetQueue::quit() {
    if (connection_ != nullptr) connection_->close();
}

void Js5NetQueue::breakConnection() {
    if (connection_ != nullptr) connection_->breakOff();
}

// Every message to the server is its number and three bytes.
void Js5NetQueue::write(Message message, int value) {
    Buffer buffer(4);
    buffer.p1(message);
    buffer.p3(value);
    connection_->write(buffer.data.data(), 4);
}

void Js5NetQueue::send(Message message, int value) {
    if (connection_ == nullptr) return;
    try {
        write(message, value);
    } catch (const IoError&) {
        fail();
    }
}

void Js5NetQueue::writeLoggedIn(bool loggedIn) {
    send(loggedIn ? LOGGED_IN : LOGGED_OUT, 0);
}

void Js5NetQueue::drop() {
    send(DROP, 0);
}

void Js5NetQueue::rekey() {
    close();
    response = BAD_DATA;
    encryptionKey_ = (int)(randomDouble() * 255.0 + 1.0);
    errors++;
}

void Js5NetQueue::start(bool loggedIn, Owned<Connection> connection) {
    close();
    connection_ = std::move(connection);
    send(GREETING, 3);
    writeLoggedIn(loggedIn);
    header_->offset = 0;
    current_ = nullptr;
    for (Requests* requests : {&urgent_, &prefetch_}) {
        requests->pending.insert(requests->pending.end(), requests->inFlight.begin(), requests->inFlight.end());
        requests->inFlight.clear();
    }
    if (encryptionKey_ != 0) send(KEY, encryptionKey_ << 16);
    silence_ = 0;
    previousLoop_ = MonotonicClock::currentTimeMillis();
}

Ref<Js5NetRequest> Js5NetQueue::read(int archive, int trailerLength, int group, bool urgent) {
    Requests& requests = urgent ? urgent_ : prefetch_;
    if (requests.count() >= MAX_REQUESTS) throw Error();
    Ref<Js5NetRequest> request = makeRef<Js5NetRequest>(archive, group, trailerLength, urgent);
    requests.pending.push_back(request);
    return request;
}

bool Js5NetQueue::loop() {
    if (connection_ != nullptr) {
        const int64_t now = MonotonicClock::currentTimeMillis();
        // a longer pause is the client's own, not the server's
        silence_ += (int)std::min<int64_t>(now - previousLoop_, 200);
        previousLoop_ = now;
        if (silence_ > MAX_SILENCE) close();
    }
    if (connection_ == nullptr) return isIdle();
    try {
        connection_->check();
        sendPending(urgent_, URGENT);
        sendPending(prefetch_, PREFETCH);
        for (int i = 0; i < 100; i++) {
            const int available = connection_->available();
            if (available < 0) throw IoError();
            if (available == 0) break;
            silence_ = 0;
            if (current_ == nullptr || current_->blockPosition == 0) {
                readHeader(available);
            } else {
                readBody(available);
            }
        }
        return true;
    } catch (const IoError&) {
        fail();
        return isIdle();
    }
}

void Js5NetQueue::sendPending(Requests& requests, Message message) {
    while (!requests.pending.empty()) {
        const Ref<Js5NetRequest> request = requests.pending.front();
        write(message, request->key);
        requests.pending.pop_front();
        requests.inFlight.push_back(request);
    }
}

void Js5NetQueue::read(int8_t* to, int length) {
    connection_->read(to, length);
    for (int i = 0; i < length; i++) to[i] = (int8_t)(to[i] ^ encryptionKey_);
}

// Before an answer comes a header that says which one it is, and before each further block of it a
// byte that is always the same.
void Js5NetQueue::readHeader(int available) {
    const int wanted = current_ == nullptr ? HEADER : 1;
    const int length = std::min(available, wanted - header_->offset);
    read(header_->data.data() + header_->offset, length);
    header_->offset += length;
    if (header_->offset < wanted) return;
    if (current_ != nullptr) {
        if (header_->data[0] == -1) {
            current_->blockPosition = 1;
            header_->offset = 0;
        } else {
            current_ = nullptr;  // the server has broken off: the byte begins another answer's header
        }
        return;
    }
    header_->offset = 0;
    const int key = header_->g3();
    const int flags = header_->g1();
    const int dataLength = header_->g4();
    header_->offset = 0;
    const int compression = flags & 0x7F;
    for (const Ref<Js5NetRequest>& request : ((flags & 0x80) != 0 ? prefetch_ : urgent_).inFlight) {
        if (request->key != key) continue;
        current_ = request;
        // the answer is stored with its own start: how it is packed and its length
        const int start = compression == 0 ? 5 : 9;
        current_->buffer = makeOwned<Buffer>(dataLength + start + current_->trailerLength);
        current_->buffer->p1(compression);
        current_->buffer->p4(dataLength);
        current_->blockPosition = HEADER;
        return;
    }
    throw IoError();
}

void Js5NetQueue::readBody(int available) {
    Buffer& buffer = *current_->buffer;
    const int end = buffer.data.length() - current_->trailerLength;
    const int length = std::min(std::min(BLOCK - current_->blockPosition, end - buffer.offset), available);
    read(buffer.data.data() + buffer.offset, length);
    current_->blockPosition += length;
    buffer.offset += length;
    if (buffer.offset == end) {
        std::deque<Ref<Js5NetRequest>>& inFlight = (current_->urgent ? urgent_ : prefetch_).inFlight;
        inFlight.erase(std::find(inFlight.begin(), inFlight.end(), current_));
        current_->incomplete = false;
        current_ = nullptr;
    } else if (current_->blockPosition == BLOCK) {
        current_->blockPosition = 0;
    }
}

} // namespace rt4
