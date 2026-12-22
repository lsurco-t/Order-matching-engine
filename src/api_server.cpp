/**
 * @file api_server.cpp
 * @brief REST API server for the Order Matching Engine
 * @details Provides HTTP endpoints for submitting orders, retrieving trades,
 *          viewing and resetting order books, cancelling orders and running a
 *          latency benchmark. Uses cpp-httplib for HTTP and nlohmann/json for
 *          JSON serialization.
 *
 * Endpoints:
 * - POST   /api/orders             - Submit a new order (LIMIT/MARKET, GTC/IOC/FOK)
 * - DELETE /api/orders/:orderId    - Cancel a resting order (?symbol=AAPL)
 * - GET    /api/trades             - Trade history (optional ?symbol= and ?limit=)
 * - GET    /api/orderbook/:symbol  - Order book snapshot with order counts per level
 * - DELETE /api/orderbook/:symbol  - Remove every resting order for a symbol
 * - POST   /api/benchmark          - Time a synthetic order flow on a separate engine
 * - GET    /api/health             - Health check
 *
 * cpp-httplib serves requests from a thread pool, so every call into the shared
 * engine holds engineMutex.
 */

#include <iostream>
#include <mutex>
#include <regex>
#include <string>
#include "httplib.h"
#include "json.hpp"
#include "MatchingEngine.hpp"
#include "Benchmark.hpp"
#include "utils.hpp"

using json = nlohmann::json;
using namespace httplib;

namespace {

MatchingEngine engine;
std::mutex engineMutex;
std::mutex benchmarkMutex;  // one benchmark at a time, so runs don't skew each other

constexpr size_t MAX_BENCHMARK_OPERATIONS = 200000;

const char* sideName(OrderSide side) {
    return side == OrderSide::BUY ? "BUY" : "SELL";
}

const char* tifName(TimeInForce tif) {
    switch (tif) {
        case TimeInForce::IOC: return "IOC";
        case TimeInForce::FOK: return "FOK";
        default: return "GTC";
    }
}

void sendError(Response& res, int status, const std::string& message) {
    res.status = status;
    res.set_content(json{{"error", message}}.dump(), "application/json");
}

bool isValidSymbol(const std::string& symbol) {
    static const std::regex pattern("^[A-Z]{1,10}$");
    return std::regex_match(symbol, pattern);
}

json orderToJson(const Order& order) {
    json j;
    j["orderId"] = order.orderId;
    j["symbol"] = order.symbol;
    j["side"] = sideName(order.side);
    j["type"] = (order.type == OrderType::LIMIT ? "LIMIT" : "MARKET");
    j["timeInForce"] = tifName(order.tif);
    j["price"] = utils::toDisplayPrice(order.price);
    j["quantity"] = order.quantity;
    j["timestamp"] = order.timestamp;
    return j;
}

json tradeToJson(const Trade& trade) {
    json j;
    j["tradeId"] = trade.tradeId;
    j["symbol"] = trade.symbol;
    j["buyOrderId"] = trade.buyOrderId;
    j["sellOrderId"] = trade.sellOrderId;
    j["aggressor"] = sideName(trade.aggressor);
    j["price"] = utils::toDisplayPrice(trade.price);
    j["quantity"] = trade.quantity;
    j["timestamp"] = trade.timestamp;
    return j;
}

json levelsToJson(const std::vector<BookLevel>& levels) {
    json out = json::array();
    for (const auto& level : levels) {
        out.push_back({
            {"price", utils::toDisplayPrice(level.price)},
            {"quantity", level.quantity},
            {"orders", level.orders},
        });
    }
    return out;
}

json orderbookToJson(const std::string& symbol) {
    auto snapshot = engine.getOrderBookSnapshot(symbol);
    json j;
    j["symbol"] = symbol;
    j["bids"] = levelsToJson(snapshot.bids);
    j["asks"] = levelsToJson(snapshot.asks);
    return j;
}

json benchmarkToJson(const BenchmarkResult& r) {
    json histogram = json::array();
    for (const auto& bucket : r.histogram) {
        histogram.push_back({{"label", bucket.label}, {"upperNs", bucket.upperNs}, {"count", bucket.count}});
    }
    return {
        {"operations", r.operations},
        {"limitOrders", r.limitOrders},
        {"marketOrders", r.marketOrders},
        {"cancels", r.cancels},
        {"trades", r.trades},
        {"submittedQuantity", r.submittedQty},
        {"filledQuantity", r.filledQty},
        {"fillRatio", r.submittedQty ? static_cast<double>(r.filledQty) / static_cast<double>(r.submittedQty) : 0.0},
        {"elapsedMs", r.elapsedMs},
        {"throughputPerSec", r.throughputPerSec},
        {"meanNs", r.meanNs},
        {"p50Ns", r.p50Ns},
        {"p99Ns", r.p99Ns},
        {"p999Ns", r.p999Ns},
        {"maxNs", r.maxNs},
        {"histogram", histogram},
    };
}

}  // namespace

/**
 * @brief Main entry point for the API server
 * @details Starts an HTTP server on port 8080. Proxied through Next.js to avoid CORS.
 */
int main() {
    Server svr;

    svr.Post("/api/orders", [](const Request& req, Response& res) {
        try {
            auto j = json::parse(req.body);

            Order order{};
            order.orderId = j.value("orderId", 0ULL);
            order.symbol = j.value("symbol", "");

            std::string sideStr = j.value("side", "");
            std::string typeStr = j.value("type", "");
            std::string tifStr = j.value("timeInForce", "GTC");

            if (!isValidSymbol(order.symbol)) {
                return sendError(res, 400, "symbol must be 1-10 capital letters");
            }
            if (sideStr != "BUY" && sideStr != "SELL") {
                return sendError(res, 400, "side must be BUY or SELL");
            }
            if (typeStr != "LIMIT" && typeStr != "MARKET") {
                return sendError(res, 400, "type must be LIMIT or MARKET");
            }
            if (tifStr != "GTC" && tifStr != "IOC" && tifStr != "FOK") {
                return sendError(res, 400, "timeInForce must be GTC, IOC or FOK");
            }
            order.side = (sideStr == "BUY") ? OrderSide::BUY : OrderSide::SELL;
            order.type = (typeStr == "LIMIT") ? OrderType::LIMIT : OrderType::MARKET;
            order.tif = tifStr == "IOC" ? TimeInForce::IOC : tifStr == "FOK" ? TimeInForce::FOK : TimeInForce::GTC;

            double price = j.value("price", 0.0);
            int64_t quantity = j.value("quantity", 0LL);
            if (quantity <= 0 || quantity > 1000000000) {
                return sendError(res, 400, "quantity must be a whole number above 0");
            }
            if (order.type == OrderType::LIMIT && !(price > 0)) {
                return sendError(res, 400, "LIMIT orders must have a positive price");
            }
            order.quantity = static_cast<uint32_t>(quantity);
            order.price = order.type == OrderType::LIMIT ? utils::toCents(price) : 0;
            order.filledQuantity = 0;

            auto now = std::chrono::high_resolution_clock::now();
            order.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch()
            ).count();

            std::vector<Trade> trades;
            {
                std::lock_guard<std::mutex> lock(engineMutex);
                if (order.orderId == 0) {
                    order.orderId = engine.nextOrderId();
                } else if (engine.hasRestingOrder(order.orderId)) {
                    return sendError(res, 409, "an order with this orderId is already resting in the book");
                }
                trades = engine.submitOrder(order);
            }

            uint64_t filled = 0;
            json tradesJson = json::array();
            for (const auto& trade : trades) {
                filled += trade.quantity;
                tradesJson.push_back(tradeToJson(trade));
            }
            uint64_t remaining = order.quantity - filled;
            bool rests = order.type == OrderType::LIMIT && order.tif == TimeInForce::GTC;

            std::string status;
            if (filled == order.quantity) {
                status = "FILLED";
            } else if (order.tif == TimeInForce::FOK) {
                status = "KILLED";
            } else if (rests) {
                status = filled > 0 ? "PARTIALLY_FILLED" : "RESTING";
            } else {
                status = filled > 0 ? "PARTIALLY_FILLED" : "CANCELLED";
            }

            json response;
            response["success"] = true;
            response["order"] = orderToJson(order);
            response["status"] = status;
            response["tradesExecuted"] = trades.size();
            response["trades"] = tradesJson;
            response["filledQuantity"] = filled;
            response["restingQuantity"] = rests ? remaining : 0;
            response["cancelledQuantity"] = rests ? 0 : remaining;
            response["message"] = "Order submitted successfully";

            res.set_content(response.dump(), "application/json");
            std::cout << "Order submitted: " << order.orderId << " - " << order.symbol << " (" << status << ")" << std::endl;

        } catch (const json::exception& e) {
            sendError(res, 400, std::string("invalid JSON: ") + e.what());
        } catch (const std::exception& e) {
            sendError(res, 500, e.what());
        }
    });

    svr.Get("/api/trades", [](const Request& req, Response& res) {
        try {
            std::string symbol = req.get_param_value("symbol");
            int limit = 50;
            if (req.has_param("limit")) {
                limit = std::clamp(std::stoi(req.get_param_value("limit")), 1, 1000);
            }

            json trades = json::array();
            size_t total = 0;
            double notional = 0;
            {
                std::lock_guard<std::mutex> lock(engineMutex);
                const auto& allTrades = engine.getTrades();
                for (auto it = allTrades.rbegin(); it != allTrades.rend(); ++it) {
                    if (!symbol.empty() && it->symbol != symbol) {
                        continue;
                    }
                    ++total;
                    notional += utils::toDisplayPrice(it->price) * it->quantity;
                    if (static_cast<int>(trades.size()) < limit) {
                        trades.push_back(tradeToJson(*it));
                    }
                }
            }

            json response;
            response["symbol"] = symbol;
            response["trades"] = trades;
            response["total"] = total;          // trades for this symbol (all symbols if none given)
            response["notional"] = notional;    // traded value in dollars for the same set
            res.set_content(response.dump(), "application/json");

        } catch (const std::exception& e) {
            sendError(res, 400, e.what());
        }
    });

    svr.Get(R"(/api/orderbook/([A-Z]+))", [](const Request& req, Response& res) {
        try {
            std::string symbol = req.matches[1];
            json orderbook;
            {
                std::lock_guard<std::mutex> lock(engineMutex);
                orderbook = orderbookToJson(symbol);
            }
            res.set_content(orderbook.dump(), "application/json");
        } catch (const std::exception& e) {
            sendError(res, 500, e.what());
        }
    });

    svr.Delete(R"(/api/orderbook/([A-Z]+))", [](const Request& req, Response& res) {
        std::string symbol = req.matches[1];
        {
            std::lock_guard<std::mutex> lock(engineMutex);
            engine.resetBook(symbol);
        }
        res.set_content(json{{"success", true}, {"symbol", symbol}, {"message", "Order book cleared"}}.dump(), "application/json");
        std::cout << "Cleared order book: " << symbol << std::endl;
    });

    svr.Delete(R"(/api/orders/([0-9]+))", [](const Request& req, Response& res) {
        try {
            uint64_t orderId = std::stoull(req.matches[1]);
            std::string symbol = req.get_param_value("symbol");

            if (symbol.empty()) {
                return sendError(res, 400, "Symbol parameter required");
            }

            bool cancelled;
            {
                std::lock_guard<std::mutex> lock(engineMutex);
                cancelled = engine.cancelOrder(orderId, symbol);
            }
            if (!cancelled) {
                return sendError(res, 404, "No resting order with this ID for this symbol");
            }

            json response;
            response["success"] = true;
            response["orderId"] = orderId;
            response["symbol"] = symbol;
            response["message"] = "Order cancelled successfully";
            res.set_content(response.dump(), "application/json");
            std::cout << "Cancelled order: " << orderId << " (" << symbol << ")" << std::endl;

        } catch (const std::exception& e) {
            sendError(res, 500, e.what());
        }
    });

    svr.Post("/api/benchmark", [](const Request& req, Response& res) {
        try {
            json body = req.body.empty() ? json::object() : json::parse(req.body);
            int64_t operations = body.value("operations", 1000LL);
            if (operations < 1 || operations > static_cast<int64_t>(MAX_BENCHMARK_OPERATIONS)) {
                return sendError(res, 400, "operations must be between 1 and 200000");
            }
            uint64_t seed = body.value("seed", 42ULL);

            BenchmarkResult result;
            {
                std::lock_guard<std::mutex> lock(benchmarkMutex);
                result = runBenchmark(static_cast<size_t>(operations), seed);
            }
            res.set_content(benchmarkToJson(result).dump(), "application/json");
            std::cout << "Benchmark: " << operations << " operations in " << result.elapsedMs << " ms" << std::endl;

        } catch (const json::exception& e) {
            sendError(res, 400, std::string("invalid JSON: ") + e.what());
        } catch (const std::exception& e) {
            sendError(res, 500, e.what());
        }
    });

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
