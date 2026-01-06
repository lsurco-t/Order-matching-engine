/**
 * @file main.cpp
 * @brief Test suite for the Order Matching Engine
 * @details Provides comprehensive test scenarios including basic matching, partial fills,
 *          price-time priority, market orders, cancellations, and multiple symbols.
 */

#include "MatchingEngine.hpp"
#include "utils.hpp"
#include "order.hpp"
#include <iostream>
#include <iomanip>

using namespace utils;

/**
 * @brief Print a single trade to console
 * @param trade The trade to display
 */
void printTrade(const Trade& trade) {
	std::cout << "  ✓ TRADE #" << trade.tradeId
	          << " | BUY:" << trade.buyOrderId
	          << " | SELL:" << trade.sellOrderId
	          << " | Price: $" << std::fixed << std::setprecision(2) << toDisplayPrice(trade.price)
	          << " | Qty: " << trade.quantity
	          << " | Symbol: " << trade.symbol << "\n";
}

/**
 * @brief Print all trades from an order submission
 * @param trades Vector of trades to display
 */
void printTrades(const std::vector<Trade>& trades) {
	if (trades.empty()) {
		std::cout << "  No trades executed (order added to book)\n";
	} else {
		std::cout << "  Executed " << trades.size() << " trade(s):\n";
		for (const auto& trade : trades) {
			printTrade(trade);
		}
	}
}

/**
 * @brief Print order submission details
 * @param order The order being submitted
 */
void printOrderSubmission(const Order& order) {
	std::cout << "\n→ Submitting " << (order.side == OrderSide::BUY ? "BUY" : "SELL")
	          << " order #" << order.orderId
	          << " | " << order.symbol
	          << " | Qty: " << order.quantity;
	
	if (order.type == OrderType::LIMIT) {
		std::cout << " | Limit: $" << std::fixed << std::setprecision(2) << toDisplayPrice(order.price);
	} else {
		std::cout << " | MARKET";
	}
	std::cout << "\n";
}

/**
 * @brief Test basic matching with exact price match
 * @param engine Reference to the matching engine
 * @details Tests simple BUY and SELL orders at the same price
 */
void testBasicMatching(MatchingEngine& engine) {
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST 1: Basic Matching (Exact Match)\n";
	std::cout << std::string(60, '=') << "\n";
	
	Order buy = {1001, toCents(50.00), 0, 100, 0, "AAPL", OrderSide::BUY, OrderType::LIMIT};
	Order sell = {2001, toCents(50.00), 0, 100, 0, "AAPL", OrderSide::SELL, OrderType::LIMIT};
	
	printOrderSubmission(buy);
	auto trades1 = engine.submitOrder(buy);
	printTrades(trades1);
	
	printOrderSubmission(sell);
	auto trades2 = engine.submitOrder(sell);
	printTrades(trades2);
	
	engine.displayOrderBook("AAPL", 5);
}

// Test 2: Partial fills
void testPartialFills(MatchingEngine& engine) {
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST 2: Partial Fills\n";
	std::cout << std::string(60, '=') << "\n";
	
	Order buy = {1002, toCents(51.00), 0, 500, 0, "TSLA", OrderSide::BUY, OrderType::LIMIT};
	Order sell1 = {2002, toCents(51.00), 0, 200, 0, "TSLA", OrderSide::SELL, OrderType::LIMIT};
	Order sell2 = {2003, toCents(51.00), 0, 200, 0, "TSLA", OrderSide::SELL, OrderType::LIMIT};
	
	printOrderSubmission(buy);
	auto trades1 = engine.submitOrder(buy);
	printTrades(trades1);
	
	printOrderSubmission(sell1);
	auto trades2 = engine.submitOrder(sell1);
	printTrades(trades2);
	
	printOrderSubmission(sell2);
	auto trades3 = engine.submitOrder(sell2);
	printTrades(trades3);
	
	std::cout << "\nExpected: Buy order partially filled (400/500), 100 remains in book\n";
	engine.displayOrderBook("TSLA", 5);
}

// Test 3: Price-time priority
void testPriceTimePriority(MatchingEngine& engine) {
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST 3: Price-Time Priority\n";
	std::cout << std::string(60, '=') << "\n";
	
	Order buy1 = {1003, toCents(100.00), 0, 100, 0, "GOOGL", OrderSide::BUY, OrderType::LIMIT};
	Order buy2 = {1004, toCents(100.00), 0, 100, 0, "GOOGL", OrderSide::BUY, OrderType::LIMIT};
	Order sell = {2004, toCents(100.00), 0, 150, 0, "GOOGL", OrderSide::SELL, OrderType::LIMIT};
	
	printOrderSubmission(buy1);
	engine.submitOrder(buy1);
	
	printOrderSubmission(buy2);
	engine.submitOrder(buy2);
	
	std::cout << "\nBook state before sell order:\n";
	engine.displayOrderBook("GOOGL", 5);
	
	printOrderSubmission(sell);
	auto trades = engine.submitOrder(sell);
	printTrades(trades);
	
	std::cout << "\nExpected: Buy #1 fills completely (100), Buy #2 fills partially (50)\n";
	engine.displayOrderBook("GOOGL", 5);
}

// Test 4: Market order
void testMarketOrder(MatchingEngine& engine) {
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST 4: Market Orders\n";
	std::cout << std::string(60, '=') << "\n";
	
	Order sell1 = {2005, toCents(75.10), 0, 50, 0, "MSFT", OrderSide::SELL, OrderType::LIMIT};
	Order sell2 = {2006, toCents(75.20), 0, 50, 0, "MSFT", OrderSide::SELL, OrderType::LIMIT};
	Order sell3 = {2007, toCents(75.30), 0, 50, 0, "MSFT", OrderSide::SELL, OrderType::LIMIT};
	
	printOrderSubmission(sell1);
	engine.submitOrder(sell1);
	printOrderSubmission(sell2);
	engine.submitOrder(sell2);
	printOrderSubmission(sell3);
	engine.submitOrder(sell3);
	
	std::cout << "\nBook state:\n";
	engine.displayOrderBook("MSFT", 5);
	
	Order marketBuy = {1005, 0, 0, 120, 0, "MSFT", OrderSide::BUY, OrderType::MARKET};
	printOrderSubmission(marketBuy);
	auto trades = engine.submitOrder(marketBuy);
	printTrades(trades);
	
	std::cout << "\nExpected: Market buy matches across price levels (50@75.10, 50@75.20, 20@75.30)\n";
	engine.displayOrderBook("MSFT", 5);
}

// Test 5: Cancel order
void testCancelOrder(MatchingEngine& engine) {
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST 5: Cancel Order\n";
	std::cout << std::string(60, '=') << "\n";
	
	Order buy = {1006, toCents(200.00), 0, 100, 0, "NVDA", OrderSide::BUY, OrderType::LIMIT};
	
	printOrderSubmission(buy);
	engine.submitOrder(buy);
	
	std::cout << "\nBook before cancel:\n";
	engine.displayOrderBook("NVDA", 5);
	
	std::cout << "\n→ Cancelling order #1006\n";
	engine.cancelOrder(1006, "NVDA");
	
	std::cout << "\nBook after cancel:\n";
	engine.displayOrderBook("NVDA", 5);
}

// Test 6: Multiple symbols
void testMultipleSymbols(MatchingEngine& engine) {
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST 6: Multiple Symbols\n";
	std::cout << std::string(60, '=') << "\n";
	
	Order buy1 = {1007, toCents(150.00), 0, 100, 0, "AMZN", OrderSide::BUY, OrderType::LIMIT};
	Order buy2 = {1008, toCents(250.00), 0, 50, 0, "META", OrderSide::BUY, OrderType::LIMIT};
	
	printOrderSubmission(buy1);
	engine.submitOrder(buy1);
	
	printOrderSubmission(buy2);
	engine.submitOrder(buy2);
	
	std::cout << "\nAMZN Order Book:\n";
	engine.displayOrderBook("AMZN", 5);
	
	std::cout << "\nMETA Order Book:\n";
	engine.displayOrderBook("META", 5);
}

void testSpreadDisplay(MatchingEngine& engine) {
    // Create gap between bid and ask
    Order bid = {1, toCents(49.90), 0, 100, 0, "AAPL", OrderSide::BUY, OrderType::LIMIT};
    Order ask = {2, toCents(50.10), 0, 100, 0, "AAPL", OrderSide::SELL, OrderType::LIMIT};
    
    engine.submitOrder(bid);  // Add to bids
    engine.submitOrder(ask);  // Add to asks (won't match - price gap)
    
    engine.displayOrderBook("AAPL", 5);
    // Spread: $50.10 - $49.90 = $0.20 ✓
} 

// Main test runner
int main(int argc, char **argv){
	(void)argc;
	(void)argv;
	
	std::cout << "\n";
	std::cout << "╔════════════════════════════════════════════════════════════╗\n";
	std::cout << "║         ORDER MATCHING ENGINE - TEST SUITE                 ║\n";
	std::cout << "╚════════════════════════════════════════════════════════════╝\n";
	
	MatchingEngine engine;
	
	// Run all tests
	testBasicMatching(engine);
	testPartialFills(engine);
	testPriceTimePriority(engine);
	testMarketOrder(engine);
	testCancelOrder(engine);
	testMultipleSymbols(engine);
	testSpreadDisplay(engine);
	
	// Summary
	std::cout << "\n" << std::string(60, '=') << "\n";
	std::cout << "TEST SUMMARY\n";
	std::cout << std::string(60, '=') << "\n";
	
	const auto& allTrades = engine.getTrades();
	std::cout << "Total trades executed: " << allTrades.size() << "\n\n";
	
	std::cout << "All trades:\n";
	for (const auto& trade : allTrades) {
		printTrade(trade);
	}
	
	std::cout << "\n✓ All tests completed!\n\n";
	
	return SUCCESS;
}