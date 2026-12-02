// rt4/Js5NetQueue.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Js5NetQueue -----------------------------------------------------------

Js5NetQueue::Js5NetQueue() {
    this->pendingUrgentRequests = jvm::jnew<SecondaryLinkedList>();  // field initializer
    this->inFlightUrgentRequests = jvm::jnew<SecondaryLinkedList>();  // field initializer
    this->pendingPrefetchRequests = jvm::jnew<SecondaryLinkedList>();  // field initializer
    this->inFlightPrefetchRequests = jvm::jnew<SecondaryLinkedList>();  // field initializer
    this->outBuffer = jvm::jnew<Buffer>(4);  // field initializer
    this->inBuffer = jvm::jnew<Buffer>(8);  // field initializer
}

Js5NetQueue::~Js5NetQueue() {
}

// client!jb.a (I)Z
jboolean Js5NetQueue::isPrefetchRequestQueueFull() {
    return this->getPrefetchRequestCount() >= 20;
}

// client!jb.b (B)Z
jboolean Js5NetQueue::loop() {
    jint elapsed = 0;
    if (this->socket != nullptr) {
        jlong currentTime = MonotonicClock::currentTimeMillis();
        elapsed = (jint)(currentTime - this->previousLoop);
        this->previousLoop = currentTime;
        if (elapsed > 200) {
            elapsed = 200;
        }
        this->latency += elapsed;
        if (this->latency > 30000) {
            try {
                this->socket->close();
            } catch (const jvm::Exception&) {
            }
            this->socket = nullptr;
        }
    }
    if (this->socket == nullptr) {
        return this->getUrgentRequestCount() == 0 && this->getPrefetchRequestCount() == 0;
    }
    try {
        this->socket->checkError();
        jvm::Ref<Js5NetRequest> request;
        for (request = jvm::jcast<Js5NetRequest>(this->pendingUrgentRequests->head()); request != nullptr; request = jvm::jcast<Js5NetRequest>(this->pendingUrgentRequests->next())) {
            this->outBuffer->offset = 0;
            this->outBuffer->p1(1);
            this->outBuffer->p3((jint)request->secondaryKey);
            this->socket->write(this->outBuffer->data, 4);
            this->inFlightUrgentRequests->addTail(request);
        }
        for (request = jvm::jcast<Js5NetRequest>(this->pendingPrefetchRequests->head()); request != nullptr; request = jvm::jcast<Js5NetRequest>(this->pendingPrefetchRequests->next())) {
            this->outBuffer->offset = 0;
            this->outBuffer->p1(0);
            this->outBuffer->p3((jint)request->secondaryKey);
            this->socket->write(this->outBuffer->data, 4);
            this->inFlightPrefetchRequests->addTail(request);
        }
        for (jint iteration = 0; iteration < 100; iteration++) {
            elapsed = this->socket->available();
            if (elapsed < 0) {
                throw jvm::IOException();
            }
            if (elapsed == 0) {
                break;
            }
            this->latency = 0;
            jbyte headerBytesNeeded = (jbyte)0;
            if (this->current == nullptr) {
                headerBytesNeeded = (jbyte)8;
            } else if (this->current->blockPosition == 0) {
                headerBytesNeeded = (jbyte)1;
            }
            jint dataLen = 0;
            jint readLen = 0;
            jint j = 0;
            if (headerBytesNeeded <= 0) {
                dataLen = this->current->buffer->data.length() - this->current->trailerLen;
                readLen = 512 - this->current->blockPosition;
                if (readLen > dataLen - this->current->buffer->offset) {
                    readLen = dataLen - this->current->buffer->offset;
                }
                if (readLen > elapsed) {
                    readLen = elapsed;
                }
                this->socket->read(this->current->buffer->offset, readLen, this->current->buffer->data);
                if (this->encryptionKey != 0) {
                    for (j = 0; j < readLen; j++) {
                        this->current->buffer->data[this->current->buffer->offset + j] = (jbyte)(this->current->buffer->data[this->current->buffer->offset + j] ^ this->encryptionKey);
                    }
                }
                this->current->blockPosition += readLen;
                this->current->buffer->offset += readLen;
                if (this->current->buffer->offset == dataLen) {
                    this->current->unlinkSecondary();
                    this->current->incomplete = false;
                    this->current = nullptr;
                } else if (this->current->blockPosition == 512) {
                    this->current->blockPosition = 0;
                }
            } else {
                dataLen = headerBytesNeeded - this->inBuffer->offset;
                if (elapsed < dataLen) {
                    dataLen = elapsed;
                }
                this->socket->read(this->inBuffer->offset, dataLen, this->inBuffer->data);
                if (this->encryptionKey != 0) {
                    for (readLen = 0; readLen < dataLen; readLen++) {
                        this->inBuffer->data[readLen + this->inBuffer->offset] ^= this->encryptionKey;
                    }
                }
                this->inBuffer->offset += dataLen;
                if (this->inBuffer->offset >= headerBytesNeeded) {
                    if (this->current == nullptr) {
                        this->inBuffer->offset = 0;
                        readLen = this->inBuffer->g1();
                        j = this->inBuffer->g2();
                        jint headerByte = this->inBuffer->g1();
                        jint compressedLen = this->inBuffer->g4();
                        jint compressionType = headerByte & 0x7F;
                        jboolean isPrefetch = (headerByte & 0x80) != 0;
                        jlong requestKey = (jlong)((readLen << 16) + j);
                        jvm::Ref<Js5NetRequest> matched;
                        if (isPrefetch) {
                            for (matched = jvm::jcast<Js5NetRequest>(this->inFlightPrefetchRequests->head()); matched != nullptr && matched->secondaryKey != requestKey; matched = jvm::jcast<Js5NetRequest>(this->inFlightPrefetchRequests->next())) {
                            }
                        } else {
                            for (matched = jvm::jcast<Js5NetRequest>(this->inFlightUrgentRequests->head()); matched != nullptr && requestKey != matched->secondaryKey; matched = jvm::jcast<Js5NetRequest>(this->inFlightUrgentRequests->next())) {
                            }
                        }
                        if (matched == nullptr) {
                            throw jvm::IOException();
                        }
                        jint headerLen = compressionType == 0 ? 5 : 9;
                        this->current = matched;
                        this->current->buffer = jvm::jnew<Buffer>(compressedLen + headerLen + this->current->trailerLen);
                        this->current->buffer->p1(compressionType);
                        this->current->buffer->p4(compressedLen);
                        this->current->blockPosition = 8;
                        this->inBuffer->offset = 0;
                    } else if (this->current->blockPosition != 0) {
                        throw jvm::IOException();
                    } else if (this->inBuffer->data[0] == -1) {
                        this->current->blockPosition = 1;
                        this->inBuffer->offset = 0;
                    } else {
                        this->current = nullptr;
                    }
                }
            }
        }
        return true;
    } catch (const jvm::IOException&) {
        try {
            this->socket->close();
        } catch (const jvm::Exception&) {
        }
        this->response = -2;
        this->errors++;
        this->socket = nullptr;
        return this->getUrgentRequestCount() == 0 && this->getPrefetchRequestCount() == 0;
    }
}

// client!jb.a (Z)V
void Js5NetQueue::drop() {
    if (this->socket == nullptr) {
        return;
    }
    try {
        this->outBuffer->offset = 0;
        this->outBuffer->p1(7);
        this->outBuffer->p3(0);
        this->socket->write(this->outBuffer->data, 4);
    } catch (const jvm::IOException&) {
        try {
            this->socket->close();
        } catch (const jvm::Exception&) {
        }
        this->errors++;
        this->response = -2;
        this->socket = nullptr;
    }
}

// client!jb.b (I)I
jint Js5NetQueue::getPrefetchRequestCount() {
    return [&]() -> jint { jint seq1 = this->pendingPrefetchRequests->size(); return seq1 + this->inFlightPrefetchRequests->size(); }();
}

// client!jb.a (ZZ)V
void Js5NetQueue::writeLoggedIn(jboolean loggedIn) {
    if (this->socket == nullptr) {
        return;
    }
    try {
        this->outBuffer->offset = 0;
        this->outBuffer->p1(loggedIn ? 2 : 3);
        this->outBuffer->p3(0);
        this->socket->write(this->outBuffer->data, 4);
    } catch (const jvm::IOException&) {
        try {
            this->socket->close();
        } catch (const jvm::Exception&) {
        }
        this->errors++;
        this->response = -2;
        this->socket = nullptr;
    }
}

// client!jb.c (I)V
void Js5NetQueue::breakConnection() {
    if (this->socket != nullptr) {
        this->socket->breakConnection();
    }
}

// client!jb.a (ZLclient!ma;I)V
void Js5NetQueue::start(jboolean loggedIn, jvm::Ref<BufferedSocket> socket) {
    if (this->socket != nullptr) {
        try {
            this->socket->close();
        } catch (const jvm::Exception&) {
        }
        this->socket = nullptr;
    }
    this->socket = socket;
    this->sendPing();
    this->writeLoggedIn(loggedIn);
    this->inBuffer->offset = 0;
    this->current = nullptr;
    while (true) {
        jvm::Ref<Js5NetRequest> pending = jvm::jcast<Js5NetRequest>(this->inFlightUrgentRequests->removeHead());
        if (pending == nullptr) {
            while (true) {
                pending = jvm::jcast<Js5NetRequest>(this->inFlightPrefetchRequests->removeHead());
                if (pending == nullptr) {
                    if (this->encryptionKey != 0) {
                        try {
                            this->outBuffer->offset = 0;
                            this->outBuffer->p1(4);
                            this->outBuffer->p1((jint)this->encryptionKey);
                            this->outBuffer->p2(0);
                            this->socket->write(this->outBuffer->data, 4);
                        } catch (const jvm::IOException&) {
                            try {
                                this->socket->close();
                            } catch (const jvm::Exception&) {
                            }
                            this->response = -2;
                            this->errors++;
                            this->socket = nullptr;
                        }
                    }
                    this->latency = 0;
                    this->previousLoop = MonotonicClock::currentTimeMillis();
                    return;
                }
                this->pendingPrefetchRequests->addTail(pending);
            }
        }
        this->pendingUrgentRequests->addTail(pending);
    }
}

// client!jb.c (B)Z
jboolean Js5NetQueue::isUrgentRequestQueueFull() {
    return this->getUrgentRequestCount() >= 20;
}

// client!jb.d (B)V
void Js5NetQueue::rekey() {
    try {
        this->socket->close();
    } catch (const jvm::Exception&) {
    }
    this->response = -1;
    this->encryptionKey = (jbyte)jvm::d2i((jvm::mathRandom() * 255.0 + 1.0));
    this->socket = nullptr;
    this->errors++;
}

// client!jb.d (I)I
jint Js5NetQueue::getUrgentRequestCount() {
    return [&]() -> jint { jint seq1 = this->pendingUrgentRequests->size(); return seq1 + this->inFlightUrgentRequests->size(); }();
}

// client!jb.b (Z)V
void Js5NetQueue::quit() {
    if (this->socket != nullptr) {
        this->socket->close();
    }
}

// client!jb.a (IIBIZ)Lclient!pm;
jvm::Ref<Js5NetRequest> Js5NetQueue::read(jint archive, jbyte trailerLen, jint group, jboolean urgent) {
    jvm::Ref<Js5NetRequest> request = jvm::jnew<Js5NetRequest>();
    jlong requestKey = group + ((jlong)archive << 16);
    request->urgent = urgent;
    request->secondaryKey = requestKey;
    request->trailerLen = trailerLen;
    if (urgent) {
        if (this->getUrgentRequestCount() >= 20) {
            throw jvm::RuntimeException();
        }
        this->pendingUrgentRequests->addTail(request);
    } else if (this->getPrefetchRequestCount() < 20) {
        this->pendingPrefetchRequests->addTail(request);
    } else {
        throw jvm::RuntimeException();
    }
    return request;
}

// client!jb.e (B)V
void Js5NetQueue::sendPing() {
    if (this->socket == nullptr) {
        return;
    }
    try {
        this->outBuffer->offset = 0;
        this->outBuffer->p1(6);
        this->outBuffer->p3(3);
        this->socket->write(this->outBuffer->data, 4);
    } catch (const jvm::IOException&) {
        try {
            this->socket->close();
        } catch (const jvm::Exception&) {
        }
        this->errors++;
        this->socket = nullptr;
        this->response = -2;
    }
}


} // namespace rt4
