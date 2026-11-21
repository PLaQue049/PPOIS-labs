#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

#include "BigInt.h"

using bigint::BigInt;

namespace {

constexpr long long LLONG_MAX_VALUE = std::numeric_limits<long long>::max();
constexpr long long LLONG_MIN_VALUE = std::numeric_limits<long long>::min();
constexpr unsigned RANDOM_SEED = 20240901;
constexpr int RANDOM_ITERATIONS = 2000;
constexpr long long SMALL_RANGE = 1000000000LL;  // произведение двух таких чисел помещается в long long

const std::string FIRST_BIG = "123456789012345678901234567890";
const std::string SECOND_BIG = "987654321098765432109876543210";

}  // namespace

TEST_CASE("BigInt: constructors and string representation", "[construct]") {
    SECTION("по умолчанию создаётся ноль") {
        const BigInt zero;
        CHECK(zero.isZero());
        CHECK_FALSE(zero.isNegative());
        CHECK(zero.toString() == "0");
    }

    SECTION("из встроенного целого") {
        CHECK(BigInt(0).toString() == "0");
        CHECK(BigInt(42).toString() == "42");
        CHECK(BigInt(-42).toString() == "-42");
        CHECK(BigInt(LLONG_MAX_VALUE).toString() == "9223372036854775807");
        CHECK(BigInt(LLONG_MIN_VALUE).toString() == "-9223372036854775808");
    }

    SECTION("из строки") {
        CHECK(BigInt(std::string("123")).toString() == "123");
        CHECK(BigInt(std::string("-123")).toString() == "-123");
        CHECK(BigInt(std::string("+123")).toString() == "123");
        CHECK(BigInt(std::string("000123")).toString() == "123");
        CHECK(BigInt(std::string("-0")).toString() == "0");
        CHECK_FALSE(BigInt(std::string("-0")).isNegative());
        CHECK(BigInt(FIRST_BIG).toString() == FIRST_BIG);
    }

    SECTION("границы между цифрами системы 10^9 сохраняются") {
        CHECK(BigInt(std::string("1000000000")).toString() == "1000000000");
        CHECK(BigInt(std::string("1000000001")).toString() == "1000000001");
        CHECK(BigInt(std::string("999999999")).toString() == "999999999");
        CHECK(BigInt(std::string("1000000000000000000")).toString() == "1000000000000000000");
    }

    SECTION("неверные строки отвергаются") {
        for (const char* text : {"", "-", "+", "12a", "1 2", "--1", "1.5", "abc"}) {
            CHECK_THROWS_AS(BigInt(std::string(text)), std::invalid_argument);
        }
    }
}

TEST_CASE("BigInt: copy and assignment", "[copy]") {
    const BigInt original{std::string(FIRST_BIG)};

    SECTION("конструктор копирования создаёт независимую копию") {
        BigInt copy(original);
        copy += 1;
        CHECK(original.toString() == FIRST_BIG);
        CHECK(copy != original);
    }

    SECTION("присваивание копированием создаёт независимую копию") {
        BigInt target(5);
        target = original;
        target *= 2;
        CHECK(original.toString() == FIRST_BIG);
        CHECK(target == original * 2);
    }

    SECTION("самоприсваивание не портит значение") {
        BigInt value(original);
        const BigInt& alias = value;
        value = alias;
        CHECK(value == original);
    }

    SECTION("перемещение переносит значение") {
        BigInt source(original);
        const BigInt moved(std::move(source));
        CHECK(moved == original);
        BigInt target;
        target = BigInt(original);
        CHECK(target == original);
    }
}

TEST_CASE("BigInt: comparison", "[compare]") {
    const BigInt negativeBig{std::string("-" + FIRST_BIG)};
    const BigInt positiveBig{std::string(FIRST_BIG)};

    SECTION("равенство и неравенство") {
        CHECK(BigInt(5) == BigInt(5));
        CHECK(BigInt(5) != BigInt(6));
        CHECK(BigInt(0) == BigInt(std::string("-0")));
        CHECK(positiveBig != negativeBig);
    }

    SECTION("порядок для чисел разных знаков") {
        CHECK(negativeBig < positiveBig);
        CHECK(positiveBig > negativeBig);
        CHECK(BigInt(-1) < BigInt(0));
        CHECK(BigInt(0) < BigInt(1));
    }

    SECTION("порядок для чисел одного знака") {
        CHECK(BigInt(5) < BigInt(6));
        CHECK(BigInt(-6) < BigInt(-5));
        CHECK(BigInt(std::string("99999999999")) < BigInt(std::string("100000000000")));
        CHECK(BigInt(std::string("1000000001")) > BigInt(std::string("1000000000")));
    }

    SECTION("нестрогие сравнения") {
        CHECK(BigInt(5) <= BigInt(5));
        CHECK(BigInt(5) >= BigInt(5));
        CHECK(BigInt(4) <= BigInt(5));
        CHECK(BigInt(6) >= BigInt(5));
        CHECK_FALSE(BigInt(6) <= BigInt(5));
        CHECK_FALSE(BigInt(4) >= BigInt(5));
    }

    SECTION("сравнение с обычным целым") {
        CHECK(BigInt(10) == 10);
        CHECK(BigInt(10) != 11);
        CHECK(BigInt(10) < 11);
        CHECK(BigInt(10) <= 10);
        CHECK(BigInt(10) > 9);
        CHECK(BigInt(10) >= 10);
        CHECK(5 < BigInt(10));
        CHECK(positiveBig > LLONG_MAX_VALUE);
        CHECK(negativeBig < LLONG_MIN_VALUE);
    }
}

TEST_CASE("BigInt: addition", "[add]") {
    SECTION("числа одного знака") {
        CHECK((BigInt(2) + BigInt(3)).toString() == "5");
        CHECK((BigInt(-2) + BigInt(-3)).toString() == "-5");
    }

    SECTION("числа разных знаков") {
        CHECK((BigInt(10) + BigInt(-3)).toString() == "7");
        CHECK((BigInt(3) + BigInt(-10)).toString() == "-7");
        CHECK((BigInt(-10) + BigInt(3)).toString() == "-7");
        CHECK((BigInt(-3) + BigInt(10)).toString() == "7");
    }

    SECTION("противоположные числа дают ноль без знака") {
        const BigInt sum = BigInt(7) + BigInt(-7);
        CHECK(sum.isZero());
        CHECK_FALSE(sum.isNegative());
    }

    SECTION("перенос через несколько цифр") {
        const BigInt almostLimit{std::string("999999999999999999")};
        CHECK((almostLimit + 1).toString() == "1000000000000000000");
    }

    SECTION("большие числа") {
        const BigInt first{std::string(FIRST_BIG)};
        const BigInt second{std::string(SECOND_BIG)};
        CHECK((first + second).toString() == "1111111110111111111011111111100");
    }

    SECTION("составное присваивание и сложение с обычным целым") {
        BigInt value(1);
        value += BigInt(2);
        value += 3;
        CHECK(value.toString() == "6");
        CHECK((5 + BigInt(1)).toString() == "6");
    }

    SECTION("сложение числа с самим собой") {
        BigInt value(std::string("999999999"));
        value += value;
        CHECK(value.toString() == "1999999998");
    }
}

TEST_CASE("BigInt: subtraction", "[subtract]") {
    SECTION("простые случаи") {
        CHECK((BigInt(10) - BigInt(3)).toString() == "7");
        CHECK((BigInt(3) - BigInt(10)).toString() == "-7");
        CHECK((BigInt(-3) - BigInt(-10)).toString() == "7");
        CHECK((BigInt(-3) - BigInt(10)).toString() == "-13");
    }

    SECTION("одинаковые числа дают ноль") {
        const BigInt value{std::string(FIRST_BIG)};
        CHECK((value - value).isZero());
    }

    SECTION("заём через несколько цифр") {
        const BigInt power{std::string("1000000000000000000")};
        CHECK((power - 1).toString() == "999999999999999999");
    }

    SECTION("большие числа") {
        const BigInt first{std::string(FIRST_BIG)};
        const BigInt second{std::string(SECOND_BIG)};
        CHECK((first - second).toString() == "-864197532086419753208641975320");
    }

    SECTION("вычитание обычного целого и составное присваивание") {
        BigInt value(100);
        value -= 1;
        value -= BigInt(9);
        CHECK(value.toString() == "90");
        CHECK((100 - BigInt(1)).toString() == "99");
    }

    SECTION("унарные операции") {
        CHECK((-BigInt(5)).toString() == "-5");
        CHECK((-BigInt(-5)).toString() == "5");
        CHECK((-BigInt(0)).toString() == "0");
        CHECK((+BigInt(-5)).toString() == "-5");
    }
}

TEST_CASE("BigInt: multiplication", "[multiply]") {
    SECTION("знаки") {
        CHECK((BigInt(6) * BigInt(7)).toString() == "42");
        CHECK((BigInt(-6) * BigInt(7)).toString() == "-42");
        CHECK((BigInt(-6) * BigInt(-7)).toString() == "42");
    }

    SECTION("умножение на ноль") {
        const BigInt value{std::string(FIRST_BIG)};
        const BigInt product = value * 0;
        CHECK(product.isZero());
        CHECK_FALSE(product.isNegative());
        CHECK((BigInt(-5) * 0).toString() == "0");
    }

    SECTION("перенос между цифрами") {
        CHECK((BigInt(1000000000LL) * BigInt(1000000000LL)).toString() == "1000000000000000000");
        CHECK((BigInt(-1000000000LL) * BigInt(1000000000LL)).toString() == "-1000000000000000000");
    }

    SECTION("большие числа") {
        const BigInt first{std::string(FIRST_BIG)};
        const BigInt second{std::string(SECOND_BIG)};
        const std::string expected = "121932631137021795226185032733622923332237463801111263526900";
        CHECK((first * second).toString() == expected);
    }

    SECTION("умножение на обычное целое и составное присваивание") {
        BigInt value(3);
        value *= 4;
        value *= BigInt(5);
        CHECK(value.toString() == "60");
        CHECK((2 * BigInt(8)).toString() == "16");
    }

    SECTION("возведение в квадрат умножением на себя") {
        BigInt value(std::string("-30000"));
        value *= value;
        CHECK(value.toString() == "900000000");
    }
}

TEST_CASE("BigInt: division and remainder", "[divide]") {
    SECTION("целые частные") {
        CHECK((BigInt(42) / BigInt(6)).toString() == "7");
        CHECK((BigInt(42) % BigInt(6)).toString() == "0");
    }

    SECTION("знаки как в C++: частное к нулю, остаток по знаку делимого") {
        CHECK((BigInt(7) / BigInt(2)).toString() == "3");
        CHECK((BigInt(-7) / BigInt(2)).toString() == "-3");
        CHECK((BigInt(7) / BigInt(-2)).toString() == "-3");
        CHECK((BigInt(-7) / BigInt(-2)).toString() == "3");
        CHECK((BigInt(7) % BigInt(2)).toString() == "1");
        CHECK((BigInt(-7) % BigInt(2)).toString() == "-1");
        CHECK((BigInt(7) % BigInt(-2)).toString() == "1");
        CHECK((BigInt(-7) % BigInt(-2)).toString() == "-1");
    }

    SECTION("делимое меньше делителя") {
        CHECK((BigInt(3) / BigInt(10)).isZero());
        CHECK((BigInt(3) % BigInt(10)).toString() == "3");
        CHECK((BigInt(0) / BigInt(10)).isZero());
    }

    SECTION("большие числа") {
        const BigInt first{std::string(FIRST_BIG)};
        const BigInt second{std::string(SECOND_BIG)};
        const auto [quotient, remainder] = second.divMod(first);
        CHECK(quotient.toString() == "8");
        CHECK(remainder.toString() == "9000000000900000000090");
    }

    SECTION("многоцифровой делитель") {
        const BigInt dividend{std::string("10000000000000000000000000000000000012345")};
        const BigInt divisor{std::string("100000000000000000007")};
        const auto [quotient, remainder] = dividend.divMod(divisor);
        CHECK(quotient.toString() == "99999999999999999993");
        CHECK(remainder.toString() == "12394");
    }

    SECTION("цифра частного на границе системы счисления") {
        const BigInt dividend{std::string("1000000000000000000000000000")};
        const BigInt divisor{std::string("1000000001")};
        const auto [quotient, remainder] = dividend.divMod(divisor);
        CHECK(quotient.toString() == "999999999000000000");
        CHECK(remainder.toString() == "1000000000");
    }

    SECTION("деление на обычное целое и составное присваивание") {
        BigInt value(100);
        value /= 7;
        CHECK(value.toString() == "14");
        value = 100;
        value %= BigInt(7);
        CHECK(value.toString() == "2");
        CHECK((100 / BigInt(5)).toString() == "20");
    }

    SECTION("деление на ноль") {
        CHECK_THROWS_AS(BigInt(1) / BigInt(0), std::domain_error);
        CHECK_THROWS_AS(BigInt(1) % BigInt(0), std::domain_error);
        CHECK_THROWS_AS(BigInt(1).divMod(BigInt(0)), std::domain_error);
    }
}

TEST_CASE("BigInt: increment and decrement", "[increment]") {
    SECTION("префиксный инкремент возвращает новое значение") {
        BigInt value(9);
        CHECK((++value).toString() == "10");
        CHECK(value.toString() == "10");
    }

    SECTION("постфиксный инкремент возвращает старое значение") {
        BigInt value(9);
        CHECK((value++).toString() == "9");
        CHECK(value.toString() == "10");
    }

    SECTION("префиксный декремент") {
        BigInt value(0);
        CHECK((--value).toString() == "-1");
        CHECK(value.toString() == "-1");
    }

    SECTION("постфиксный декремент") {
        BigInt value(1);
        CHECK((value--).toString() == "1");
        CHECK(value.toString() == "0");
        CHECK_FALSE(value.isNegative());
    }

    SECTION("инкремент через границу цифры") {
        BigInt value(std::string("999999999"));
        ++value;
        CHECK(value.toString() == "1000000000");
    }
}

TEST_CASE("BigInt: cast to long long", "[convert]") {
    SECTION("значения в диапазоне") {
        CHECK(static_cast<long long>(BigInt(0)) == 0);
        CHECK(static_cast<long long>(BigInt(12345)) == 12345);
        CHECK(static_cast<long long>(BigInt(-12345)) == -12345);
        CHECK(static_cast<long long>(BigInt(LLONG_MAX_VALUE)) == LLONG_MAX_VALUE);
        CHECK(static_cast<long long>(BigInt(LLONG_MIN_VALUE)) == LLONG_MIN_VALUE);
    }

    SECTION("переполнение вверх и вниз") {
        const BigInt tooBig{std::string("9223372036854775808")};
        const BigInt tooSmall{std::string("-9223372036854775809")};
        CHECK_THROWS_AS(static_cast<long long>(tooBig), std::overflow_error);
        CHECK_THROWS_AS(static_cast<long long>(tooSmall), std::overflow_error);
    }

    SECTION("число, не помещающееся даже в unsigned long long") {
        const BigInt huge{std::string(FIRST_BIG)};
        CHECK_THROWS_AS(static_cast<long long>(huge), std::overflow_error);
        CHECK_THROWS_AS(static_cast<long long>(-huge), std::overflow_error);
    }
}

TEST_CASE("BigInt: stream I/O", "[stream]") {
    SECTION("вывод") {
        std::ostringstream out;
        out << BigInt(std::string("-" + FIRST_BIG));
        CHECK(out.str() == "-" + FIRST_BIG);
    }

    SECTION("чтение нескольких чисел") {
        std::istringstream in("  42   -17 " + SECOND_BIG);
        BigInt first;
        BigInt second;
        BigInt third;
        in >> first >> second >> third;
        CHECK(first == 42);
        CHECK(second == -17);
        CHECK(third.toString() == SECOND_BIG);
    }

    SECTION("неверный формат ставит failbit") {
        std::istringstream in("12x");
        BigInt value(5);
        in >> value;
        CHECK(in.fail());
        CHECK(value == 5);
    }

    SECTION("пустой поток ставит failbit") {
        std::istringstream in("");
        BigInt value;
        in >> value;
        CHECK(in.fail());
    }

    SECTION("запись и чтение возвращают то же число") {
        const BigInt original{std::string("-" + SECOND_BIG)};
        std::stringstream stream;
        stream << original;
        BigInt restored;
        stream >> restored;
        CHECK(restored == original);
    }
}

TEST_CASE("BigInt: random arithmetic comparison", "[random]") {
    std::mt19937_64 generator(RANDOM_SEED);
    std::uniform_int_distribution<long long> distribution(-SMALL_RANGE, SMALL_RANGE);

    for (int iteration = 0; iteration < RANDOM_ITERATIONS; ++iteration) {
        const long long left = distribution(generator);
        const long long right = distribution(generator);
        const BigInt bigLeft(left);
        const BigInt bigRight(right);

        REQUIRE(bigLeft + bigRight == left + right);
        REQUIRE(bigLeft - bigRight == left - right);
        REQUIRE(bigLeft * bigRight == left * right);
        REQUIRE((bigLeft < bigRight) == (left < right));
        if (right != 0) {
            REQUIRE(bigLeft / bigRight == left / right);
            REQUIRE(bigLeft % bigRight == left % right);
        }
    }
}

TEST_CASE("BigInt: identities for large numbers", "[random]") {
    std::mt19937_64 generator(RANDOM_SEED);
    std::uniform_int_distribution<int> digit(0, 9);
    const auto randomNumber = [&](int length) {
        std::string text(1, static_cast<char>('1' + digit(generator) % 9));
        for (int i = 1; i < length; ++i) {
            text += static_cast<char>('0' + digit(generator));
        }
        return BigInt(text);
    };

    for (int iteration = 0; iteration < 200; ++iteration) {
        const BigInt dividend = randomNumber(60 + iteration % 30);
        const BigInt divisor = randomNumber(5 + iteration % 40);
        const auto [quotient, remainder] = dividend.divMod(divisor);

        REQUIRE(quotient * divisor + remainder == dividend);
        REQUIRE(remainder >= 0);
        REQUIRE(remainder < divisor);
        REQUIRE((dividend + divisor) - divisor == dividend);
    }
}
