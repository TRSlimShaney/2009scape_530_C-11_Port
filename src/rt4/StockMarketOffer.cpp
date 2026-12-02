// rt4/StockMarketOffer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/StockMarketOffer.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- StockMarketOffer ------------------------------------------------------

// client!sg.<init> ()V
StockMarketOffer::StockMarketOffer() {
}

// client!sg.<init> (Lclient!wa;)V
StockMarketOffer::StockMarketOffer(jvm::Ref<Buffer> buffer) {
    this->statusAndType = buffer->g1b();
    this->item = buffer->g2();
    this->price = buffer->g4();
    this->count = buffer->g4();
    this->completedCount = buffer->g4();
    this->completedGold = buffer->g4();
}

StockMarketOffer::~StockMarketOffer() {
}

// client!sg.a (Z)I
jint StockMarketOffer::getStatus() {
    return this->statusAndType & 0x7;
}

// client!sg.b (B)I
jint StockMarketOffer::getType() {
    return (this->statusAndType & 0x8) == 8 ? 1 : 0;
}


} // namespace rt4
