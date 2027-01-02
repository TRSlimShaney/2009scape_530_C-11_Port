// Not in the original: an array of which only some parts are used, and only these take memory. The others are as T().
#ifndef RT4_PAGEDARRAY_H
#define RT4_PAGEDARRAY_H

#include <memory>
#include <string>
#include <vector>

#include "core/Errors.h"

namespace rt4 {

template <typename T>
class PagedArray {
public:
    explicit PagedArray(int length) : length_(length), pages_((size_t)(length + PAGE - 1) / PAGE) {}

    int length() const { return length_; }
    // To look at it
    const T& at(int index) const {
        check(index);
        static const T NOTHING = T();
        const std::unique_ptr<T[]>& page = pages_[(size_t)index / PAGE];
        return page == nullptr ? NOTHING : page[(size_t)index % PAGE];
    }
    // To change it: this makes its part
    T& operator[](int index) {
        check(index);
        std::unique_ptr<T[]>& page = pages_[(size_t)index / PAGE];
        if (page == nullptr) page.reset(new T[PAGE]());
        return page[(size_t)index % PAGE];
    }
    void clear() {
        for (std::unique_ptr<T[]>& page : pages_) page.reset();
    }
    // Of the parts that were made, in their order: run(index, T&)
    template <typename Run> void forEach(Run run) {
        for (size_t i = 0; i < pages_.size(); i++) {
            for (size_t j = 0; j < PAGE && pages_[i] != nullptr; j++) run((int)(i * PAGE + j), pages_[i][j]);
        }
    }

private:
    enum : size_t { PAGE = 256 };
    int length_;
    std::vector<std::unique_ptr<T[]>> pages_;

    void check(int index) const {
        if (index < 0 || index >= length_) throw BoundsError(std::to_string(index));
    }
};

} // namespace rt4

#endif
