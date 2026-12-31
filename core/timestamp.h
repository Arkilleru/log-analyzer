#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

std::optional<std::int64_t> ParseLogTimestamp(std::string_view time);
std::optional<std::int64_t> ParseUtcTimestamp(std::string_view time);
