#include "ui/StockMarketOffer.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

StockMarketOffer::StockMarketOffer(Ref<Buffer> buffer) {
    statusAndType = buffer->g1b();
    item = buffer->g2();
    price = buffer->g4();
    count = buffer->g4();
    completedCount = buffer->g4();
    completedGold = buffer->g4();
}

int StockMarketOffer::getStatus() {
    return statusAndType & 0x7;
}

int StockMarketOffer::getType() {
    return (statusAndType & 0x8) == 8 ? 1 : 0;
}

} // namespace rt4
