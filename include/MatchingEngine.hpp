#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <chrono>
#include "OrderBook.hpp"
#include "utils.hpp"

/**
 * @brief Snapshot of order book price levels
 */
struct BookLevel {
	uint64_t price;     // price in cents
	uint32_t quantity;  // total unfilled quantity at this price
	uint32_t orders;    // number of resting orders at this price
};

struct OrderBookSnapshot {
	std::string symbol;
	std::vector<BookLevel> bids;  // best (highest) first
	std::vector<BookLevel> asks;  // best (lowest) first
};

/**
 * @brief Central matching engine that manages order books for multiple trading symbols
 * 
 * The MatchingEngine is responsible for:
 * - Managing separate OrderBooks for each trading symbol (e.g., "AAPL", "GOOG", "TSLA")
 * - Processing and matching incoming orders
 * - Tracking all executed trades
 * - Providing order cancellation and modification capabilities
 * 
 * Architecture:
 * - Uses a two-level structure:
 *   1. Symbol level: Maps trading symbols to their respective OrderBooks
 *   2. OrderBook level: Each OrderBook maintains price-time priority queues
 * 
 * @example
 * MatchingEngine engine;
 * Order buy = {1, 10000, 0, 100, 0, "AAPL", OrderSide::BUY, OrderType::LIMIT};
 * auto trades = engine.submitOrder(buy);  // Submit and match order
 * engine.cancelOrder(1, "AAPL");          // Cancel order by ID
 */
class MatchingEngine {

	private:
		/**
		 * @brief Maps trading symbols to their respective order books
		 * 
		 * Each symbol (e.g., "AAPL", "GOOG") has its own OrderBook containing
		 * all active buy and sell orders for that symbol. This allows efficient
		 * O(1) lookup of the relevant order book when processing orders.
		 * 
		 * Key: Trading symbol (string)
		 * Value: OrderBook containing all orders for that symbol
		 */
		std::unordered_map<std::string, OrderBook> _orderBooks;
		
		/**
		 * @brief History of all executed trades across all symbols
		 */
		std::vector<Trade> _trades;
		
		/**
		 * @brief Counter for generating unique trade IDs
		 */
		uint64_t _nextTradeId;
		uint64_t _lastOrderId;  ///< Highest order ID seen, used to assign new IDs

		/**
		 * @brief Core matching logic for a single order against an order book
		 * 
		 * @param order The incoming order to match
		 * @param book The order book to match against
		 * @return Vector of trades generated from matching
		 */
		std::vector<Trade> matchOrder(Order& order, OrderBook& book);
		uint64_t fillableQuantity(const Order& order, const OrderBook& book) const;
		uint64_t GetCurrentTimeStamp() const;

		
	public:
		/**
		 * @brief Construct a new Matching Engine
		 */
		MatchingEngine();
		
		/**
		 * @brief Submit an order for matching and add to appropriate order book
		 * 
		 * Attempts to match the order against existing orders in the symbol's
		 * order book. Any unfilled portion is added to the book.
		 * 
		 * @param order The order to submit
		 * @return Vector of trades generated from matching this order
		 */
		std::vector<Trade> submitOrder(Order order);
		
		/**
		 * @brief Cancel an existing order from the order book
		 * 
		 * Removes an order that was previously added to the order book.
		 * Uses the symbol to find the correct order book, then the orderId
		 * to locate and remove the specific order.
		 * 
		 * @param orderId The unique identifier of the order to cancel
		 * @param symbol The trading symbol (e.g., "AAPL") containing the order
		 * @note Silently ignores if the symbol or order doesn't exist
		 */
		/** @return true if the order was resting and has been cancelled */
		bool cancelOrder (uint64_t orderId, const std::string& symbol);

		/** @return a new order ID, higher than any ID the engine has seen */
		uint64_t nextOrderId();

		/** @return true if an order with this ID is resting in any book */
		bool hasRestingOrder(uint64_t orderId) const;

		/** @brief Remove every resting order for one symbol (its trades are kept) */
		void resetBook(const std::string& symbol);
		
		/**
		 * @brief Display the current state of an order book for a symbol
		 * 
		 * @param symbol The trading symbol to display
		 */
		void displayOrderBook(const std::string& symbol, int rankNum) const;
		
		/**
		 * @brief Get the complete trade history
		 * 
		 * @return Reference to vector of all executed trades
		 */
		const std::vector<Trade>& getTrades() const;
		
		/**
		 * @brief Get a snapshot of the order book for a symbol
		 * 
		 * @param symbol The trading symbol to get snapshot for
		 * @return OrderBookSnapshot containing aggregated price levels
		 */
		OrderBookSnapshot getOrderBookSnapshot(const std::string& symbol) const;
};