#pragma once

#include <string>
#include <stdexcept>
#include <charconv>

namespace wire {
	inline constexpr std::size_t maxLine = 512;
	inline constexpr const char* defaultPort = "5050";

	inline unsigned short port(const std::string& text) {
		unsigned short value = 0;
		const auto end = text.data() + text.size();
		const auto result = std::from_chars(text.data(), end, value);
		if (result.ec != std::errc{} || result.ptr != end || value == 0) {
			throw std::invalid_argument("Port must be 1...65535");
		}
		return value;
	}

	inline void stripCR(std::string& line) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
	}
}