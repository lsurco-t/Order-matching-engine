#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

/**
 * @brief One bar of the latency histogram
 */
struct LatencyBucket {
	std::string label;   ///< e.g. "0.25–0.5 µs"
	uint64_t upperNs;    ///< exclusive upper edge in nanoseconds (0 = no upper edge)
	uint64_t count;      ///< operations that fell in this bucket
};

/**
 * @brief Measured result of one benchmark run
 *
 * Every number is measured on the machine running the engine; nothing is estimated.
 */
struct BenchmarkResult {
	size_t operations;        ///< orders + cancels submitted
	size_t limitOrders;
	size_t marketOrders;
	size_t cancels;
	size_t trades;            ///< trades the run produced
	uint64_t submittedQty;    ///< shares requested by limit and market orders
	uint64_t filledQty;       ///< shares of those orders that traded
	double elapsedMs;         ///< wall time for the whole run
	double throughputPerSec;  ///< operations per second
	double meanNs;            ///< mean latency per operation
	uint64_t p50Ns;
	uint64_t p99Ns;
	uint64_t p999Ns;
	uint64_t maxNs;
	std::vector<LatencyBucket> histogram;
};

/**
 * @brief Run a synthetic order flow through a fresh MatchingEngine and time it
 *
 * The workload is 60% limit orders, 30% market orders and 10% cancels on one
 * symbol, with prices a few ticks around a fixed mid. The order flow is
 * generated before timing starts; each operation is timed with
 * std::chrono::steady_clock. The live engine behind the API is not touched.
 *
 * @param operations number of operations to run (1 to 200,000)
 * @param seed seed for the random order flow, so runs can be repeated
 */
BenchmarkResult runBenchmark(size_t operations, uint64_t seed = 42);
