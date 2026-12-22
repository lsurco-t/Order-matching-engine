#pragma once
#include <unordered_map>
#include <map>
#include <list>
#include <chrono>
#include <vector>
#include <iostream>
#include <iomanip>
#include "order.hpp"
#include "trade.hpp"
#include "utils.hpp"

/**
 * @brief Maintains buy and sell orders organized by price-time priority
 * 
 * The OrderBook is a fundamental data structure that stores all active orders
 * for a single trading symbol. It maintains two sides:
 * - BID side: Buy orders sorted by price (highest first)
 * - ASK side: Sell orders sorted by price (lowest first)
 * 
 * Within each price level, orders are maintained in FIFO (First-In-First-Out)
 * order to enforce time priority.
 * 
 * @note This class does NOT perform matching logic. It's a pure data structure
 *       used by the MatchingEngine class.
 * 
 * @example
 * OrderBook book;
 * Order buyOrder = {1001, 5010, 0, 100, 0, "AAPL", OrderSide::BUY, OrderType::LIMIT};
 * book.addOrder(buyOrder);
 * uint64_t bestBid = book.getBestBid();  // Returns 5010 ($50.10)
 */
class OrderBook {
	private:
		/**
		 * @brief Stores the location of an order in the order book
		 * 
		 * Used for O(1) order cancellation. Maps order ID to its location
		 * in the price level. A std::list keeps this iterator valid while
		 * other orders are added to or removed from the same level.
		 */
		struct OrderLocation {
			uint64_t priceLevel;                    ///< Price level where order resides
			std::list<Order>::iterator orderIter;  ///< Iterator to order in its price level
		};

		std::map<uint64_t, std::list<Order>, std::greater<uint64_t>> _bids;  ///< Buy orders (sorted high to low)
		std::map<uint64_t, std::list<Order>> _asks;                          ///< Sell orders (sorted low to high)
		std::unordered_map<uint64_t, OrderLocation> _orderLookup;             ///< Fast order lookup by ID

		/**
		 * @brief Get current timestamp in nanoseconds
		 * @return Nanoseconds since epoch
		 */
		uint64_t GetCurrentTimeStamp() const;

	public:
		/**
		 * @brief Add an order to the order book
		 * 
		 * Automatically assigns timestamp and adds to appropriate side (bid/ask)
		 * at the specified price level. Maintains FIFO order within price level.
		 * 
		 * @param order Order to add (timestamp will be overwritten)
		 * @note Does NOT perform matching. Just stores the order.
		 */
		void addOrder(Order order);
		
		/**
		 * @brief Cancel an order by ID
		 * 
		 * Removes order from the book in O(1) time using the lookup map.
		 * If the price level becomes empty after removal, the price level is deleted.
		 * 
		 * @param orderId Unique order identifier
		 * @return true if the order was resting and has been removed
		 */
		bool cancelOrder(const uint64_t orderId);

		/**
		 * @brief Forget a resting order that the matching engine fully filled
		 *
		 * The engine pops filled orders off a price level itself; this drops the
		 * order from the lookup map so a later cancel can't reach a stale iterator.
		 */
		void forgetOrder(uint64_t orderId);

		/** @return true if an order with this ID is resting in the book */
		bool hasOrder(uint64_t orderId) const;

		/** @brief Remove every resting order from both sides */
		void clear();
		
		/**
		 * @brief Modify the quantity of an existing order
		 * 
		 * Updates the total quantity while respecting already-filled amount.
		 * If new quantity makes order fully filled, removes it from book.
		 * 
		 * @param orderId Order to modify
		 * @param newQuantity New total quantity (must be >= filledQuantity)
		 * @note Silently fails if newQuantity < filledQuantity or order not found
		 */
		void modifyOrder(uint64_t orderId, uint32_t newQuantity);
		
		/**
		 * @brief Get the highest bid price
		 * @return Best bid price in cents, or 0 if no bids exist
		 */
		uint64_t getBestBid() const;
		
		/**
		 * @brief Get the lowest ask price
		 * @return Best ask price in cents, or 0 if no asks exist
		 */
		uint64_t getBestAsk() const;
		
		/**
		 * @brief Calculate the bid-ask spread
		 * @return Spread in cents (bestAsk - bestBid), or 0 if either side empty
		 */
		uint64_t getSpread() const;

		void display(const std::string& symbol, OrderSide side, int rankingNum) const;

		/**
		 * @brief Get mutable reference to bids for matching engine
		 * @return Reference to bid side map
		 */
		std::map<uint64_t, std::list<Order>, std::greater<uint64_t>>& getBids();

		/**
		 * @brief Get mutable reference to asks for matching engine
		 * @return Reference to ask side map
		 */
		std::map<uint64_t, std::list<Order>>& getAsks();

	/**
	 * @brief Get const reference to bids for read-only access
	 * @return Const reference to bid side map
	 */
	const std::map<uint64_t, std::list<Order>, std::greater<uint64_t>>& getBids() const;

	/**
	 * @brief Get const reference to asks for read-only access
	 * @return Const reference to ask side map
	 */
	const std::map<uint64_t, std::list<Order>>& getAsks() const;
};
