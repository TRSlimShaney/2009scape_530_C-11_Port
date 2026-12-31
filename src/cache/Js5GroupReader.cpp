#include "cache/Js5GroupReader.h"

#include <algorithm>

#include "core/Errors.h"

namespace rt4 {

namespace {

const int BZIP2 = 1, HEADER = 9;  // the kind, the length packed and the one unpacked
const int WINDOW = 4096;

uint32_t numberAt(const int8_t* at) { return (uint32_t)(at[0] & 0xFF) << 24 | (uint32_t)(at[1] & 0xFF) << 16 | (uint32_t)(at[2] & 0xFF) << 8 | (uint32_t)(at[3] & 0xFF); }

const Array<int8_t>& verified(const Array<int8_t>& packed) {
    if (packed == nullptr || packed.length() <= HEADER || packed[0] != BZIP2) throw Error("Not packed with bzip2");
    return packed;
}

} // namespace

Js5GroupReader::Js5GroupReader(const Array<int8_t>& packed, const std::vector<int>& fileIds)
    : packed_(verified(packed)), unpacked_(new Bunzip2(reinterpret_cast<const uint8_t*>(packed.data()) + HEADER, (size_t)(packed.length() - HEADER))), window_(WINDOW) {
    // At the end are the lengths of the files, each as the step from the one before, and the number of pieces they are in.
    const size_t size = numberAt(packed.data() + 5), endSize = fileIds.size() * 4 + 1;
    if (fileIds.size() < 2 || size < endSize) throw Error("Bad length");
    unpacked_->goTo(size - endSize);
    std::vector<int8_t> end(endSize);
    if (unpacked_->read(reinterpret_cast<uint8_t*>(end.data()), endSize) != endSize) throw Error("Bad length");
    if (end.back() != 1) throw Error("The files are in pieces");
    uint32_t length = 0;
    size_t start = 0;
    for (size_t i = 0; i < fileIds.size(); i++) {
        length += numberAt(&end[i * 4]);
        if (length > size - endSize - start) throw Error("Bad length of a file");
        files_.push_back(File{fileIds[i], start, length});
        start += length;
    }
}

Js5GroupReader::Js5GroupReader(int size, const std::vector<int>& fileIds, const Read& read) : read_(read), window_(WINDOW) {
    std::vector<int32_t> lengths(fileIds.size());
    const int endSize = (int)lengths.size() * 4, all = size - endSize;
    if (all < 0 || !read(all, lengths.data(), endSize)) throw Error("Bad length");
    int start = 0;
    for (size_t i = 0; i < fileIds.size(); i++) {
        if (lengths[i] < 0 || lengths[i] > all - start) throw Error("Bad length of a file");
        files_.push_back(File{fileIds[i], (size_t)start, (size_t)lengths[i]});
        start += lengths[i];
    }
}

void Js5GroupReader::open(int fileId) {
    const auto file = std::find_if(files_.begin(), files_.end(), [fileId](const File& other) { return other.id == fileId; });
    if (file == files_.end()) throw Error("No such file");
    if (unpacked_ != nullptr) unpacked_->goTo(file->start);
    from_ = file->start;
    left_ = file->length;
    give(window_.data(), 0);
}

void Js5GroupReader::refill() {
    const size_t count = std::min(left_, window_.size());
    if (unpacked_ == nullptr && !read_((int)from_, window_.data(), (int)count)) throw Error("Can't read a group");
    from_ += count;
    if (unpacked_ != nullptr && unpacked_->read(reinterpret_cast<uint8_t*>(window_.data()), count) != count) throw Error("Invalid BZIP2 compressed data!");
    left_ -= count;
    give(window_.data(), (int)count);
}

} // namespace rt4
