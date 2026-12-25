#include "rt4/StockMarketManager.h"

#include "rt4/StockMarketOffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JArray<Ref<StockMarketOffer>> StockMarketManager::offers;
int StockMarketManager::transmitAt = 0;

StockMarketManager::StockMarketManager() {
}

StockMarketManager::~StockMarketManager() {
}

// static initializers, in Java's textual order
void StockMarketManager::clinit() {
    offers = JArray<Ref<StockMarketOffer>>(6);
}

} // namespace rt4
