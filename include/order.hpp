#pragma once
#include <algorithm>
#include <iostream>
#include <cstdint>

enum class OrderSide : uint8_t {
	BUY,
	SELL
};

enum class OrderType : uint8_t {
	LIMIT,
	MARKET
};

struct Order {
	uint64_t order_id;
	uint64_t price;
	uint64_t timestamp;
	uint32_t quantity;
	uint32_t filled_quantity;
	std::string symbol;
	OrderSide side;
	OrderType type;
};
