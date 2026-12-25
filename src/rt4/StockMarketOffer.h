#ifndef RT4_STOCKMARKETOFFER_H
#define RT4_STOCKMARKETOFFER_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class StockMarketOffer : public jvm::JObject {
public:
    int8_t statusAndType{};
    int completedCount{};
    int count{};
    int completedGold{};
    int item{};
    int price{};

    StockMarketOffer();
    explicit StockMarketOffer(jvm::Ref<Buffer> buffer);
    virtual ~StockMarketOffer();

    int getStatus();
    int getType();
};

} // namespace rt4

#endif
