#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include "OrderBook.hpp"

class MatchingEngine {

	private:
		std::unordered_map<std::string, OrderBook> _orderBooks;
		std::vector<Trade> _trades;
		uint64_t _nextTradeId;

		std::vector<Trade> matchOrder(Order& order, OrderBook& book);
	public:
		MatchingEngine();
		std::vector<Trade> submitOrder(Order order);
		void cancelOrder (uint64_t orderId, const std::string& symbol);
		void displayOrderBook(const std::string& symbol) const;
		const std::vector<Trade>& getTrades() const;
};