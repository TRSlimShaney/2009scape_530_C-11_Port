#include "Inflater.h"

#include <cstring>
#include "zlib.h"

namespace jvm {

namespace {
z_stream* zs(void* p) { return static_cast<z_stream*>(p); }
}

Inflater::Inflater(bool nowrap) : strm_(0), inOff_(0), inLen_(0), finished_(false) {
    z_stream* s = new z_stream;
    std::memset(s, 0, sizeof(*s));
    // the JDK uses windowBits -MAX_WBITS for nowrap (raw deflate), MAX_WBITS otherwise (zlib header)
    if (inflateInit2(s, nowrap ? -MAX_WBITS : MAX_WBITS) != Z_OK) {
        delete s;
        throw OutOfMemoryError("inflateInit2");
    }
    strm_ = s;
}

Inflater::~Inflater() { end(); }

void Inflater::setInput(const JArray<jbyte>& b, jint off, jint len) {
    if (!b) throw NullPointerException();
    if (off < 0 || len < 0 || off > b.length() - len) throw ArrayIndexOutOfBoundsException("setInput");
    in_ = b;
    inOff_ = off;
    inLen_ = len;
}

jint Inflater::inflate(const JArray<jbyte>& b, jint off, jint len) {
    if (!b) throw NullPointerException();
    if (off < 0 || len < 0 || off > b.length() - len) throw ArrayIndexOutOfBoundsException("inflate");
    if (!strm_) throw NullPointerException("Inflater has been closed");
    z_stream* s = zs(strm_);
    // zlib rejects a null next_out (Z_STREAM_ERROR) even when avail_out is 0; a zero-length JArray
    // has no storage, so point at a dummy byte. Then zlib answers Z_BUF_ERROR -> 0, as the JDK does.
    static Bytef dummy;
    s->next_in = inLen_ > 0 ? reinterpret_cast<Bytef*>(in_.data() + inOff_) : &dummy;
    s->avail_in = (uInt)(inLen_ > 0 ? inLen_ : 0);
    s->next_out = len > 0 ? reinterpret_cast<Bytef*>(b.data() + off) : &dummy;
    s->avail_out = (uInt)len;
    int ret = ::inflate(s, Z_PARTIAL_FLUSH);
    jint consumed = (jint)(inLen_ - (jint)s->avail_in);
    jint produced = (jint)(len - (jint)s->avail_out);
    inOff_ += consumed;
    inLen_ -= consumed;
    switch (ret) {
        case Z_STREAM_END:
            finished_ = true;
            return produced;
        case Z_OK:
        case Z_BUF_ERROR:
            return produced;
        case Z_NEED_DICT:
            return 0;
        case Z_DATA_ERROR:
            throw DataFormatException(s->msg ? s->msg : "invalid data");
        case Z_MEM_ERROR:
            throw OutOfMemoryError("inflate");
        default:
            throw InternalError("inflate");
    }
}

void Inflater::reset() {
    if (!strm_) throw NullPointerException("Inflater has been closed");
    inflateReset(zs(strm_));
    in_ = JArray<jbyte>();
    inOff_ = inLen_ = 0;
    finished_ = false;
}

void Inflater::end() {
    if (strm_) {
        inflateEnd(zs(strm_));
        delete zs(strm_);
        strm_ = 0;
    }
    in_ = JArray<jbyte>();
}

} // namespace jvm
