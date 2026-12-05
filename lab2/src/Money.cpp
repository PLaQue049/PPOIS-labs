#include "Money.h"

#include <cstdio>
#include <cstdlib>

namespace rental {
namespace {

constexpr long long CENTS_IN_UNIT = 100;
constexpr long long PERCENT_BASE = 100;
constexpr long long ROUNDING_HALF = 50;
constexpr std::size_t MONEY_BUFFER_SIZE = 48;
constexpr const char* CURRENCY_CODE = "RUB";

}  // namespace

Money Money::fromUnits(long long units, int cents) {
    return Money(units * CENTS_IN_UNIT + cents);
}

Money Money::percent(int percentValue) const {
    const long long scaled = cents_ * percentValue;
    const long long shift = scaled >= 0 ? ROUNDING_HALF : -ROUNDING_HALF;
    return Money((scaled + shift) / PERCENT_BASE);
}

std::string Money::toString() const {
    const long long absolute = std::llabs(cents_);
    char buffer[MONEY_BUFFER_SIZE];
    std::snprintf(buffer, sizeof(buffer), "%s%lld.%02lld %s", cents_ < 0 ? "-" : "", absolute / CENTS_IN_UNIT,
                  absolute % CENTS_IN_UNIT, CURRENCY_CODE);
    return buffer;
}

}  // namespace rental
