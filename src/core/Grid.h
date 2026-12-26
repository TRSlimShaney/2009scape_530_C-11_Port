#ifndef RT4_CORE_GRID_H
#define RT4_CORE_GRID_H

#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/Array.h"

namespace rt4 {

// Something for each tile of a map (or each corner), in one block of memory. It starts out zero, and is
// empty until it has a size. A place outside it throws in a build with RT4_CHECKED.
template <typename T>
class Grid {
public:
    Grid() : width_(0), length_(0) {}
    Grid(int width, int length) : width_(width), length_(length), cells_((size_t)width * length) {}

    int width() const { return width_; }
    int length() const { return length_; }
    bool empty() const { return cells_.empty(); }

    T& at(int x, int y) { return cells_[indexOf(x, y)]; }
    const T& at(int x, int y) const { return cells_[indexOf(x, y)]; }

    void fill(const T& value) { std::fill(cells_.begin(), cells_.end(), value); }
    void clear() { for (T& cell : cells_) cell = T(); }
    void fillColumn(int x, const T& value) {
        T* const first = &at(x, 0);
        std::fill(first, first + length_, value);
    }

private:
    size_t indexOf(int x, int y) const {
#ifdef RT4_CHECKED
        if ((uint32_t)x >= (uint32_t)width_) throwIndexOutOfBounds(x);
        if ((uint32_t)y >= (uint32_t)length_) throwIndexOutOfBounds(y);
#endif
        return (size_t)x * length_ + y;
    }
    int width_, length_;
    std::vector<T> cells_;
};

// A Grid for each level of a map
template <typename T>
class LevelGrids {
public:
    LevelGrids() {}
    LevelGrids(int levels, int width, int length) {
        levels_.reserve(levels);
        for (int level = 0; level < levels; level++) levels_.emplace_back(width, length);
    }
    LevelGrids(LevelGrids&& other) : levels_(std::move(other.levels_)) {}
    LevelGrids& operator=(LevelGrids&& other) { levels_ = std::move(other.levels_); return *this; }

    int levels() const { return (int)levels_.size(); }
    bool empty() const { return levels_.empty(); }

    Grid<T>& operator[](int level) { return levels_[check(level)]; }
    const Grid<T>& operator[](int level) const { return levels_[check(level)]; }
    T& at(int level, int x, int y) { return (*this)[level].at(x, y); }
    const T& at(int level, int x, int y) const { return (*this)[level].at(x, y); }

    void fill(const T& value) {
        for (Grid<T>& level : levels_) level.fill(value);
    }
    void clear() {
        for (Grid<T>& level : levels_) level.clear();
    }
    typename std::vector<Grid<T>>::iterator begin() { return levels_.begin(); }
    typename std::vector<Grid<T>>::iterator end() { return levels_.end(); }

private:
    int check(int level) const {
#ifdef RT4_CHECKED
        if ((uint32_t)level >= (uint32_t)levels_.size()) throwIndexOutOfBounds(level);
#endif
        return level;
    }
    std::vector<Grid<T>> levels_;
};

} // namespace rt4

#endif
