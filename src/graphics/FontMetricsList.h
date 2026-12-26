#ifndef RT4_FONTMETRICSLIST_H
#define RT4_FONTMETRICSLIST_H

#include "core/ObjectCache.h"
#include "core/Object.h"

namespace rt4 {

class FontMetrics;

class FontMetricsList {
public:
    static ObjectCache<Ref<FontMetrics>> fontMetrics;

    static Ref<FontMetrics> get(int id);
};

} // namespace rt4

#endif
