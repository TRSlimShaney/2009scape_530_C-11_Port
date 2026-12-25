#include "ui/StockMarketManager.h"

#include "ui/StockMarketOffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<Ref<StockMarketOffer>> StockMarketManager::offers;
int StockMarketManager::transmitAt = 0;

void StockMarketManager::clinit() {
    offers = JArray<Ref<StockMarketOffer>>(6);
}

} // namespace rt4
