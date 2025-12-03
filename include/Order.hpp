#pragma once
#include <cstdint>
#include <string>


enum class OrderSide : uint8_t {
	BUY,
	SELL
};
enum class OrderType : uint8_t {
	LIMIT,
	MARKET
};


struct Order {
	uint64_t orderId;
	uint64_t price;
	uint64_t timestamp;
	uint32_t quantity;
	uint32_t filledQuantity;
	std::string symbol;
	OrderSide side;
	OrderType type;
};