#ifndef RT4_FONTMETRICSLIST_H
#define RT4_FONTMETRICSLIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class SoftwareFont;

class FontMetricsList {
public:
    static ObjectCache<Ref<SoftwareFont>> fontMetrics;

    static Ref<SoftwareFont> get(int id);
};

} // namespace rt4

#endif
