#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>

#include "cli/Cli.h"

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

TEST_CASE("Меню: запуск и выход", "[cli]") {
    SECTION("выход по нулю") {
        const std::string output = runMenuWith("0\n");
        CHECK(contains(output, "Канторовские множества"));
        CHECK(contains(output, "0. Выход"));
    }

    SECTION("конец ввода завершает работу") {
        CHECK(contains(runMenuWith(""), "Выберите пункт"));
    }

    SECTION("пробелы вокруг номера пункта допустимы") {
        CHECK(contains(runMenuWith("  3  \n0\n"), "A = {}"));
    }
}

TEST_CASE("Меню: задание и просмотр множеств", "[cli]") {
    const std::string output = runMenuWith("1\n{a, b, {c}}\n2\n{b}\n3\n0\n");
    CHECK(contains(output, "A = {a, b, {c}}"));
    CHECK(contains(output, "B = {b}"));
}

TEST_CASE("Меню: операции с элементами", "[cli]") {
    SECTION("добавление") {
        const std::string output = runMenuWith("4\na\n4\na\n3\n0\n");
        CHECK(contains(output, "Элемент добавлен в A"));
        CHECK(contains(output, "Такой элемент уже есть в A"));
        CHECK(contains(output, "A = {a}"));
    }

    SECTION("добавление вложенного множества") {
        CHECK(contains(runMenuWith("4\n{x, y}\n3\n0\n"), "A = {{x, y}}"));
    }

    SECTION("удаление") {
        const std::string output = runMenuWith("1\n{a, b}\n5\na\n5\na\n3\n0\n");
        CHECK(contains(output, "Элемент удалён из A"));
        CHECK(contains(output, "В A нет такого элемента"));
        CHECK(contains(output, "A = {b}"));
    }

    SECTION("принадлежность") {
        const std::string output = runMenuWith("1\n{a, {b}}\n6\na\n6\n{b}\n6\nb\n0\n");
        CHECK(contains(output, "a принадлежит A: да"));
        CHECK(contains(output, "{b} принадлежит A: да"));
        CHECK(contains(output, "b принадлежит A: нет"));
    }

    SECTION("мощность и пустота") {
        CHECK(contains(runMenuWith("1\n{a, b, c}\n7\n0\n"), "Мощность A: 3"));
        CHECK(contains(runMenuWith("7\n0\n"), "A пусто: да"));
        CHECK(contains(runMenuWith("1\n{a}\n7\n0\n"), "A пусто: нет"));
    }
}

TEST_CASE("Меню: операции над множествами", "[cli]") {
    const std::string setup = "1\n{a, b, c}\n2\n{b, c, d}\n";

    SECTION("объединение") {
        CHECK(contains(runMenuWith(setup + "8\n0\n"), "A + B = {a, b, c, d}"));
    }

    SECTION("пересечение") {
        CHECK(contains(runMenuWith(setup + "9\n0\n"), "A * B = {b, c}"));
    }

    SECTION("разность") {
        CHECK(contains(runMenuWith(setup + "10\n0\n"), "A - B = {a}"));
    }

    SECTION("булеан") {
        const std::string output = runMenuWith("1\n{a, b}\n11\n0\n");
        CHECK(contains(output, "4 подмножеств"));
        CHECK(contains(output, "{{}, {a}, {b}, {a, b}}"));
    }

    SECTION("равенство") {
        CHECK(contains(runMenuWith("1\n{a, b}\n2\n{b, a}\n12\n0\n"), "A == B: да"));
        CHECK(contains(runMenuWith(setup + "12\n0\n"), "A == B: нет"));
    }
}

TEST_CASE("Меню: обработка ошибок", "[cli]") {
    SECTION("неизвестный пункт") {
        CHECK(contains(runMenuWith("99\n0\n"), "Нет такого пункта меню"));
    }

    SECTION("нечисловой и пустой выбор") {
        CHECK(contains(runMenuWith("abc\n0\n"), "Нет такого пункта меню"));
        CHECK(contains(runMenuWith("\n0\n"), "Нет такого пункта меню"));
        CHECK(contains(runMenuWith("1x\n0\n"), "Нет такого пункта меню"));
    }

    SECTION("неверная запись множества") {
        CHECK(contains(runMenuWith("1\n{a b}\n0\n"), "Ошибка: "));
    }

    SECTION("неверная запись элемента") {
        CHECK(contains(runMenuWith("4\na b\n0\n"), "Ошибка: "));
    }

    SECTION("слишком большой булеан") {
        const std::string bigSet = "{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17}";
        CHECK(contains(runMenuWith("1\n" + bigSet + "\n11\n0\n"), "Ошибка: Булеан слишком велик"));
    }

    SECTION("обрыв ввода посреди команды") {
        CHECK(contains(runMenuWith("1\n"), "Ошибка: Ввод завершён"));
    }

    SECTION("после ошибки меню продолжает работать") {
        CHECK(contains(runMenuWith("1\n{a b}\n1\n{a}\n3\n0\n"), "A = {a}"));
    }
}
