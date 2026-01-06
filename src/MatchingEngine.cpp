#include "MatchingEngine.hpp"

MatchingEngine::MatchingEngine(): _nextTradeId(0){}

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
					trades.push_back(trade);

					askOrder.filledQuantity += tradeQty;
					order.filledQuantity += tradeQty;

					if (askOrder.filledQuantity >= askOrder.quantity){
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
					trades.push_back(trade);

					bidOrder.filledQuantity += tradeQty;
					order.filledQuantity += tradeQty;
					
					if (bidOrder.filledQuantity >= bidOrder.quantity){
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

std::vector<Trade> MatchingEngine::submitOrder(Order order){
	OrderBook& book = _orderBooks[order.symbol];
	std::vector<Trade> trades = matchOrder(order, book);
	_trades.insert(_trades.end(), trades.begin(), trades.end());
	if (order.filledQuantity < order.quantity){
		book.addOrder(order);
	}
	return trades;
}

void MatchingEngine::cancelOrder(uint64_t orderId, const std::string& symbol){ 
	if (_orderBooks.contains(symbol)){
		_orderBooks[symbol].cancelOrder(orderId);
	}
}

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

const std::vector<Trade>& MatchingEngine::getTrades() const {
	return _trades;
}

uint64_t MatchingEngine::GetCurrentTimeStamp() const {
	auto now = std::chrono::high_resolution_clock::now();
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
			now.time_since_epoch()).count();
}