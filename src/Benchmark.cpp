#include "Benchmark.hpp"
#include "MatchingEngine.hpp"
#include <algorithm>
#include <chrono>
#include <random>

namespace {

	enum class OpKind : uint8_t { LIMIT, MARKET, CANCEL };

	struct Op {
		OpKind kind;
		Order order;          // used by LIMIT and MARKET
		uint64_t cancelId;    // used by CANCEL
	};

	constexpr uint64_t MID_PRICE = 10000;  // $100.00 in cents
	constexpr const char* SYMBOL = "BENCH";

	std::vector<Op> makeWorkload(size_t operations, uint64_t seed){
		std::mt19937_64 rng(seed);
		std::uniform_int_distribution<int> pct(0, 99);
		std::uniform_int_distribution<int> side(0, 1);
		std::uniform_int_distribution<int> ticks(0, 20);
		std::uniform_int_distribution<uint32_t> lots(1, 50);

		std::vector<Op> ops;
		ops.reserve(operations);
		uint64_t nextId = 1;
		for (size_t i = 0; i < operations; ++i){
			int roll = pct(rng);
			Op op{};
			if (roll < 10 && nextId > 1){
				std::uniform_int_distribution<uint64_t> pick(1, nextId - 1);
				op.kind = OpKind::CANCEL;
				op.cancelId = pick(rng);
			} else {
				Order order{};
				order.orderId = nextId++;
				order.symbol = SYMBOL;
				order.side = side(rng) ? OrderSide::BUY : OrderSide::SELL;
				if (roll < 40){
					op.kind = OpKind::MARKET;
					order.type = OrderType::MARKET;
					order.quantity = lots(rng) * 2;
				} else {
					op.kind = OpKind::LIMIT;
					order.type = OrderType::LIMIT;
					// Buys sit at or below mid + 2 ticks, sells at or above mid - 2 ticks,
					// so some limit orders cross and trade while most rest.
					int offset = ticks(rng) - 2;
					order.price = order.side == OrderSide::BUY ? MID_PRICE - offset : MID_PRICE + offset;
					order.quantity = lots(rng) * 10;
				}
				op.order = order;
			}
			ops.push_back(op);
		}
		return ops;
	}

	uint64_t percentile(const std::vector<uint64_t>& sorted, double p){
		if (sorted.empty()){
			return 0;
		}
		size_t index = static_cast<size_t>(p * static_cast<double>(sorted.size() - 1) + 0.5);
		return sorted[std::min(index, sorted.size() - 1)];
	}
}

BenchmarkResult runBenchmark(size_t operations, uint64_t seed){
	using clock = std::chrono::steady_clock;

	std::vector<Op> ops = makeWorkload(operations, seed);
	std::vector<uint64_t> latencies;
	latencies.reserve(ops.size());

	MatchingEngine engine;
	BenchmarkResult result{};
	result.operations = ops.size();

	auto runStart = clock::now();
	for (const Op& op : ops){
		auto start = clock::now();
		if (op.kind == OpKind::CANCEL){
			engine.cancelOrder(op.cancelId, SYMBOL);
		} else {
			std::vector<Trade> trades = engine.submitOrder(op.order);
			auto end = clock::now();
			latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
			result.trades += trades.size();
			result.submittedQty += op.order.quantity;
			for (const Trade& trade : trades){
				result.filledQty += trade.quantity;
			}
			if (op.kind == OpKind::LIMIT){
				++result.limitOrders;
			} else {
				++result.marketOrders;
			}
			continue;
		}
		auto end = clock::now();
		latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
		++result.cancels;
	}
	auto runEnd = clock::now();

	double elapsedNs = static_cast<double>(std::chrono::duration_cast<std::chrono::nanoseconds>(runEnd - runStart).count());
	result.elapsedMs = elapsedNs / 1e6;
	result.throughputPerSec = elapsedNs > 0 ? static_cast<double>(ops.size()) / (elapsedNs / 1e9) : 0;

	uint64_t total = 0;
	for (uint64_t ns : latencies){
		total += ns;
	}
	result.meanNs = latencies.empty() ? 0 : static_cast<double>(total) / static_cast<double>(latencies.size());

	std::vector<uint64_t> sorted = latencies;
	std::sort(sorted.begin(), sorted.end());
	result.p50Ns = percentile(sorted, 0.50);
	result.p99Ns = percentile(sorted, 0.99);
	result.p999Ns = percentile(sorted, 0.999);
	result.maxNs = sorted.empty() ? 0 : sorted.back();

	result.histogram = {
		{"<0.25 µs", 250, 0},
		{"0.25–0.5 µs", 500, 0},
		{"0.5–1 µs", 1000, 0},
		{"1–2 µs", 2000, 0},
		{"2–5 µs", 5000, 0},
		{">5 µs", 0, 0},
	};
	for (uint64_t ns : latencies){
		for (LatencyBucket& bucket : result.histogram){
			if (bucket.upperNs == 0 || ns < bucket.upperNs){
				++bucket.count;
				break;
			}
		}
	}
	return result;
}
