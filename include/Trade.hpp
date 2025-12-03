#pragma once
#include <cstdint>
#include <string> 

struct Trade {
	uint64_t tradeId;
	uint64_t buyOrderId;
	uint64_t sellOrderId;
	uint64_t price;
	uint64_t timestamp;
	uint32_t quantity;
	std::string symbol[8];
};