#ifndef RT4_STOCKMARKETMANAGER_H
#define RT4_STOCKMARKETMANAGER_H

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Object.h"

namespace rt4 {

class Buffer;

// One of the user's offers on the Grand Exchange
class StockMarketOffer : public Object {
public:
    int status = 0;
    int type = 0;  // 1 to sell
    int item = 0;
    int price = 0;
    int count = 0;
    int completedCount = 0, completedGold = 0;

    StockMarketOffer() = default;
    explicit StockMarketOffer(Buffer& data);
};

class StockMarketManager {
public:
    static UniqueArray<Ref<StockMarketOffer>> offers;  // 6, there from the first login on
    static int transmitAt;
};

} // namespace rt4

#endif
