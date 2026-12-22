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

/**
 * @brief How long an order may stay in the book
 *
 * - GTC (good till cancelled): any unfilled rest of a LIMIT order rests in the book.
 * - IOC (immediate or cancel): fill what can be filled now, cancel the rest.
 * - FOK (fill or kill): fill the whole quantity now, or nothing at all.
 * MARKET orders never rest, so for them GTC behaves like IOC.
 */
enum class TimeInForce : uint8_t {
	GTC,
	IOC,
	FOK
};

/**
 * @brief Represents a single order in the matching engine
 * 
 * Orders can be partially filled through multiple trades. The difference between
 * quantity and filledQuantity represents the remaining unfilled portion.
 * 
 * @example
 * Order buyOrder;
 * buyOrder.orderId = 1001;
 * buyOrder.quantity = 100;          // Want to buy 100 shares
 * buyOrder.filledQuantity = 30;     // Already bought 30 shares
 * // Remaining: 70 shares still need to be filled
 */
struct Order {
	uint64_t orderId;          ///< Unique identifier for this order
	uint64_t price;            ///< Price in cents (e.g., $50.10 = 5010) - use utils::toCents()
	uint64_t timestamp;        ///< Nanoseconds since epoch (for time priority)
	uint32_t quantity;         ///< Total quantity requested (e.g., 100 shares)
	uint32_t filledQuantity;   ///< Amount already executed through trades (e.g., 30 shares filled, 70 remaining)
	std::string symbol;        ///< Stock/asset symbol (e.g., "AAPL", "GOOG")
	OrderSide side;            ///< BUY or SELL
	OrderType type;            ///< LIMIT (specific price) or MARKET (any price)
	TimeInForce tif = TimeInForce::GTC; ///< GTC, IOC or FOK
};