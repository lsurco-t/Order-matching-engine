#include "MatchingEngine.hpp"
#include <algorithm>

/**
 * @brief Construct a new Matching Engine
 * @details Initializes the trade ID counter to 0. Order books are created on-demand.
 */
MatchingEngine::MatchingEngine(): _nextTradeId(0), _lastOrderId(0){}

/**
 * @brief Core matching logic for a single order against an order book
 * @param order The incoming order to match (modified with filledQuantity)
 * @param book The order book to match against (modified as orders fill)
 * @return Vector of trades generated from matching
 * @details Matches BUY orders against asks (lowest first) and SELL orders against bids (highest first).
 *          Supports both LIMIT orders (must meet price) and MARKET orders (match at any price).
 *          Updates order filledQuantity and removes fully-filled orders from the book.
 */
std::vector<Trade> MatchingEngine::matchOrder(Order& order, OrderBook& book){
	std::vector<Trade> trades;
	uint64_t matchTimestamp = GetCurrentTimeStamp();
	if (order.side == OrderSide::BUY){
		auto& asks = book.getAsks();
		for (auto it = asks.begin(); it != asks.end() && order.filledQuantity < order.quantity; ){
			uint64_t askPrice = it->first;
			if (order.type == OrderType::MARKET || order.price >= askPrice){
				auto& askOrders = it->second;
				while(!askOrders.empty() && order.filledQuantity < order.quantity){
					Order& askOrder = askOrders.front();
					uint64_t remainingBuy = order.quantity - order.filledQuantity;
					uint64_t remainingSell = askOrder.quantity - askOrder.filledQuantity;
					uint64_t tradeQty = std::min(remainingBuy, remainingSell);

					Trade trade;
					trade.tradeId = _nextTradeId++;
					trade.buyOrderId = order.orderId;
					trade.sellOrderId = askOrder.orderId;
					trade.price = askPrice;
					trade.quantity = tradeQty;
					trade.symbol = order.symbol;
					trade.timestamp = matchTimestamp;
					trade.aggressor = OrderSide::BUY;
					trades.push_back(trade);

					askOrder.filledQuantity += tradeQty;
					order.filledQuantity += tradeQty;

					if (askOrder.filledQuantity >= askOrder.quantity){
						book.forgetOrder(askOrder.orderId);
						askOrders.pop_front();
					}
				}
				if (askOrders.empty()){
					it = asks.erase(it);
				} else {
					++it;
				}

			} else {
				break;
			}
		}		
	} else {
		auto& bids = book.getBids();
		for (auto it = bids.begin(); it != bids.end() && order.filledQuantity < order.quantity; ){
			uint64_t bidPrice = it->first;
			if (order.type == OrderType::MARKET || order.price <= bidPrice){
				auto& bidOrders = it->second;
				while(!bidOrders.empty() && order.filledQuantity < order.quantity){
					Order& bidOrder = bidOrders.front();
					uint64_t remainingSell = order.quantity - order.filledQuantity;
					uint64_t remainingBuy = bidOrder.quantity - bidOrder.filledQuantity;
					uint64_t tradeQty = std::min(remainingSell, remainingBuy);

					Trade trade;
					trade.tradeId = _nextTradeId++;
					trade.buyOrderId = bidOrder.orderId;
					trade.sellOrderId = order.orderId;
					trade.price = bidPrice;
					trade.symbol = order.symbol;
					trade.timestamp = matchTimestamp;
					trade.quantity = tradeQty;
					trade.aggressor = OrderSide::SELL;
					trades.push_back(trade);

					bidOrder.filledQuantity += tradeQty;
					order.filledQuantity += tradeQty;
					
					if (bidOrder.filledQuantity >= bidOrder.quantity){
						book.forgetOrder(bidOrder.orderId);
						bidOrders.pop_front();
					}
				}
				if (bidOrders.empty()){
					it = bids.erase(it);
				} else {
					++it;
				}
			} else {
				break;
			}
		}
	}
	return trades;
}

/**
 * @brief Submit an order for matching and add to appropriate order book
 * @param order The order to submit (passed by value to preserve caller's copy)
 * @return Vector of trades generated from matching this order
 * @details First attempts to match against existing orders. Any unfilled portion
 *          is added to the order book for future matching. Creates order book for
 *          symbol if it doesn't exist.
 */
uint64_t MatchingEngine::fillableQuantity(const Order& order, const OrderBook& book) const {
	uint64_t available = 0;
	auto sum = [&](const auto& levels, auto crosses){
		for (const auto& [price, orders] : levels){
			if (order.type == OrderType::LIMIT && !crosses(price)){
				break;
			}
			for (const auto& resting : orders){
				available += resting.quantity - resting.filledQuantity;
				if (available >= order.quantity){
					return;
				}
			}
		}
	};
	if (order.side == OrderSide::BUY){
		sum(book.getAsks(), [&](uint64_t ask){ return order.price >= ask; });
	} else {
		sum(book.getBids(), [&](uint64_t bid){ return order.price <= bid; });
	}
	return available;
}

std::vector<Trade> MatchingEngine::submitOrder(Order order){
	_lastOrderId = std::max(_lastOrderId, order.orderId);
	OrderBook& book = _orderBooks[order.symbol];
	// Fill or kill: execute only if the whole quantity can be filled right now.
	if (order.tif == TimeInForce::FOK && fillableQuantity(order, book) < order.quantity){
		return {};
	}
	std::vector<Trade> trades = matchOrder(order, book);
	_trades.insert(_trades.end(), trades.begin(), trades.end());
	// Only a good-till-cancelled LIMIT order rests; MARKET, IOC and FOK leftovers are dropped.
	bool rests = order.type == OrderType::LIMIT && order.tif == TimeInForce::GTC;
	if (rests && order.filledQuantity < order.quantity){
		book.addOrder(order);
	}
	return trades;
}

/**
 * @brief Cancel an existing order from the order book
 * @param orderId The unique identifier of the order to cancel
 * @param symbol The trading symbol (e.g., "AAPL") containing the order
 * @details Silently ignores if the symbol or order doesn't exist.
 */
bool MatchingEngine::cancelOrder(uint64_t orderId, const std::string& symbol){ 
	auto it = _orderBooks.find(symbol);
	if (it == _orderBooks.end()){
		return false;
	}
	return it->second.cancelOrder(orderId);
}

uint64_t MatchingEngine::nextOrderId(){
	return ++_lastOrderId;
}

bool MatchingEngine::hasRestingOrder(uint64_t orderId) const {
	for (const auto& [symbol, book] : _orderBooks){
		if (book.hasOrder(orderId)){
			return true;
		}
	}
	return false;
}

void MatchingEngine::resetBook(const std::string& symbol){
	auto it = _orderBooks.find(symbol);
	if (it != _orderBooks.end()){
		it->second.clear();
	}
}

/**
 * @brief Display the current state of an order book for a symbol
 * @param symbol The trading symbol to display
 * @param rankNum Maximum number of price levels to show
 * @details Prints a formatted table showing bid and ask price levels,
 *          quantities, and the current spread to stdout.
 */
void MatchingEngine::displayOrderBook(const std::string& symbol, int rankNum) const {
	if (!_orderBooks.contains(symbol)){
		return ;
	}
	const auto& book = _orderBooks.at(symbol);
	std::cout << "\n=== " << symbol << " Order Book ===\n";
	std::cout << std::string(20, ' ') << "ASKS" << std::string(20, ' ')	<< "BIDS\n";

	std::cout << std::left << std::setw(12) << "Price"
						   << std::setw(8) << "Qty"
						   << std::setw(12) << "Orders"
						   << std::setw(12) << "Price"
						   << std::setw(8) << "Qty"
						   << std::setw(8) << "Orders\n";
	std::cout << std::string(60, '-') << "\n";
	book.display(symbol, OrderSide::SELL, rankNum);
	std::cout << std::string(30, ' ');
	book.display(symbol, OrderSide::BUY, rankNum);

	uint64_t spread = book.getSpread();
	std::cout << "\nSpread: $" << utils::toDisplayPrice(spread) << "\n\n";
}

/**
 * @brief Get the complete trade history
 * @return Const reference to vector of all executed trades
 */
const std::vector<Trade>& MatchingEngine::getTrades() const {
	return _trades;
}

/**
 * @brief Get a snapshot of the order book for a symbol
 * @param symbol The trading symbol to get snapshot for
 * @return OrderBookSnapshot containing aggregated price levels with total quantities
 * @details Returns empty snapshot if symbol doesn't exist. Aggregates all orders
 *          at each price level into a single quantity (excluding filled portions).
 */
OrderBookSnapshot MatchingEngine::getOrderBookSnapshot(const std::string& symbol) const {
	OrderBookSnapshot snapshot;
	snapshot.symbol = symbol;
	
	// Check if order book exists for this symbol
	auto it = _orderBooks.find(symbol);
	if (it == _orderBooks.end()) {
		return snapshot;  // Return empty snapshot
	}
	
	// Get bids
	const auto& bids = it->second.getBids();
	for (const auto& [price, orders] : bids) {
		uint32_t totalQty = 0;
		for (const auto& order : orders) {
			totalQty += (order.quantity - order.filledQuantity);
		}
		if (totalQty > 0) {
			snapshot.bids.push_back({price, totalQty, static_cast<uint32_t>(orders.size())});
		}
	}
	
	// Get asks
	const auto& asks = it->second.getAsks();
	for (const auto& [price, orders] : asks) {
		uint32_t totalQty = 0;
		for (const auto& order : orders) {
			totalQty += (order.quantity - order.filledQuantity);
		}
		if (totalQty > 0) {
			snapshot.asks.push_back({price, totalQty, static_cast<uint32_t>(orders.size())});
		}
	}
	
	return snapshot;
}

/**
 * @brief Get current timestamp in nanoseconds
 * @return Nanoseconds since epoch
 * @details Used for assigning timestamps to trades and ensuring time priority.
 */
uint64_t MatchingEngine::GetCurrentTimeStamp() const {
	auto now = std::chrono::high_resolution_clock::now();
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
			now.time_since_epoch()).count();
}