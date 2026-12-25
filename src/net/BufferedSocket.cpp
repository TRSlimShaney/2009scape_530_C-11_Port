#include "net/BufferedSocket.h"

#include "core/ThreadUtils.h"
#include "core/TracingException.h"
#include "net/BrokenInputStream.h"
#include "net/BrokenOutputStream.h"
#include "net/PrivilegedRequest.h"
#include "net/SignLink.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

BufferedSocket::BufferedSocket(Ref<jext::java_net_Socket> socket, Ref<SignLink> signLink) {
    this->signLink = signLink;
    this->socket = socket;
    this->socket->setSoTimeout(30000);
    this->socket->setTcpNoDelay(true);
    in = this->socket->getInputStream();
    out = this->socket->getOutputStream();
}

BufferedSocket::~BufferedSocket() {
    BufferedSocket::finalize();   // Java ran finalize() when the object became unreachable
}

void BufferedSocket::run() {
    try {
        while (true) {
            int len = 0;
            int off = 0;
            {
                {
                    JSYNCHRONIZED(javaMonitor());
                    {
                        if (writePointer == readPointer) {
                            if (closed) {
                                goto close_break2;
                            }
                            try {
                                javaMonitor().wait();
                            } catch (const jvm::InterruptedException&) {
                            }
                        }
                        off = readPointer;
                        if (readPointer > writePointer) {
                            len = 5000 - readPointer;
                        } else {
                            len = writePointer - readPointer;
                        }
                        goto ready_break1;
                    }
                    close_break2:;
                }
                try {
                    if (in != nullptr) {
                        in->close();
                    }
                    if (out != nullptr) {
                        out->close();
                    }
                    if (socket != nullptr) {
                        socket->close();
                    }
                } catch (const jvm::IOException&) {
                }
                buffer = nullptr;
                break;
            }
            ready_break1:;
            if (len > 0) {
                try {
                    out->write(buffer, off, len);
                } catch (const jvm::IOException&) {
                    error = true;
                }
                readPointer = (len + readPointer) % 5000;
                try {
                    if (writePointer == readPointer) {
                        out->flush();
                    }
                } catch (const jvm::IOException&) {
                    error = true;
                }
            }
        }
    } catch (const jvm::Exception& ex) {
        TracingException::report(nullptr, ex);
    }
}

void BufferedSocket::read(int off, int len, Array<int8_t> b) {
    if (closed) {
        return;
    }
    while (len > 0) {
        int n = in->read(b, off, len);
        if (n <= 0) {
            throw jvm::EOFException();
        }
        off += n;
        len -= n;
    }
}

int BufferedSocket::read() {
    return closed ? 0 : in->read();
}

void BufferedSocket::write(Array<int8_t> src, int len) {
    if (closed) {
        return;
    }
    if (error) {
        error = false;
        throw jvm::IOException();
    }
    if (buffer == nullptr) {
        buffer = Array<int8_t>(5000);
    }
    {
        JSYNCHRONIZED(javaMonitor());
        for (int i = 0; i < len; i++) {
            buffer[writePointer] = src[i];
            writePointer = (writePointer + 1) % 5000;
            if (writePointer == (readPointer + 4900) % 5000) {
                throw jvm::IOException();
            }
        }
        if (thread == nullptr) {
            thread = signLink->startThread(3, Ref<jext::java_lang_Runnable>(this));
        }
        javaMonitor().notifyAll();
    }
}

void BufferedSocket::finalize() {
    close();
}

int BufferedSocket::available() {
    return closed ? 0 : in->available();
}

void BufferedSocket::checkError() {
    if (!closed && error) {
        error = false;
        throw jvm::IOException();
    }
}

void BufferedSocket::breakConnection() {
    if (!closed) {
        in = makeRef<BrokenInputStream>();
        out = makeRef<BrokenOutputStream>();
    }
}

void BufferedSocket::close() {
    if (closed) {
        return;
    }
    {
        JSYNCHRONIZED(javaMonitor());
        closed = true;
        javaMonitor().notifyAll();
    }
    if (thread != nullptr) {
        while (thread->status == 0) {
            ThreadUtils::sleep(INT64_C(1));
        }
        if (thread->status == 1) {
            try {
                (castRef<jext::java_lang_Thread>(thread->result))->join();
            } catch (const jvm::InterruptedException&) {
            }
        }
    }
    thread = nullptr;
}

} // namespace rt4
