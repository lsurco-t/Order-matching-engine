#pragma once
#include <algorithm>
#include <iostream>
#include <cstdint>

class Order {
	public:
		enum class OrderSide : uint8_t {
			BUY,
			SELL
		};
		enum class OrderType : uint8_t {
			LIMIT,
			MARKET
		};

	private:
		struct s_order {
			uint64_t orderId;
			uint64_t price;
			uint64_t timestamp;
			uint32_t quantity;
			uint32_t filledQuantity;
			std::string symbol;
			OrderSide side;
			OrderType type;
		};

	public:
		void addOrder(struct Order& order);
		void cancelOrder(uint64_t orderId);
		void modifyOrder(uint64_t orderId, uint32_t newQuantity);
		const uint64_t getBestBid();
		const uint64_t getBestAsk();
		const uint64_t getSpread();
};