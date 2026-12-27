#ifndef RT4_FONTMETRICSLIST_H
#define RT4_FONTMETRICSLIST_H

#include "core/ObjectCache.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class FontMetrics;

class FontMetricsList {
    Client& client_;


public:
    explicit FontMetricsList(Client& client);

    ObjectCache<Ref<FontMetrics>> fontMetrics{4};

    Ref<FontMetrics> get(int id);
};

} // namespace rt4

#endif
