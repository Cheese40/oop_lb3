#include "coordinate_parser.h"

#include <cctype>
#include <cstddef>

#include "types/types.h"

int CoordinateParser::LettersToInt(const std::string& letters) {
	if (letters.empty())
		return -1;
	int result = 0;
	for (char c : letters) {
		char lower = std::tolower(static_cast<unsigned char>(c));
		if (lower < 'a' || lower > 'z')
			return -1;
		result = result * kAlphabetSize + (lower - 'a') + 1;
	}
	return result - 1;
}

int CoordinateParser::DigitsToInt(const std::string& digits) {
	if (digits.empty())
		return -1;
	int result = 0;
	for (char c : digits) {
		if (c < '0' || c > '9')
			return -1;
		result = result * 10 + (c - '0');
	}
	return result;
}

std::string CoordinateParser::IntToDigits(int number) {
	if (number < 0)
		return "?";
	return std::to_string(number);
}

std::string CoordinateParser::IntToLetters(int number) {
	if (number < 0)
		return "?";
	if (number == 0)
		return "A";
	std::string result = "";
	while (number >= 0) {
		result = static_cast<char>('A' + number % kAlphabetSize) + result;
		number = (number / kAlphabetSize) - 1;
	}
	return result;
}

bool CoordinateParser::Parse(const std::string& text, Coordinate& out) {
	if (text.size() > kMaxCoordinateSize)
		return false;
	std::size_t splitter_pos = text.find(':');

	if (splitter_pos == std::string::npos || splitter_pos == 0 ||
		splitter_pos == text.length() - 1)
		return false;

	std::string letters = text.substr(0, splitter_pos);
	std::string digits = text.substr(splitter_pos + 1);

	int x = LettersToInt(letters);
	int y = DigitsToInt(digits);

	if (x == -1 || y == -1)
		return false;

	out = Coordinate{x, y};
	return true;
}

std::string CoordinateParser::ToString(const Coordinate& pos) {
	return IntToLetters(pos.x) + ":" + IntToDigits(pos.y);
}