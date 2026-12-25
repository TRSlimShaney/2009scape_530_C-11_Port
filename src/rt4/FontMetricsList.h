#ifndef RT4_FONTMETRICSLIST_H
#define RT4_FONTMETRICSLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class SoftLruHashTable;
class SoftwareFont;

class FontMetricsList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> fontMetrics;

    FontMetricsList();
    virtual ~FontMetricsList();

    static jvm::Ref<SoftwareFont> get(int id);

    static void clinit();
};

} // namespace rt4

#endif
