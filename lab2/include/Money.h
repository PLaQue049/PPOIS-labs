#ifndef RENTAL_MONEY_H
#define RENTAL_MONEY_H

#include <string>

namespace rental {

/// Денежная сумма в копейках (единая валюта — рубли).
class Money {
public:
    Money() : cents_(0) {}
    explicit Money(long long cents) : cents_(cents) {}

    /// Создаёт сумму из рублей и копеек.
    static Money fromUnits(long long units, int cents = 0);

    long long cents() const { return cents_; }

    Money operator+(const Money& other) const { return Money(cents_ + other.cents_); }
    Money operator-(const Money& other) const { return Money(cents_ - other.cents_); }
    Money operator*(int factor) const { return Money(cents_ * factor); }

    /// Часть суммы в процентах с округлением до копейки.
    Money percent(int percentValue) const;
    /// Сумма с противоположным знаком.
    Money negated() const { return Money(-cents_); }
    /// Равна ли сумма нулю.
    bool isZero() const { return cents_ == 0; }
    /// Отрицательна ли сумма.
    bool isNegative() const { return cents_ < 0; }
    /// Запись вида `1234.50 RUB`.
    std::string toString() const;

private:
    long long cents_;
};

inline bool operator==(const Money& lhs, const Money& rhs) { return lhs.cents() == rhs.cents(); }
inline bool operator!=(const Money& lhs, const Money& rhs) { return lhs.cents() != rhs.cents(); }
inline bool operator<(const Money& lhs, const Money& rhs) { return lhs.cents() < rhs.cents(); }
inline bool operator<=(const Money& lhs, const Money& rhs) { return lhs.cents() <= rhs.cents(); }
inline bool operator>(const Money& lhs, const Money& rhs) { return lhs.cents() > rhs.cents(); }
inline bool operator>=(const Money& lhs, const Money& rhs) { return lhs.cents() >= rhs.cents(); }

/// Меньшая из двух сумм.
inline Money minimum(const Money& lhs, const Money& rhs) { return lhs < rhs ? lhs : rhs; }

}  // namespace rental

#endif  // RENTAL_MONEY_H
