#ifndef RT4_STOCKMARKETMANAGER_H
#define RT4_STOCKMARKETMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class StockMarketOffer;

class StockMarketManager {
public:
    static JArray<Ref<StockMarketOffer>> offers;
    static int transmitAt;
};

} // namespace rt4

#endif
