#pragma once
#include "json.hpp"
#include <cstdint>
#include <optional>
#include <string>

namespace api {
using Json = nlohmann::json;
std::string trim(const std::string& value);
std::string text(const Json& body, const char* key);
std::optional<std::string> optionalText(const Json& body, const char* key);
std::int64_t integer(const std::string& value, const std::string& label);
std::int64_t number(const Json& body, const char* key, const char* label);
std::optional<std::int64_t> optionalMoney(const Json& body, const char* key, const char* label);
std::int64_t money(const Json& body, const char* key, const char* label);
inline double yuan(std::int64_t cents) { return cents / 100.0; }
inline Json ok() { return {{"ok", true}}; }
} // namespace api
