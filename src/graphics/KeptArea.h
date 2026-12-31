#ifndef RT4_KEPTAREA_H
#define RT4_KEPTAREA_H

#include <vector>

#include "core/UniqueArray.h"

namespace rt4 {

class SoftwareRaster;

// A copy of a part of the picture, to show it again. starts, widths: for each row, as of a Component::ClickMask; all of it has to be in the picture.
class KeptArea {
public:
    void keep(const SoftwareRaster& raster, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int rows);
    void show(SoftwareRaster& raster, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int rows) const;

private:
    std::vector<int> pixels_;
};

} // namespace rt4

#endif
