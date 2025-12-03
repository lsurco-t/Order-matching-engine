#include "OrderBook.hpp"

uint64_t OrderBook::GetCurrentTimeStamp() const {
	auto now = std::chrono::high_resolution_clock::now();
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
			now.time_since_epoch()).count();
}

void OrderBook::addOrder(Order order){
	order.timestamp = GetCurrentTimeStamp();
	if (order.side == OrderSide::BUY){
		_bids[order.price].push_back(order);
	} else {
		_asks[order.price].push_back(order);
	}

}

void OrderBook::cancelOrder(const uint64_t orderId){

}

void OrderBook::modifyOrder(uint64_t orderId, uint32_t newQuantity){
	
}

const uint64_t OrderBook::getBestBid(){
	if (_bids.empty()){
		return 0;
	}
	return _bids.begin()->first;
}

const uint64_t OrderBook::getBestAsk(){
	if (_asks.empty()){
		return 0;
	}
	return _asks.begin()->first;
}

const uint64_t OrderBook::getSpread(){
	uint64_t bestBid = getBestBid();
	uint64_t bestAsk = getBestAsk();
	if (bestBid == 0 || bestAsk == 0){
		return 0;
	}
	return bestAsk - bestBid;
}