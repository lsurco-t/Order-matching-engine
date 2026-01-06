/**
 * @file api_server.cpp
 * @brief REST API server for the Order Matching Engine
 * @details Provides HTTP endpoints for submitting orders, retrieving trades,
 *          viewing order books, and canceling orders. Uses cpp-httplib for HTTP
 *          and nlohmann/json for JSON serialization.
 * 
 * Endpoints:
 * - POST   /api/orders           - Submit a new order
 * - GET    /api/trades            - Get trade history (optional symbol filter)
 * - GET    /api/orderbook/:symbol - Get order book snapshot for a symbol
 * - DELETE /api/orders/:orderId   - Cancel an order
 * - GET    /api/health            - Health check
 */

#include <iostream>
#include <string>
#include <memory>
#include <sstream>
#include "httplib.h"
#include "json.hpp"
#include "MatchingEngine.hpp"
#include "utils.hpp"

using json = nlohmann::json;
using namespace httplib;

/// Global matching engine instance
MatchingEngine engine;

/**
 * @brief Convert Order struct to JSON object
 * @param order The order to convert
 * @return JSON representation of the order
 */
json orderToJson(const Order& order) {
    json j;
    j["orderId"] = order.orderId;
    j["symbol"] = order.symbol;
    j["side"] = (order.side == OrderSide::BUY ? "BUY" : "SELL");
    j["type"] = (order.type == OrderType::LIMIT ? "LIMIT" : "MARKET");
    j["price"] = utils::toDisplayPrice(order.price);
    j["quantity"] = order.quantity;
    j["timestamp"] = order.timestamp;
    return j;
}

/**
 * @brief Convert Trade struct to JSON object
 * @param trade The trade to convert
 * @return JSON representation of the trade
 */
json tradeToJson(const Trade& trade) {
    json j;
    j["tradeId"] = trade.tradeId;
    j["symbol"] = trade.symbol;
    j["buyOrderId"] = trade.buyOrderId;
    j["sellOrderId"] = trade.sellOrderId;
    j["price"] = utils::toDisplayPrice(trade.price);
    j["quantity"] = trade.quantity;
    j["timestamp"] = trade.timestamp;
    return j;
}

/**
 * @brief Convert order book snapshot to JSON object
 * @param symbol The trading symbol
 * @return JSON representation with bids and asks arrays
 */
json orderbookToJson(const std::string& symbol) {
    auto snapshot = engine.getOrderBookSnapshot(symbol);
    
    json bids = json::array();
    for (const auto& level : snapshot.bids) {
        json priceLevel;
        priceLevel["price"] = utils::toDisplayPrice(level.first);
        priceLevel["quantity"] = level.second;
        bids.push_back(priceLevel);
    }
    
    json asks = json::array();
    for (const auto& level : snapshot.asks) {
        json priceLevel;
        priceLevel["price"] = utils::toDisplayPrice(level.first);
        priceLevel["quantity"] = level.second;
        asks.push_back(priceLevel);
    }
    
    json j;
    j["symbol"] = symbol;
    j["bids"] = bids;
    j["asks"] = asks;
    return j;
}

/**
 * @brief Main entry point for the API server
 * @return 0 on success
 * @details Starts an HTTP server on port 8080 with CORS enabled.
 *          Registers endpoints for order management and data retrieval.
 */
int main() {
    Server svr;
    
    // Enable CORS
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });
    
    // Handle OPTIONS requests for CORS
    svr.Options(".*", [](const Request&, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.status = 204;
    });
    
    // POST /api/orders - Submit a new order
    svr.Post("/api/orders", [](const Request& req, Response& res) {
        try {
            auto j = json::parse(req.body);
            
            Order order;
            order.orderId = j.value("orderId", 0ULL);
            order.symbol = j.value("symbol", "");
            
            std::string sideStr = j.value("side", "");
            order.side = (sideStr == "BUY") ? OrderSide::BUY : OrderSide::SELL;
            
            std::string typeStr = j.value("type", "");
            order.type = (typeStr == "LIMIT") ? OrderType::LIMIT : OrderType::MARKET;
            
            order.price = utils::toCents(j.value("price", 0.0));
            order.quantity = j.value("quantity", 0U);
            order.filledQuantity = 0;
            
            // Generate timestamp
            auto now = std::chrono::high_resolution_clock::now();
            order.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()
            ).count();
            
            // Validate order
            if (order.orderId == 0 || order.symbol.empty() || order.quantity <= 0) {
                res.status = 400;
                res.set_content("{\"error\":\"Invalid order parameters\"}", "application/json");
                return;
            }
            
            if (order.type == OrderType::LIMIT && order.price <= 0) {
                res.status = 400;
                res.set_content("{\"error\":\"LIMIT orders must have a positive price\"}", "application/json");
                return;
            }
            
            // Submit order
            auto trades = engine.submitOrder(order);
            
            json response;
            response["success"] = true;
            response["order"] = orderToJson(order);
            response["tradesExecuted"] = trades.size();
            response["message"] = "Order submitted successfully";
            
            res.set_content(response.dump(), "application/json");
            std::cout << "Order submitted: " << order.orderId << " - " << order.symbol << std::endl;
            
        } catch (const std::exception& e) {
            res.status = 500;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });
    
    // GET /api/trades?symbol=AAPL&limit=50
    svr.Get("/api/trades", [](const Request& req, Response& res) {
        try {
            std::string symbol = req.get_param_value("symbol");
            int limit = 50;
            
            if (req.has_param("limit")) {
                limit = std::stoi(req.get_param_value("limit"));
            }
            
            auto allTrades = engine.getTrades();
            
            // Filter by symbol if provided and get last 'limit' trades
            json trades = json::array();
            int count = 0;
            for (auto it = allTrades.rbegin(); it != allTrades.rend() && count < limit; ++it) {
                if (symbol.empty() || it->symbol == symbol) {
                    trades.push_back(tradeToJson(*it));
                    count++;
                }
            }
            
            json response;
            response["symbol"] = symbol;
            response["trades"] = trades;
            response["total"] = allTrades.size();
            
            res.set_content(response.dump(), "application/json");
            
        } catch (const std::exception& e) {
            res.status = 500;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });
    
    // GET /api/orderbook/:symbol
    svr.Get(R"(/api/orderbook/([A-Z]+))", [](const Request& req, Response& res) {
        try {
            std::string symbol = req.matches[1];
            json orderbook = orderbookToJson(symbol);
            res.set_content(orderbook.dump(), "application/json");
            
        } catch (const std::exception& e) {
            res.status = 500;
            json error = {{"error", e.what()}};
            res.set_content(error.dump(), "application/json");
        }
    });
    
    // DELETE /api/orders/:orderId?symbol=AAPL
    svr.Delete(R"(/api/orders/([0-9]+))", [](const Request& req, Response& res) {
        try {
            uint64_t orderId = std::stoull(req.matches[1]);
            std::string symbol = req.get_param_value("symbol");
            
            if (symbol.empty()) {
                res.status = 400;
                res.set_content("{\"error\":\"Symbol parameter required\"}", "application/json");
                return;
            }
            
            engine.cancelOrder(orderId, symbol);
            
            json response;
            response["success"] = true;
            response["orderId"] = orderId;
            response["symbol"] = symbol;
            response["message"] = "Order cancelled successfully";
            
            res.set_content(response.dump(), "application/json");
            std::cout << "Cancelled order: " << orderId << " (" << symbol << ")" << std::endl;
            
        } catch (const std::exception& e) {
            res.status = 500;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });
    
    // GET /api/health - Health check
    svr.Get("/api/health", [](const Request&, Response& res) {
        json response;
        response["status"] = "ok";
        response["message"] = "Matching engine API is running";
        res.set_content(response.dump(), "application/json");
    });
    
    std::cout << "Starting API server on http://localhost:8080" << std::endl;
    std::cout << "Press Ctrl+C to stop the server" << std::endl;
    
    svr.listen("0.0.0.0", 8080);
    
    return 0;
}
