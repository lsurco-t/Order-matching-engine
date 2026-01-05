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
	if (_orderBooks.contains(symbol)){
		
	}
}

const std::vector<Trade>& MatchingEngine::getTrades() const {

}
