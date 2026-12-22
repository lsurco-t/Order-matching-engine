#pragma once
#include <cstdint>
#include <string>
#include "order.hpp"

/**
 * @brief Represents an executed trade between two orders
 * 
 * A Trade is generated when a buy order and sell order match at a compatible price.
 * It records the details of the transaction including both order IDs, execution price,
 * quantity traded, and timestamp.
 * 
 * @note Trades are immutable once created and serve as the audit trail of all
 *       executed transactions in the matching engine.
 * 
 * @example
 * Trade executedTrade;
 * executedTrade.tradeId = 1;
 * executedTrade.buyOrderId = 1001;  // Order that wanted to BUY
 * executedTrade.sellOrderId = 2002; // Order that wanted to SELL
 * executedTrade.price = 5010;       // Executed at $50.10
 * executedTrade.quantity = 50;      // 50 shares traded
 * executedTrade.symbol = "AAPL";
 */
struct Trade {
	uint64_t tradeId;        ///< Unique identifier for this trade
	uint64_t buyOrderId;     ///< Order ID of the buyer
	uint64_t sellOrderId;    ///< Order ID of the seller
	uint64_t price;          ///< Execution price in cents (e.g., $50.10 = 5010)
	uint64_t timestamp;      ///< Nanoseconds since epoch when trade executed
	uint32_t quantity;       ///< Amount traded (shares/units)
	std::string symbol;      ///< Stock/asset symbol (e.g., "AAPL", "GOOG")
	OrderSide aggressor = OrderSide::BUY; ///< Side of the incoming order that caused the trade
};