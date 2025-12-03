#pragma once
#include <unordered_map>
#include <map>
#include <deque>
#include <chrono>
#include <vector>
#include "Order.hpp"
#include "Trade.hpp"

class OrderBook {
	private:
		struct OrderLocation {
			uint64_t priceLevel;
			std::deque<Order>::iterator orderIter;
		};
		
		std::map<uint64_t, std::deque<Order>, std::greater<uint64_t>> _bids;
		std::map<uint64_t, std::deque<Order>> _asks;
		std::unordered_map<uint64_t, OrderLocation> _orderLookup;

		uint64_t GetCurrentTimeStamp() const;

	public:
		void addOrder(const struct Order& order);
		void cancelOrder(const uint64_t orderId);
		void modifyOrder(uint64_t orderId, uint32_t newQuantity);
		const uint64_t getBestBid();
		const uint64_t getBestAsk();
		const uint64_t getSpread();
};