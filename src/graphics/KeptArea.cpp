#include "graphics/KeptArea.h"

#include <algorithm>

#include "graphics/SoftwareRaster.h"

namespace rt4 {

void KeptArea::keep(const SoftwareRaster& raster, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int rows) {
    pixels_.clear();
    for (int row = 0; row < rows; row++) {
        const int* const from = raster.pixels.data() + (y + row) * raster.width + x + starts[row];
        pixels_.insert(pixels_.end(), from, from + std::max(widths[row], 0));
    }
}

void KeptArea::show(SoftwareRaster& raster, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int rows) const {
    const int* from = pixels_.data();
    for (int row = 0; row < rows; row++) {
        const int count = std::max(widths[row], 0);
        std::copy_n(from, count, raster.pixels.data() + (y + row) * raster.width + x + starts[row]);
        from += count;
    }
}

} // namespace rt4
