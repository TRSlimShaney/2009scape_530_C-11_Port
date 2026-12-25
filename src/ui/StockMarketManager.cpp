#include "ui/StockMarketManager.h"

#include "ui/StockMarketOffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<Ref<StockMarketOffer>> StockMarketManager::offers = JArray<Ref<StockMarketOffer>>(6);
int StockMarketManager::transmitAt = 0;

} // namespace rt4
