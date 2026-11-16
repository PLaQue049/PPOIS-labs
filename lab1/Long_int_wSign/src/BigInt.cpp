#include "bigint/BigInt.h"

#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>

namespace bigint {
namespace {

using Limbs = std::vector<std::uint32_t>;

constexpr std::uint32_t BASE = 1000000000U;
constexpr std::uint32_t MAX_DIGIT = BASE - 1;
constexpr std::size_t BASE_DIGITS = 9;

constexpr const char* INVALID_NUMBER_MESSAGE = "Строка не является целым числом";
constexpr const char* DIVISION_BY_ZERO_MESSAGE = "Деление на ноль";
constexpr const char* OVERFLOW_MESSAGE = "Число не помещается в long long";

void trimLeadingZeros(Limbs& limbs) {
    while (!limbs.empty() && limbs.back() == 0) {
        limbs.pop_back();
    }
}

std::uint32_t digitAt(const Limbs& limbs, std::size_t index) {
    return index < limbs.size() ? limbs[index] : 0;
}

int compareMagnitude(const Limbs& lhs, const Limbs& rhs) {
    if (lhs.size() != rhs.size()) {
        return lhs.size() < rhs.size() ? -1 : 1;
    }
    for (std::size_t i = lhs.size(); i-- > 0;) {
        if (lhs[i] != rhs[i]) {
            return lhs[i] < rhs[i] ? -1 : 1;
        }
    }
    return 0;
}

Limbs addMagnitude(const Limbs& lhs, const Limbs& rhs) {
    Limbs result;
    std::uint32_t carry = 0;
    const std::size_t length = std::max(lhs.size(), rhs.size());
    for (std::size_t i = 0; i < length || carry != 0; ++i) {
        const std::uint32_t sum = digitAt(lhs, i) + digitAt(rhs, i) + carry;
        carry = sum >= BASE ? 1 : 0;
        result.push_back(sum - carry * BASE);
    }
    return result;
}

/// Вычитание модулей, требует |lhs| >= |rhs|.
Limbs subtractMagnitude(const Limbs& lhs, const Limbs& rhs) {
    Limbs result(lhs.size(), 0);
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < lhs.size(); ++i) {
        const std::int64_t difference = static_cast<std::int64_t>(lhs[i]) - borrow - digitAt(rhs, i);
        borrow = difference < 0 ? 1 : 0;
        result[i] = static_cast<std::uint32_t>(difference + borrow * BASE);
    }
    trimLeadingZeros(result);
    return result;
}

void addProductRow(Limbs& result, const Limbs& lhs, const Limbs& rhs, std::size_t row) {
    std::uint64_t carry = 0;
    for (std::size_t column = 0; column < rhs.size(); ++column) {
        const std::uint64_t product = static_cast<std::uint64_t>(lhs[row]) * rhs[column];
        const std::uint64_t current = result[row + column] + carry + product;
        result[row + column] = static_cast<std::uint32_t>(current % BASE);
        carry = current / BASE;
    }
    result[row + rhs.size()] += static_cast<std::uint32_t>(carry);
}

Limbs multiplyMagnitude(const Limbs& lhs, const Limbs& rhs) {
    Limbs result(lhs.size() + rhs.size(), 0);
    for (std::size_t row = 0; row < lhs.size(); ++row) {
        addProductRow(result, lhs, rhs, row);
    }
    trimLeadingZeros(result);
    return result;
}

Limbs multiplyByDigit(const Limbs& limbs, std::uint32_t digit) {
    Limbs result;
    std::uint64_t carry = 0;
    for (const std::uint32_t limb : limbs) {
        const std::uint64_t current = static_cast<std::uint64_t>(limb) * digit + carry;
        result.push_back(static_cast<std::uint32_t>(current % BASE));
        carry = current / BASE;
    }
    if (carry != 0) {
        result.push_back(static_cast<std::uint32_t>(carry));
    }
    trimLeadingZeros(result);
    return result;
}

/// Подбирает очередную цифру частного бинарным поиском и вычитает divisor * цифра из remainder.
std::uint32_t extractQuotientDigit(Limbs& remainder, const Limbs& divisor) {
    std::uint32_t low = 0;
    std::uint32_t high = MAX_DIGIT;
    while (low < high) {
        const std::uint32_t middle = low + (high - low + 1) / 2;
        const Limbs product = multiplyByDigit(divisor, middle);
        if (compareMagnitude(product, remainder) <= 0) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }
    const Limbs subtrahend = multiplyByDigit(divisor, low);
    remainder = subtractMagnitude(remainder, subtrahend);
    return low;
}

/// Деление «в столбик» по цифрам системы 10^9, делитель не должен быть нулём.
std::pair<Limbs, Limbs> divideMagnitude(const Limbs& dividend, const Limbs& divisor) {
    Limbs quotient(dividend.size(), 0);
    Limbs remainder;
    for (std::size_t i = dividend.size(); i-- > 0;) {
        remainder.insert(remainder.begin(), dividend[i]);
        trimLeadingZeros(remainder);
        quotient[i] = extractQuotientDigit(remainder, divisor);
    }
    trimLeadingZeros(quotient);
    return {quotient, remainder};
}

bool isDigitCharacter(char symbol) {
    return symbol >= '0' && symbol <= '9';
}

bool hasOnlyDigits(const std::string& text, std::size_t start) {
    if (start >= text.size()) {
        return false;
    }
    return std::all_of(text.begin() + static_cast<std::ptrdiff_t>(start), text.end(), isDigitCharacter);
}

Limbs parseMagnitude(const std::string& text, std::size_t start) {
    Limbs limbs;
    std::size_t end = text.size();
    while (end > start) {
        const std::size_t begin = end - start > BASE_DIGITS ? end - BASE_DIGITS : start;
        const std::string chunk = text.substr(begin, end - begin);
        const unsigned long value = std::stoul(chunk);
        limbs.push_back(static_cast<std::uint32_t>(value));
        end = begin;
    }
    return limbs;
}

Limbs magnitudeOf(long long value) {
    const auto unsignedValue = static_cast<unsigned long long>(value);
    unsigned long long magnitude = value < 0 ? 0ULL - unsignedValue : unsignedValue;
    Limbs limbs;
    while (magnitude != 0) {
        limbs.push_back(static_cast<std::uint32_t>(magnitude % BASE));
        magnitude /= BASE;
    }
    return limbs;
}

unsigned long long toUnsignedMagnitude(const Limbs& limbs) {
    constexpr unsigned long long MAX_VALUE = std::numeric_limits<unsigned long long>::max();
    unsigned long long result = 0;
    for (std::size_t i = limbs.size(); i-- > 0;) {
        if (result > (MAX_VALUE - limbs[i]) / BASE) {
            throw std::overflow_error(OVERFLOW_MESSAGE);
        }
        result = result * BASE + limbs[i];
    }
    return result;
}

}  // namespace

BigInt::BigInt(long long value) : negative_(value < 0), limbs_(magnitudeOf(value)) {}

BigInt::BigInt(bool negative, Limbs limbs) : negative_(negative), limbs_(std::move(limbs)) {
    normalize();
}

BigInt::BigInt(const std::string& text) {
    const bool hasSign = !text.empty() && (text[0] == '-' || text[0] == '+');
    const std::size_t start = hasSign ? 1 : 0;
    if (!hasOnlyDigits(text, start)) {
        throw std::invalid_argument(INVALID_NUMBER_MESSAGE);
    }
    negative_ = hasSign && text[0] == '-';
    limbs_ = parseMagnitude(text, start);
    normalize();
}

void BigInt::normalize() {
    trimLeadingZeros(limbs_);
    if (limbs_.empty()) {
        negative_ = false;
    }
}

std::string BigInt::toString() const {
    if (limbs_.empty()) {
        return "0";
    }
    std::string text = negative_ ? "-" : "";
    text += std::to_string(limbs_.back());
    for (std::size_t i = limbs_.size() - 1; i-- > 0;) {
        const std::string part = std::to_string(limbs_[i]);
        text.append(BASE_DIGITS - part.size(), '0');
        text += part;
    }
    return text;
}

bool BigInt::isZero() const {
    return limbs_.empty();
}

bool BigInt::isNegative() const {
    return negative_;
}

BigInt::operator long long() const {
    constexpr auto MAX_POSITIVE = static_cast<unsigned long long>(std::numeric_limits<long long>::max());
    const unsigned long long magnitude = toUnsignedMagnitude(limbs_);
    if (!negative_) {
        if (magnitude > MAX_POSITIVE) {
            throw std::overflow_error(OVERFLOW_MESSAGE);
        }
        return static_cast<long long>(magnitude);
    }
    if (magnitude > MAX_POSITIVE + 1) {
        throw std::overflow_error(OVERFLOW_MESSAGE);
    }
    return -static_cast<long long>(magnitude - 1) - 1;
}

int BigInt::compare(const BigInt& other) const {
    if (negative_ != other.negative_) {
        return negative_ ? -1 : 1;
    }
    const int order = compareMagnitude(limbs_, other.limbs_);
    return negative_ ? -order : order;
}

std::pair<BigInt, BigInt> BigInt::divMod(const BigInt& divisor) const {
    if (divisor.isZero()) {
        throw std::domain_error(DIVISION_BY_ZERO_MESSAGE);
    }
    auto magnitudes = divideMagnitude(limbs_, divisor.limbs_);
    const bool quotientNegative = negative_ != divisor.negative_;
    BigInt quotient(quotientNegative, std::move(magnitudes.first));
    BigInt remainder(negative_, std::move(magnitudes.second));
    return {std::move(quotient), std::move(remainder)};
}

BigInt BigInt::operator-() const {
    return BigInt(!negative_, limbs_);
}

BigInt BigInt::operator+() const {
    return *this;
}

BigInt& BigInt::operator+=(const BigInt& other) {
    if (negative_ == other.negative_) {
        limbs_ = addMagnitude(limbs_, other.limbs_);
        return *this;
    }
    if (compareMagnitude(limbs_, other.limbs_) >= 0) {
        limbs_ = subtractMagnitude(limbs_, other.limbs_);
    } else {
        limbs_ = subtractMagnitude(other.limbs_, limbs_);
        negative_ = other.negative_;
    }
    normalize();
    return *this;
}

BigInt& BigInt::operator-=(const BigInt& other) {
    const BigInt negated = -other;
    return *this += negated;
}

BigInt& BigInt::operator*=(const BigInt& other) {
    negative_ = negative_ != other.negative_;
    limbs_ = multiplyMagnitude(limbs_, other.limbs_);
    normalize();
    return *this;
}

BigInt& BigInt::operator/=(const BigInt& other) {
    std::pair<BigInt, BigInt> result = divMod(other);
    *this = std::move(result.first);
    return *this;
}

BigInt& BigInt::operator%=(const BigInt& other) {
    std::pair<BigInt, BigInt> result = divMod(other);
    *this = std::move(result.second);
    return *this;
}

BigInt& BigInt::operator++() {
    return *this += BigInt(1);
}

BigInt BigInt::operator++(int) {
    BigInt previous(*this);
    ++*this;
    return previous;
}

BigInt& BigInt::operator--() {
    return *this -= BigInt(1);
}

BigInt BigInt::operator--(int) {
    BigInt previous(*this);
    --*this;
    return previous;
}

std::ostream& operator<<(std::ostream& out, const BigInt& value) {
    return out << value.toString();
}

std::istream& operator>>(std::istream& in, BigInt& value) {
    std::string token;
    if (!(in >> token)) {
        return in;
    }
    try {
        value = BigInt(token);
    } catch (const std::invalid_argument&) {
        in.setstate(std::ios::failbit);
    }
    return in;
}

}  // namespace bigint
