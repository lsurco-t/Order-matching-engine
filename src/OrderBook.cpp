#include "OrderBook.hpp"

uint64_t OrderBook::GetCurrentTimeStamp() const {
	auto now = std::chrono::high_resolution_clock::now();
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
			now.time_since_epoch()).count();
}

/**
* @brief Add a single order to OrderBook
* @param order Single order: BUY or SELL
*/
void OrderBook::addOrder(Order order){
	order.timestamp = GetCurrentTimeStamp();
	std::deque<Order>* dequePtr;
	if (order.side == OrderSide::BUY){
		dequePtr = &_bids[order.price];
	} else {
		dequePtr = &_asks[order.price];
	}
	dequePtr->push_back(order);
	_orderLookup[order.orderId] = {order.price, std::prev(dequePtr->end())};
}

void OrderBook::cancelOrder(const uint64_t orderId){
	auto it = _orderLookup.find(orderId);
	if (it == _orderLookup.end()){
		return ;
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
	auto it = _orderLookup.find(orderId);
	if (it == _orderLookup.end()){
		return ;
	}
	auto orderIter = it->second.orderIter;
	Order& order = *orderIter;
	if (newQuantity < order.filledQuantity){
		return;
	}
	order.quantity = newQuantity;
	if (order.quantity <= order.filledQuantity){
		cancelOrder(orderId);
	}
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

void OrderBook::display(const std::string& symbol, int rankingNum) const {
	size_t count = 0;
	for (auto& [price, order] : _bids){
		if (count++ < rankingNum){
			// std::cout << std::left << std::setw(10) << price
			// 		<< std::right << std::setw(10) << order << std::endl;
		}
	}
}
