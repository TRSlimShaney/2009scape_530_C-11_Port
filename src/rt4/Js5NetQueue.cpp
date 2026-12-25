#include "rt4/Js5NetQueue.h"

#include "rt4/Buffer.h"
#include "rt4/BufferedSocket.h"
#include "rt4/Js5NetRequest.h"
#include "rt4/Js5Request.h"
#include "rt4/MonotonicClock.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5NetQueue::Js5NetQueue() {
    pendingUrgentRequests = jvm::jnew<SecondaryLinkedList>();
    inFlightUrgentRequests = jvm::jnew<SecondaryLinkedList>();
    pendingPrefetchRequests = jvm::jnew<SecondaryLinkedList>();
    inFlightPrefetchRequests = jvm::jnew<SecondaryLinkedList>();
    outBuffer = jvm::jnew<Buffer>(4);
    inBuffer = jvm::jnew<Buffer>(8);
}

Js5NetQueue::~Js5NetQueue() {
}

bool Js5NetQueue::isPrefetchRequestQueueFull() {
    return getPrefetchRequestCount() >= 20;
}

bool Js5NetQueue::loop() {
    int elapsed = 0;
    if (socket != nullptr) {
        int64_t currentTime = MonotonicClock::currentTimeMillis();
        elapsed = (int)(currentTime - previousLoop);
        previousLoop = currentTime;
        if (elapsed > 200) {
            elapsed = 200;
        }
        latency += elapsed;
        if (latency > 30000) {
            try {
                socket->close();
            } catch (const jvm::Exception&) {
            }
            socket = nullptr;
        }
    }
    if (socket == nullptr) {
        return getUrgentRequestCount() == 0 && getPrefetchRequestCount() == 0;
    }
    try {
        socket->checkError();
        jvm::Ref<Js5NetRequest> request;
        for (request = jvm::jcast<Js5NetRequest>(pendingUrgentRequests->head()); request != nullptr; request = jvm::jcast<Js5NetRequest>(pendingUrgentRequests->next())) {
            outBuffer->offset = 0;
            outBuffer->p1(1);
            outBuffer->p3((int)request->secondaryKey);
            socket->write(outBuffer->data, 4);
            inFlightUrgentRequests->addTail(request);
        }
        for (request = jvm::jcast<Js5NetRequest>(pendingPrefetchRequests->head()); request != nullptr; request = jvm::jcast<Js5NetRequest>(pendingPrefetchRequests->next())) {
            outBuffer->offset = 0;
            outBuffer->p1(0);
            outBuffer->p3((int)request->secondaryKey);
            socket->write(outBuffer->data, 4);
            inFlightPrefetchRequests->addTail(request);
        }
        for (int iteration = 0; iteration < 100; iteration++) {
            elapsed = socket->available();
            if (elapsed < 0) {
                throw jvm::IOException();
            }
            if (elapsed == 0) {
                break;
            }
            latency = 0;
            int8_t headerBytesNeeded = (int8_t)0;
            if (current == nullptr) {
                headerBytesNeeded = (int8_t)8;
            } else if (current->blockPosition == 0) {
                headerBytesNeeded = (int8_t)1;
            }
            int dataLen = 0;
            int readLen = 0;
            int j = 0;
            if (headerBytesNeeded <= 0) {
                dataLen = current->buffer->data.length() - current->trailerLen;
                readLen = 512 - current->blockPosition;
                if (readLen > dataLen - current->buffer->offset) {
                    readLen = dataLen - current->buffer->offset;
                }
                if (readLen > elapsed) {
                    readLen = elapsed;
                }
                socket->read(current->buffer->offset, readLen, current->buffer->data);
                if (encryptionKey != 0) {
                    for (j = 0; j < readLen; j++) {
                        current->buffer->data[current->buffer->offset + j] = (int8_t)(current->buffer->data[current->buffer->offset + j] ^ encryptionKey);
                    }
                }
                current->blockPosition += readLen;
                current->buffer->offset += readLen;
                if (current->buffer->offset == dataLen) {
                    current->unlinkSecondary();
                    current->incomplete = false;
                    current = nullptr;
                } else if (current->blockPosition == 512) {
                    current->blockPosition = 0;
                }
            } else {
                dataLen = headerBytesNeeded - inBuffer->offset;
                if (elapsed < dataLen) {
                    dataLen = elapsed;
                }
                socket->read(inBuffer->offset, dataLen, inBuffer->data);
                if (encryptionKey != 0) {
                    for (readLen = 0; readLen < dataLen; readLen++) {
                        inBuffer->data[readLen + inBuffer->offset] ^= encryptionKey;
                    }
                }
                inBuffer->offset += dataLen;
                if (inBuffer->offset >= headerBytesNeeded) {
                    if (current == nullptr) {
                        inBuffer->offset = 0;
                        readLen = inBuffer->g1();
                        j = inBuffer->g2();
                        int headerByte = inBuffer->g1();
                        int compressedLen = inBuffer->g4();
                        int compressionType = headerByte & 0x7F;
                        bool isPrefetch = (headerByte & 0x80) != 0;
                        int64_t requestKey = (int64_t)((readLen << 16) + j);
                        jvm::Ref<Js5NetRequest> matched;
                        if (isPrefetch) {
                            for (matched = jvm::jcast<Js5NetRequest>(inFlightPrefetchRequests->head()); matched != nullptr && matched->secondaryKey != requestKey; matched = jvm::jcast<Js5NetRequest>(inFlightPrefetchRequests->next())) {
                            }
                        } else {
                            for (matched = jvm::jcast<Js5NetRequest>(inFlightUrgentRequests->head()); matched != nullptr && requestKey != matched->secondaryKey; matched = jvm::jcast<Js5NetRequest>(inFlightUrgentRequests->next())) {
                            }
                        }
                        if (matched == nullptr) {
                            throw jvm::IOException();
                        }
                        int headerLen = compressionType == 0 ? 5 : 9;
                        current = matched;
                        current->buffer = jvm::jnew<Buffer>(compressedLen + headerLen + current->trailerLen);
                        current->buffer->p1(compressionType);
                        current->buffer->p4(compressedLen);
                        current->blockPosition = 8;
                        inBuffer->offset = 0;
                    } else if (current->blockPosition != 0) {
                        throw jvm::IOException();
                    } else if (inBuffer->data[0] == -1) {
                        current->blockPosition = 1;
                        inBuffer->offset = 0;
                    } else {
                        current = nullptr;
                    }
                }
            }
        }
        return true;
    } catch (const jvm::IOException&) {
        try {
            socket->close();
        } catch (const jvm::Exception&) {
        }
        response = -2;
        errors++;
        socket = nullptr;
        return getUrgentRequestCount() == 0 && getPrefetchRequestCount() == 0;
    }
}

void Js5NetQueue::drop() {
    if (socket == nullptr) {
        return;
    }
    try {
        outBuffer->offset = 0;
        outBuffer->p1(7);
        outBuffer->p3(0);
        socket->write(outBuffer->data, 4);
    } catch (const jvm::IOException&) {
        try {
            socket->close();
        } catch (const jvm::Exception&) {
        }
        errors++;
        response = -2;
        socket = nullptr;
    }
}

int Js5NetQueue::getPrefetchRequestCount() {
    return [&]() -> int { int seq1 = pendingPrefetchRequests->size(); return seq1 + inFlightPrefetchRequests->size(); }();
}

void Js5NetQueue::writeLoggedIn(bool loggedIn) {
    if (socket == nullptr) {
        return;
    }
    try {
        outBuffer->offset = 0;
        outBuffer->p1(loggedIn ? 2 : 3);
        outBuffer->p3(0);
        socket->write(outBuffer->data, 4);
    } catch (const jvm::IOException&) {
        try {
            socket->close();
        } catch (const jvm::Exception&) {
        }
        errors++;
        response = -2;
        socket = nullptr;
    }
}

void Js5NetQueue::breakConnection() {
    if (socket != nullptr) {
        socket->breakConnection();
    }
}

void Js5NetQueue::start(bool loggedIn, jvm::Ref<BufferedSocket> socket) {
    if (this->socket != nullptr) {
        try {
            this->socket->close();
        } catch (const jvm::Exception&) {
        }
        this->socket = nullptr;
    }
    this->socket = socket;
    sendPing();
    writeLoggedIn(loggedIn);
    inBuffer->offset = 0;
    current = nullptr;
    while (true) {
        jvm::Ref<Js5NetRequest> pending = jvm::jcast<Js5NetRequest>(inFlightUrgentRequests->removeHead());
        if (pending == nullptr) {
            while (true) {
                pending = jvm::jcast<Js5NetRequest>(inFlightPrefetchRequests->removeHead());
                if (pending == nullptr) {
                    if (encryptionKey != 0) {
                        try {
                            outBuffer->offset = 0;
                            outBuffer->p1(4);
                            outBuffer->p1((int)encryptionKey);
                            outBuffer->p2(0);
                            this->socket->write(outBuffer->data, 4);
                        } catch (const jvm::IOException&) {
                            try {
                                this->socket->close();
                            } catch (const jvm::Exception&) {
                            }
                            response = -2;
                            errors++;
                            this->socket = nullptr;
                        }
                    }
                    latency = 0;
                    previousLoop = MonotonicClock::currentTimeMillis();
                    return;
                }
                pendingPrefetchRequests->addTail(pending);
            }
        }
        pendingUrgentRequests->addTail(pending);
    }
}

bool Js5NetQueue::isUrgentRequestQueueFull() {
    return getUrgentRequestCount() >= 20;
}

void Js5NetQueue::rekey() {
    try {
        socket->close();
    } catch (const jvm::Exception&) {
    }
    response = -1;
    encryptionKey = (int8_t)jvm::d2i((jvm::mathRandom() * 255.0 + 1.0));
    socket = nullptr;
    errors++;
}

int Js5NetQueue::getUrgentRequestCount() {
    return [&]() -> int { int seq1 = pendingUrgentRequests->size(); return seq1 + inFlightUrgentRequests->size(); }();
}

void Js5NetQueue::quit() {
    if (socket != nullptr) {
        socket->close();
    }
}

jvm::Ref<Js5NetRequest> Js5NetQueue::read(int archive, int8_t trailerLen, int group, bool urgent) {
    jvm::Ref<Js5NetRequest> request = jvm::jnew<Js5NetRequest>();
    int64_t requestKey = group + ((int64_t)archive << 16);
    request->urgent = urgent;
    request->secondaryKey = requestKey;
    request->trailerLen = trailerLen;
    if (urgent) {
        if (getUrgentRequestCount() >= 20) {
            throw jvm::RuntimeException();
        }
        pendingUrgentRequests->addTail(request);
    } else if (getPrefetchRequestCount() < 20) {
        pendingPrefetchRequests->addTail(request);
    } else {
        throw jvm::RuntimeException();
    }
    return request;
}

void Js5NetQueue::sendPing() {
    if (socket == nullptr) {
        return;
    }
    try {
        outBuffer->offset = 0;
        outBuffer->p1(6);
        outBuffer->p3(3);
        socket->write(outBuffer->data, 4);
    } catch (const jvm::IOException&) {
        try {
            socket->close();
        } catch (const jvm::Exception&) {
        }
        errors++;
        socket = nullptr;
        response = -2;
    }
}

} // namespace rt4
