#include "ui/StockMarketManager.h"

#include "core/Buffer.h"

namespace rt4 {

FixedArray<Owned<StockMarketOffer>, 6> StockMarketManager::offers;
int StockMarketManager::transmitAt = 0;

StockMarketOffer::StockMarketOffer(Buffer& data) {
    const int packed = data.g1();
    status = packed & 7;
    type = packed >> 3 & 1;
    item = data.g2();
    price = data.g4();
    count = data.g4();
    completedCount = data.g4();
    completedGold = data.g4();
}

} // namespace rt4
