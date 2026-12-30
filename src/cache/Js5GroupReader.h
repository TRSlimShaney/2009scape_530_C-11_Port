#ifndef RT4_JS5GROUPREADER_H
#define RT4_JS5GROUPREADER_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "cache/Bunzip2.h"
#include "cache/ByteReader.h"
#include "core/Array.h"

namespace rt4 {

// Not in the original, for want of memory: reads one file after another of a large group without unpacking it whole. The
// world map's group is half a megabyte, and ten unpacked.
class Js5GroupReader : public ByteReader {
public:
    // packed: the group as Js5Compression takes it. Goes through all of it once, to find where the files are. Throws an
    // Error if it is damaged, or isn't packed with bzip2 with each file in one piece.
    Js5GroupReader(const Array<int8_t>& packed, const std::vector<int>& fileIds);

    void open(int fileId);  // goes to its start

protected:
    virtual void refill() override;

private:
    struct File { int id; size_t start, length; };

    const Array<int8_t> packed_;
    Bunzip2 unpacked_;
    std::vector<File> files_;
    std::vector<int8_t> window_;
    size_t left_ = 0;  // of the open file, after the window
};

} // namespace rt4

#endif
