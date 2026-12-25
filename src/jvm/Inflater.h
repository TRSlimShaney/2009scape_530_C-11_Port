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
    void setInput(const JArray<int8_t>& b, int off, int len);
    // Inflates into b[0..length); returns the byte count. Corrupt data throws DataFormatException.
    int inflate(const JArray<int8_t>& b) { return inflate(b, 0, b.length()); }
    int inflate(const JArray<int8_t>& b, int off, int len);
    bool finished() const { return finished_; }
    bool needsInput() const { return inLen_ <= 0; }
    void reset();
    void end();

private:
    Inflater(const Inflater&);
    Inflater& operator=(const Inflater&);
    void* strm_;        // z_stream*, kept opaque so zlib.h stays out of this header
    JArray<int8_t> in_;
    int inOff_, inLen_;
    bool finished_;
};

} // namespace jvm

#endif
