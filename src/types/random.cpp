#include "random.h"

#include <sstream>
#include <utility>

Random::Random(std::uint32_t seed) : engine_(seed) {}

int Random::Int(int min, int max) {
	if (min > max)
		std::swap(min, max);
	std::uniform_int_distribution<int> distribution(min, max);
	return distribution(engine_);
}

bool Random::Chance(int percent) {
	return Int(0, 99) < percent;
}

std::size_t Random::Index(std::size_t size) {
	if (size == 0)
		return 0;
	std::uniform_int_distribution<std::size_t> distribution(0, size - 1);
	return distribution(engine_);
}

std::string Random::SaveState() const {
	std::ostringstream stream;
	stream << engine_;
	return stream.str();
}

bool Random::LoadState(const std::string& state) {
	std::istringstream stream(state);
	std::mt19937 loaded;
	if (!(stream >> loaded))
		return false;
	stream >> std::ws;
	if (!stream.eof())
		return false;
	engine_ = loaded;
	return true;
}
