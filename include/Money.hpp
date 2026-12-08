#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace money {

std::optional<std::int64_t> parse(const std::string& text);

std::string format(std::int64_t cents);

}
