#include "OrderBook.hpp"

/**
 * @brief Get current timestamp in nanoseconds
 * @return Nanoseconds since epoch
 */
uint64_t OrderBook::GetCurrentTimeStamp() const {
	auto now = std::chrono::high_resolution_clock::now();
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
			now.time_since_epoch()).count();
}

/**
 * @brief Add a single order to OrderBook
 * @param order Single order: BUY or SELL
 * @details Automatically assigns timestamp and adds to appropriate side (bid/ask)
 *          at the specified price level. Maintains FIFO order within price level.
 */
void OrderBook::addOrder(Order order){
	order.timestamp = GetCurrentTimeStamp();
	std::list<Order>* levelPtr;
	if (order.side == OrderSide::BUY){
		levelPtr = &_bids[order.price];
	} else {
		levelPtr = &_asks[order.price];
	}
	levelPtr->push_back(order);
	_orderLookup[order.orderId] = {order.price, std::prev(levelPtr->end())};
}

/**
 * @brief Cancel an order by ID
 * @param orderId Unique order identifier
 * @details Removes order from the book in O(1) time using the lookup map.
 *          If the price level becomes empty after removal, the price level is deleted.
 *          Silently ignores if order doesn't exist.
 */
bool OrderBook::cancelOrder(const uint64_t orderId){
	auto it = _orderLookup.find(orderId);
	if (it == _orderLookup.end()){
		return false;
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
	return true;
}

void OrderBook::forgetOrder(uint64_t orderId){
	_orderLookup.erase(orderId);
}

bool OrderBook::hasOrder(uint64_t orderId) const {
	return _orderLookup.contains(orderId);
}

void OrderBook::clear(){
	_bids.clear();
	_asks.clear();
	_orderLookup.clear();
}

/**
 * @brief Modify the quantity of an existing order
 * @param orderId Order to modify
 * @param newQuantity New total quantity (must be >= filledQuantity)
 * @details Updates the total quantity while respecting already-filled amount.
 *          If new quantity makes order fully filled, removes it from book.
 *          Silently fails if newQuantity < filledQuantity or order not found.
 */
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

/**
 * @brief Get the highest bid price
 * @return Best bid price in cents, or 0 if no bids exist
 */
uint64_t OrderBook::getBestBid() const {
	if (_bids.empty()){
		return 0;
	}
	return _bids.begin()->first;
}

/**
 * @brief Get the lowest ask price
 * @return Best ask price in cents, or 0 if no asks exist
 */
uint64_t OrderBook::getBestAsk() const {
	if (_asks.empty()){
		return 0;
	}
	return _asks.begin()->first;
}

/**
 * @brief Calculate the bid-ask spread
 * @return Spread in cents (bestAsk - bestBid), or 0 if either side empty
 */
uint64_t OrderBook::getSpread() const {
	uint64_t bestBid = getBestBid();
	uint64_t bestAsk = getBestAsk();
	if (bestBid == 0 || bestAsk == 0){
		return 0;
	}
	return bestAsk - bestBid;
}

/**
 * @brief Get mutable reference to bids for matching engine
 * @return Reference to bid side map (price -> deque of orders)
 */
std::map<uint64_t, std::list<Order>, std::greater<uint64_t>>& OrderBook::getBids() {
	return _bids;
}

/**
 * @brief Get mutable reference to asks for matching engine
 * @return Reference to ask side map (price -> deque of orders)
 */
std::map<uint64_t, std::list<Order>>& OrderBook::getAsks() {
	return _asks;
}

/**
 * @brief Get const reference to bids for read-only access
 * @return Const reference to bid side map
 */
const std::map<uint64_t, std::list<Order>, std::greater<uint64_t>>& OrderBook::getBids() const {
	return _bids;
}

/**
 * @brief Get const reference to asks for read-only access
 * @return Const reference to ask side map
 */
const std::map<uint64_t, std::list<Order>>& OrderBook::getAsks() const {
	return _asks;
}

/**
 * @brief Display order book price levels to console
 * @param symbol Trading symbol (currently unused, suppressed warning)
 * @param side Which side to display (BUY or SELL)
 * @param rankingNum Maximum number of price levels to display
 * @details Prints price levels with total quantity at each level to stdout.
 *          Uses a lambda function to handle both bid and ask sides.
 */
void OrderBook::display(const std::string& symbol, OrderSide side, int rankingNum) const {
	(void)symbol;
	size_t count = 0;
	auto displayPrices = [&](const auto& orders){
		for (auto& [price, order] : orders){
			if (count++ >= static_cast<size_t>(rankingNum)){
				break;
			}
			uint32_t totalQty = 0;
			for (const auto& singleOrder : order){
				totalQty += (singleOrder.quantity - singleOrder.filledQuantity);
			}
			std::cout << std::fixed << std::setprecision(2)
					  << '$' << utils::toDisplayPrice(price) << " | " 
					  << totalQty << std::endl;
		}
	};
	if (side == OrderSide::BUY){
		displayPrices(_bids);
	} else {
		displayPrices(_asks);
	}
}