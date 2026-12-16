#include "json/json_io.h"

#include <limits>
#include <string>

#include "parser/coordinate_parser.h"

namespace json_io {
bool Fail(std::string& error, const std::string& path,
		  const std::string& message) {
	error = path.empty() ? message : path + ": " + message;
	return false;
}

const Json* Field(const Json& object, const char* key) {
	auto it = object.find(key);
	if (it == object.end())
		return nullptr;
	return &(*it);
}

bool ReadObject(const Json& object, const char* key, const std::string& path,
				bool required, const Json*& out, std::string& error) {
	out = Field(object, key);
	if (out == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!out->is_object())
		return Fail(error, path + "." + key, "must be an object");
	return true;
}

bool ReadArray(const Json& object, const char* key, const std::string& path,
			   bool required, const Json*& out, std::string& error) {
	out = Field(object, key);
	if (out == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!out->is_array())
		return Fail(error, path + "." + key, "must be an array");
	return true;
}

bool ReadString(const Json& object, const char* key, const std::string& path,
				bool required, std::string& out, std::string& error) {
	const Json* field = Field(object, key);
	if (field == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!field->is_string())
		return Fail(error, path + "." + key, "must be a string");
	out = field->get<std::string>();
	return true;
}

bool ReadInt(const Json& object, const char* key, const std::string& path,
			 bool required, int& out, std::string& error) {
	const Json* field = Field(object, key);
	if (field == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!field->is_number_integer())
		return Fail(error, path + "." + key, "must be an integer");

	long long value = 0;
	try {
		value = field->get<long long>();
	} catch (const Json::exception&) {
		return Fail(error, path + "." + key, "is out of range");
	}
	if (value < std::numeric_limits<int>::min() ||
		value > std::numeric_limits<int>::max())
		return Fail(error, path + "." + key, "is out of range");
	out = static_cast<int>(value);
	return true;
}

bool ReadUInt32(const Json& object, const char* key, const std::string& path,
				bool required, std::uint32_t& out, std::string& error) {
	const Json* field = Field(object, key);
	if (field == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!field->is_number_integer() && !field->is_number_unsigned())
		return Fail(error, path + "." + key, "must be an integer");

	try {
		unsigned long long value = 0;
		if (field->is_number_unsigned()) {
			value = field->get<unsigned long long>();
		} else {
			long long signed_value = field->get<long long>();
			if (signed_value < 0)
				return Fail(error, path + "." + key, "is out of range");
			value = static_cast<unsigned long long>(signed_value);
		}
		if (value > std::numeric_limits<std::uint32_t>::max())
			return Fail(error, path + "." + key, "is out of range");
		out = static_cast<std::uint32_t>(value);
	} catch (const Json::exception&) {
		return Fail(error, path + "." + key, "is out of range");
	}
	return true;
}

bool ReadBool(const Json& object, const char* key, const std::string& path,
			  bool required, bool& out, std::string& error) {
	const Json* field = Field(object, key);
	if (field == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!field->is_boolean())
		return Fail(error, path + "." + key, "must be a boolean");
	out = field->get<bool>();
	return true;
}

bool ReadCoordinate(const Json& object, const char* key,
					const std::string& path, bool required, Coordinate& out,
					std::string& error) {
	const Json* field = Field(object, key);
	if (field == nullptr) {
		if (required)
			return Fail(error, path + "." + key, "is required");
		return true;
	}
	if (!field->is_string())
		return Fail(error, path + "." + key, "must be a string");
	if (!CoordinateParser::Parse(field->get<std::string>(), out))
		return Fail(error, path + "." + key,
					"must be a coordinate like \"A:0\"");
	return true;
}
}  // namespace json_io
