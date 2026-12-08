#include "Money.hpp"

#include <cctype>

namespace money {

std::optional<std::int64_t> parse(const std::string& text) {
    std::int64_t units = 0;
    std::int64_t cents = 0;
    int digits = 0;
    int decimals = 0;
    bool separator = false;

    for (char c : text) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            if (separator) {
                if (++decimals > 2) return std::nullopt;
                cents = cents * 10 + (c - '0');
            } else {
                if (++digits > 9) return std::nullopt;
                units = units * 10 + (c - '0');
            }
        } else if ((c == '.' || c == ',') && !separator) {
            separator = true;
        } else {
            return std::nullopt;
        }
    }

    if (digits == 0) return std::nullopt;
    if (decimals == 1) cents *= 10;
    return units * 100 + cents;
}

std::string format(std::int64_t cents) {
    const std::int64_t rest = cents % 100;
    return std::to_string(cents / 100) + (rest < 10 ? ".0" : ".") + std::to_string(rest) + " DH";
}

}
