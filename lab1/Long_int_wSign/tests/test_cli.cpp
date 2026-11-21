#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>

#include "Cli.h"

namespace {

std::string runMenuWith(const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    const int exitCode = cli::runMenu(in, out);
    REQUIRE(exitCode == 0);
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST_CASE("BigIntCli: exit and empty input", "[cli]") {
    SECTION("выход по нулю") {
        const std::string output = runMenuWith("0\n");
        CHECK(contains(output, "Длинное целое со знаком"));
        CHECK(contains(output, "0. Выход"));
    }

    SECTION("конец ввода завершает программу без выхода из меню") {
        const std::string output = runMenuWith("");
        CHECK(contains(output, "Выберите пункт"));
    }
}

TEST_CASE("BigIntCli: arithmetic", "[cli]") {
    SECTION("сложение") {
        CHECK(contains(runMenuWith("1\n2\n3\n0\n"), "2 + 3 = 5"));
    }

    SECTION("вычитание") {
        CHECK(contains(runMenuWith("2\n2\n3\n0\n"), "2 - 3 = -1"));
    }

    SECTION("умножение больших чисел") {
        const std::string input = "3\n1000000000000\n1000000000000\n0\n";
        CHECK(contains(runMenuWith(input), "= 1000000000000000000000000"));
    }

    SECTION("деление с остатком") {
        const std::string output = runMenuWith("4\n17\n5\n0\n");
        CHECK(contains(output, "Частное: 3"));
        CHECK(contains(output, "Остаток: 2"));
    }

    SECTION("операции с обычным целым") {
        const std::string output = runMenuWith("8\n100\n7\n0\n");
        CHECK(contains(output, "100 + 7 = 107"));
        CHECK(contains(output, "100 - 7 = 93"));
        CHECK(contains(output, "100 * 7 = 700"));
        CHECK(contains(output, "100 / 7 = 14"));
        CHECK(contains(output, "100 > 7: да"));
    }
}

TEST_CASE("BigIntCli: compare, increment, cast, factorial", "[cli]") {
    SECTION("сравнение") {
        const std::string output = runMenuWith("5\n1\n2\n0\n");
        CHECK(contains(output, "a == b: нет"));
        CHECK(contains(output, "a != b: да"));
        CHECK(contains(output, "a <  b: да"));
        CHECK(contains(output, "a >= b: нет"));
    }

    SECTION("инкремент и декремент") {
        const std::string output = runMenuWith("6\n9\n0\n");
        CHECK(contains(output, "++x = 10"));
        CHECK(contains(output, "x++ = 9, после: 10"));
        CHECK(contains(output, "--x = 8"));
        CHECK(contains(output, "x-- = 9, после: 8"));
    }

    SECTION("приведение к long long") {
        CHECK(contains(runMenuWith("7\n-12345\n0\n"), "Значение типа long long: -12345"));
    }

    SECTION("факториал") {
        CHECK(contains(runMenuWith("9\n25\n0\n"), "25! = 15511210043330985984000000"));
        CHECK(contains(runMenuWith("9\n0\n0\n"), "0! = 1"));
    }
}

TEST_CASE("BigIntCli: error handling", "[cli]") {
    SECTION("неизвестный пункт") {
        CHECK(contains(runMenuWith("77\n0\n"), "Нет такого пункта меню"));
    }

    SECTION("нечисловой выбор пункта") {
        CHECK(contains(runMenuWith("abc\n0\n"), "Нет такого пункта меню"));
    }

    SECTION("неверное число") {
        CHECK(contains(runMenuWith("1\nabc\n0\n"), "Ошибка: Не удалось прочитать число"));
    }

    SECTION("обрыв ввода посреди операции") {
        CHECK(contains(runMenuWith("1\n5"), "Ошибка: Не удалось прочитать число"));
    }

    SECTION("деление на ноль") {
        CHECK(contains(runMenuWith("4\n1\n0\n0\n"), "Ошибка: Деление на ноль"));
        CHECK(contains(runMenuWith("8\n1\n0\n0\n"), "Ошибка: Деление на ноль"));
    }

    SECTION("переполнение при приведении") {
        const std::string input = "7\n99999999999999999999\n0\n";
        CHECK(contains(runMenuWith(input), "Ошибка: Число не помещается в long long"));
    }

    SECTION("неверный аргумент факториала") {
        CHECK(contains(runMenuWith("9\n-1\n0\n"), "Ошибка: Аргумент факториала"));
        CHECK(contains(runMenuWith("9\n5000\n0\n"), "Ошибка: Аргумент факториала"));
        CHECK(contains(runMenuWith("9\nabc\n0\n"), "Ошибка: Не удалось прочитать число"));
    }

    SECTION("после ошибки меню продолжает работать") {
        CHECK(contains(runMenuWith("1\nabc\n1\n2\n3\n0\n"), "2 + 3 = 5"));
    }
}
