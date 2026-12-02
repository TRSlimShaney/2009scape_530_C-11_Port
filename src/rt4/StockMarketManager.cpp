// rt4/StockMarketManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/StockMarketManager.h"

#include "rt4/StockMarketOffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- StockMarketManager ----------------------------------------------------

jvm::JArray<jvm::Ref<StockMarketOffer> > StockMarketManager::offers;
jint StockMarketManager::transmitAt = 0;

StockMarketManager::StockMarketManager() {
}

StockMarketManager::~StockMarketManager() {
}

// static initializers, in Java's textual order
void StockMarketManager::clinit() {
    offers = jvm::JArray<jvm::Ref<StockMarketOffer> >(6);
}


} // namespace rt4
