// rt4/BufferedSocket.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/BufferedSocket.h"

#include "rt4/BrokenInputStream.h"
#include "rt4/BrokenOutputStream.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SignLink.h"
#include "rt4/ThreadUtils.h"
#include "rt4/TracingException.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BufferedSocket --------------------------------------------------------

// client!ma.<init> (Ljava/net/Socket;Lsignlink!ll;)V
BufferedSocket::BufferedSocket(jvm::Ref<jext::java_net_Socket> socket, jvm::Ref<SignLink> signLink) {
    RT4_NOT_PORTED("BufferedSocket.<init>(Socket, SignLink)");
    /* Java:
    {
        this.signLink = signLink;
        this.socket = socket;
        this.socket.setSoTimeout(30000);
        this.socket.setTcpNoDelay(true);
        this.in = this.socket.getInputStream();
        this.out = this.socket.getOutputStream();
    }
    */
}

BufferedSocket::~BufferedSocket() {
}

// client!ma.run ()V
void BufferedSocket::run() {
    RT4_NOT_PORTED("BufferedSocket.run()");
    /* Java:
    {
        try {
            while (true) {
                int len;
                int off;
                ready:
                {
                    synchronized (this) {
                        close:
                        {
                            if (this.writePointer == this.readPointer) {
                                if (this.closed) {
                                    break close;
                                }
                                try {
                                    this.wait();
                                } catch (InterruptedException ex) {
                                }
                            }
                            off = this.readPointer;
                            if (this.readPointer > this.writePointer) {
                                len = 5000 - this.readPointer;
                            } else {
                                len = this.writePointer - this.readPointer;
                            }
                            break ready;
                        }
                    }
                    try {
                        if (this.in != null) {
                            this.in.close();
                        }
                        if (this.out != null) {
                            this.out.close();
                        }
                        if (this.socket != null) {
                            this.socket.close();
                        }
                    } catch (IOException ex) {
                    }
                    this.buffer = null;
                    break;
                }
                if (len > 0) {
                    try {
                        this.out.write(this.buffer, off, len);
                    } catch (IOException ex) {
                        this.error = true;
                    }
                    this.readPointer = (len + this.readPointer) % 5000;
                    try {
                        if (this.writePointer == this.readPointer) {
                            this.out.flush();
                        }
                    } catch (IOException ex) {
                        this.error = true;
                    }
                }
            }
        } catch (Exception ex) {
            TracingException.report(null, ex);
        }
    }
    */
}

// client!ma.a (III[B)V
void BufferedSocket::read(jint off, jint len, jvm::JArray<jbyte> b) {
    RT4_NOT_PORTED("BufferedSocket.read(int, int, byte[])");
    /* Java:
    {
        if (this.closed) {
            return;
        }
        while (len > 0) {
            int n = this.in.read(b, off, len);
            if (n <= 0) {
                throw new EOFException();
            }
            off += n;
            len -= n;
        }
    }
    */
}

// client!ma.a (I)I
jint BufferedSocket::read() {
    RT4_NOT_PORTED("BufferedSocket.read()");
    /* Java:
    {
        return this.closed ? 0 : this.in.read();
    }
    */
}

// client!ma.a (ZI[BI)V
void BufferedSocket::write(jvm::JArray<jbyte> src, jint len) {
    RT4_NOT_PORTED("BufferedSocket.write(byte[], int)");
    /* Java:
    {
        if (this.closed) {
            return;
        }
        if (this.error) {
            this.error = false;
            throw new IOException();
        }
        if (this.buffer == null) {
            this.buffer = new byte[5000];
        }
        synchronized (this) {
            for (int i = 0; i < len; i++) {
                this.buffer[this.writePointer] = src[i];
                this.writePointer = (this.writePointer + 1) % 5000;
                if (this.writePointer == (this.readPointer + 4900) % 5000) {
                    throw new IOException();
                }
            }
            if (this.thread == null) {
                this.thread = this.signLink.startThread(3, this);
            }
            this.notifyAll();
        }
    }
    */
}

// client!ma.finalize ()V
void BufferedSocket::finalize() {
    this->close();
}

// client!ma.c (I)I
jint BufferedSocket::available() {
    RT4_NOT_PORTED("BufferedSocket.available()");
    /* Java:
    {
        return this.closed ? 0 : this.in.available();
    }
    */
}

// client!ma.d (I)V
void BufferedSocket::checkError() {
    if (!this->closed && this->error) {
        this->error = false;
        throw jvm::IOException();
    }
}

// client!ma.a (Z)V
void BufferedSocket::breakConnection() {
    if (!this->closed) {
        this->in = jvm::jnew<BrokenInputStream>();
        this->out = jvm::jnew<BrokenOutputStream>();
    }
}

// client!ma.e (I)V
void BufferedSocket::close() {
    RT4_NOT_PORTED("BufferedSocket.close()");
    /* Java:
    {
        if (this.closed) {
            return;
        }
        synchronized (this) {
            this.closed = true;
            this.notifyAll();
        }
        if (this.thread != null) {
            while (this.thread.status == 0) {
                ThreadUtils.sleep(1L);
            }
            if (this.thread.status == 1) {
                try {
                    ((Thread) this.thread.result).join();
                } catch (InterruptedException ex) {
                }
            }
        }
        this.thread = null;
    }
    */
}


} // namespace rt4
