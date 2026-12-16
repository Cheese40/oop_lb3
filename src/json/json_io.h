#ifndef JSON_JSON_IO_H_
#define JSON_JSON_IO_H_

#include <cstdint>
#include <string>

#include <nlohmann/json.hpp>

#include "types/types.h"

namespace json_io {
using Json = nlohmann::json;

bool Fail(std::string& error, const std::string& path,
		  const std::string& message);
const Json* Field(const Json& object, const char* key);
bool ReadObject(const Json& object, const char* key, const std::string& path,
				bool required, const Json*& out, std::string& error);
bool ReadArray(const Json& object, const char* key, const std::string& path,
			   bool required, const Json*& out, std::string& error);
bool ReadString(const Json& object, const char* key, const std::string& path,
				bool required, std::string& out, std::string& error);
bool ReadInt(const Json& object, const char* key, const std::string& path,
			 bool required, int& out, std::string& error);
bool ReadUInt32(const Json& object, const char* key, const std::string& path,
				bool required, std::uint32_t& out, std::string& error);
bool ReadBool(const Json& object, const char* key, const std::string& path,
			  bool required, bool& out, std::string& error);
bool ReadCoordinate(const Json& object, const char* key,
					const std::string& path, bool required, Coordinate& out,
					std::string& error);
}  // namespace json_io

#endif
