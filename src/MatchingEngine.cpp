#include "MatchingEngine.hpp"

std::vector<Trade> MatchingEngine::matchOrder(Order& order, OrderBook& book){

}

MatchingEngine::MatchingEngine(): _nextTradeId(0){}

std::vector<Trade> MatchingEngine::submitOrder(Order order){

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

}
