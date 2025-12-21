#include "OrderBook.hpp"

uint64_t OrderBook::GetCurrentTimeStamp() const {
	auto now = std::chrono::high_resolution_clock::now();
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
			now.time_since_epoch()).count();
}

/**
 * @brief Add a single order to the OrderBook for lookup 
 * @param order Single order: BUY or SELL
 */
void OrderBook::addOrder(Order order){
	order.timestamp = GetCurrentTimeStamp();
	if (order.side == OrderSide::BUY){
		_bids[order.price].push_back(order);
	} else {
		_asks[order.price].push_back(order);
	}
	//auto& deque;

}

void OrderBook::cancelOrder(const uint64_t orderId){
	auto it = _orderLookup.find(orderId);
	if (it == _orderLookup.end()){
		return;
	}
	uint64_t price = it->second.priceLevel;
	auto orderIter = it->second.orderIter;
	Order& order = *orderIter;
	if (order.side == OrderSide::BUY){
		_bids[price].erase(orderIter);
		if (_bids[price].empty()){
			_bids.erase(price);
		}
	} else {
		_asks[price].erase(orderIter);
		if (_asks[price].empty()){
			_asks.erase(price);
		}
	}
	_orderLookup.erase(orderId);
}

void OrderBook::modifyOrder(uint64_t orderId, uint32_t newQuantity){
	
}

uint64_t OrderBook::getBestBid() const {
	if (_bids.empty()){
		return 0;
	}
	return _bids.begin()->first;
}

uint64_t OrderBook::getBestAsk() const {
	if (_asks.empty()){
		return 0;
	}
	return _asks.begin()->first;
}

uint64_t OrderBook::getSpread() const {
	uint64_t bestBid = getBestBid();
	uint64_t bestAsk = getBestAsk();
	if (bestBid == 0 || bestAsk == 0){
		return 0;
	}
	return bestAsk - bestBid;
}