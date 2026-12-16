#ifndef PARSER_COORDINATE_PARSER_H_
#define PARSER_COORDINATE_PARSER_H_

#include <string>

struct Coordinate;

class CoordinateParser {
private:
	static constexpr int kMaxCoordinateSize = 7;
	static constexpr int kAlphabetSize = 26;

	static int LettersToInt(const std::string& letters);
	static int DigitsToInt(const std::string& digits);

public:
	static std::string IntToDigits(int number);
	static std::string IntToLetters(int number);

	static bool Parse(const std::string& text, Coordinate& out);
	static std::string ToString(const Coordinate& pos);
};

#endif