#ifndef RT4_STOCKMARKETMANAGER_H
#define RT4_STOCKMARKETMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class StockMarketOffer;

class StockMarketManager : public jvm::JObject {
public:
    static jvm::JArray<jvm::Ref<StockMarketOffer> > offers;
    static int transmitAt;

    StockMarketManager();
    virtual ~StockMarketManager();

    static void clinit();
};

} // namespace rt4

#endif
