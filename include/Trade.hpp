#pragma once
#include <cstdint>
#include <string> 

struct Trade {
	uint64_t tradeId;
	uint64_t buyOrderId;
	uint64_t sellOrderId;
	uint64_t price;           // Price in cents (e.g., $50.10 = 5010)
	uint64_t timestamp;       // Nanoseconds since epoch
	uint32_t quantity;
	std::string symbol;       // Stock/asset symbol (consistent with Order)
};