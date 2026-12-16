#ifndef TYPES_RANDOM_H_
#define TYPES_RANDOM_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

class Random {
private:
	std::mt19937 engine_;

public:
	explicit Random(std::uint32_t seed = std::random_device{}());

	int Int(int min, int max);
	bool Chance(int percent);
	std::size_t Index(std::size_t size);

	template <typename T>
	const T& Pick(const std::vector<T>& items) {
		return items.at(Index(items.size()));
	}

	template <typename T>
	void Shuffle(std::vector<T>& items) {
		std::shuffle(items.begin(), items.end(), engine_);
	}

	std::string SaveState() const;
	bool LoadState(const std::string& state);
};

#endif
