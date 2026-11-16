#ifndef BIGINT_BIGINT_H
#define BIGINT_BIGINT_H

#include <cstdint>
#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

namespace bigint {

/**
 * @brief Длинное целое число со знаком неограниченной длины.
 *
 * Число хранится как знак и последовательность «цифр» в системе счисления
 * 10^9 (младшая цифра первой).
 *
 * Инварианты класса:
 *  - в старшей цифре нет ведущих нулей;
 *  - ноль представлен пустой последовательностью цифр и не имеет знака минус.
 *
 * Конструктор копирования, присваивание копированием и деструктор
 * сгенерированы компилятором: единственный ресурс класса — std::vector,
 * который копируется глубоко и освобождается сам (правило нуля).
 */
class BigInt {
public:
    /// Создаёт число 0.
    BigInt() = default;

    /// Создаёт число из встроенного целого (неявное преобразование задумано:
    /// оно позволяет писать `big + 5` и `big < 10`).
    // cppcheck-suppress noExplicitConstructor
    BigInt(long long value);

    /**
     * @brief Создаёт число из строки вида "123", "-45", "+7".
     * @throws std::invalid_argument если строка не является целым числом.
     */
    explicit BigInt(const std::string& text);

    /// Конструктор копирования (глубокая копия цифр).
    BigInt(const BigInt& other) = default;
    /// Присваивание копированием.
    BigInt& operator=(const BigInt& other) = default;
    /// Конструктор перемещения.
    BigInt(BigInt&& other) noexcept = default;
    /// Присваивание перемещением.
    BigInt& operator=(BigInt&& other) noexcept = default;
    /// Деструктор (память освобождает std::vector).
    ~BigInt() = default;

    /// Возвращает десятичную запись числа.
    std::string toString() const;

    /// Проверяет, что число равно нулю.
    bool isZero() const;

    /// Проверяет, что число строго отрицательное.
    bool isNegative() const;

    /**
     * @brief Приведение к встроенному целому типу.
     * @throws std::overflow_error если число не помещается в long long.
     */
    explicit operator long long() const;

    /**
     * @brief Трёхсторонне сравнивает числа.
     * @return -1, если *this < other; 0, если равны; 1, если *this > other.
     */
    int compare(const BigInt& other) const;

    /**
     * @brief Деление с остатком (как в C++: частное округляется к нулю,
     *        знак остатка совпадает со знаком делимого).
     * @return пара (частное, остаток).
     * @throws std::domain_error при делении на ноль.
     */
    std::pair<BigInt, BigInt> divMod(const BigInt& divisor) const;

    /// Унарный минус: число с противоположным знаком.
    BigInt operator-() const;
    /// Унарный плюс: копия числа.
    BigInt operator+() const;

    /// Прибавляет other к текущему числу.
    BigInt& operator+=(const BigInt& other);
    /// Вычитает other из текущего числа.
    BigInt& operator-=(const BigInt& other);
    /// Умножает текущее число на other.
    BigInt& operator*=(const BigInt& other);
    /// Делит текущее число на other нацело (частное округляется к нулю).
    /// @throws std::domain_error при делении на ноль.
    BigInt& operator/=(const BigInt& other);
    /// Заменяет число остатком от деления на other (знак как у делимого).
    /// @throws std::domain_error при делении на ноль.
    BigInt& operator%=(const BigInt& other);

    /// Префиксный инкремент: сначала увеличивает, возвращает новое значение.
    BigInt& operator++();
    /// Постфиксный инкремент: возвращает старое значение, затем увеличивает.
    BigInt operator++(int);
    /// Префиксный декремент.
    BigInt& operator--();
    /// Постфиксный декремент.
    BigInt operator--(int);

private:
    using Limbs = std::vector<std::uint32_t>;

    /// Создаёт число из знака и цифр, затем нормализует его.
    BigInt(bool negative, Limbs limbs);

    /// Убирает ведущие нули и приводит знак нуля к «плюс».
    void normalize();

    bool negative_ = false;
    Limbs limbs_;
};

/// @name Бинарные арифметические операции
/// @{
inline BigInt operator+(BigInt lhs, const BigInt& rhs) { return lhs += rhs; }
inline BigInt operator-(BigInt lhs, const BigInt& rhs) { return lhs -= rhs; }
inline BigInt operator*(BigInt lhs, const BigInt& rhs) { return lhs *= rhs; }
inline BigInt operator/(BigInt lhs, const BigInt& rhs) { return lhs /= rhs; }
inline BigInt operator%(BigInt lhs, const BigInt& rhs) { return lhs %= rhs; }
/// @}

/// @name Операции сравнения
/// @{
inline bool operator==(const BigInt& lhs, const BigInt& rhs) { return lhs.compare(rhs) == 0; }
inline bool operator!=(const BigInt& lhs, const BigInt& rhs) { return lhs.compare(rhs) != 0; }
inline bool operator<(const BigInt& lhs, const BigInt& rhs) { return lhs.compare(rhs) < 0; }
inline bool operator<=(const BigInt& lhs, const BigInt& rhs) { return lhs.compare(rhs) <= 0; }
inline bool operator>(const BigInt& lhs, const BigInt& rhs) { return lhs.compare(rhs) > 0; }
inline bool operator>=(const BigInt& lhs, const BigInt& rhs) { return lhs.compare(rhs) >= 0; }
/// @}

/// Записывает число в поток в десятичном виде.
std::ostream& operator<<(std::ostream& out, const BigInt& value);

/// Читает число из потока; при неверном формате ставит failbit.
std::istream& operator>>(std::istream& in, BigInt& value);

}  // namespace bigint

#endif  // BIGINT_BIGINT_H
