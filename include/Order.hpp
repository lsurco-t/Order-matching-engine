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
	uint64_t price;            // Price in cents (e.g., $50.10 = 5010)
	uint64_t timestamp;        // Nanoseconds since epoch
	uint32_t quantity;
	uint32_t filledQuantity;
	std::string symbol;
	OrderSide side;           // BUY or SELL
	OrderType type;           // LIMIT or MARKET
};