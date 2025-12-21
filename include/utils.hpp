#pragma once
#include <cstdint>

namespace utils {

	// General error codes
	constexpr int SUCCESS = 0;
	constexpr int FAILURE = 1;

	// Price conversion constants
	constexpr uint64_t PRICE_MULTIPLIER = 100;

	/**
	 * Convert a dollar price to cents (fixed-point representation)
	 * @param price Price in dollars (e.g., 50.10)
	 * @return Price in cents (e.g., 5010)
	 * 
	 * Example: toCents(50.10) -> 5010
	 */
	inline uint64_t toCents(double price) {
		return static_cast<uint64_t>(price * PRICE_MULTIPLIER + 0.5); // +0.5 for rounding
	}

	/**
	 * Convert cents back to displayable dollar price
	 * @param priceInCents Price in cents (e.g., 5010)
	 * @return Price in dollars (e.g., 50.10)
	 * 
	 * Example: toDisplayPrice(5010) -> 50.10
	 */
	inline double toDisplayPrice(uint64_t priceInCents) {
		return static_cast<double>(priceInCents) / PRICE_MULTIPLIER;
	}
}