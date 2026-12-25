#include "rt4/StockMarketOffer.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

StockMarketOffer::StockMarketOffer() {
}

StockMarketOffer::StockMarketOffer(jvm::Ref<Buffer> buffer) {
    statusAndType = buffer->g1b();
    item = buffer->g2();
    price = buffer->g4();
    count = buffer->g4();
    completedCount = buffer->g4();
    completedGold = buffer->g4();
}

StockMarketOffer::~StockMarketOffer() {
}

int StockMarketOffer::getStatus() {
    return statusAndType & 0x7;
}

int StockMarketOffer::getType() {
    return (statusAndType & 0x8) == 8 ? 1 : 0;
}

} // namespace rt4
