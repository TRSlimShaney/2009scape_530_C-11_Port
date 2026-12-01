// java.util.zip.Inflater on zlib, as far as GzipDecompressor uses it.
#ifndef RT4_JVM_INFLATER_H
#define RT4_JVM_INFLATER_H

#include "JArray.h"
#include "JObject.h"
#include "jtypes.h"

namespace jvm {

class Inflater : public JObject {
public:
    explicit Inflater(bool nowrap = false);
    ~Inflater();

    // Like the JDK: the array is referenced, not copied; bad bounds throw ArrayIndexOutOfBounds.
    void setInput(const JArray<jbyte>& b, jint off, jint len);
    // Inflates into b[0..length); returns the byte count. Corrupt data throws DataFormatException.
    jint inflate(const JArray<jbyte>& b) { return inflate(b, 0, b.length()); }
    jint inflate(const JArray<jbyte>& b, jint off, jint len);
    bool finished() const { return finished_; }
    bool needsInput() const { return inLen_ <= 0; }
    void reset();
    void end();

private:
    Inflater(const Inflater&);
    Inflater& operator=(const Inflater&);
    void* strm_;        // z_stream*, kept opaque so zlib.h stays out of this header
    JArray<jbyte> in_;
    jint inOff_, inLen_;
    bool finished_;
};

} // namespace jvm

#endif
