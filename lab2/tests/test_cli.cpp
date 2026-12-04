#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <string>

#include "Cli.h"
#include "TestSupport.h"

namespace {

std::string runCli(const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    const int exitCode = cli::runMenu(in, out, support::today());
    REQUIRE(exitCode == 0);
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST_CASE("Меню: запуск и выход", "[cli]") {
    const std::string output = runCli("0\n");
    CHECK(contains(output, "=== Прокат ==="));
    CHECK(contains(output, "17. Отправить предмет на обслуживание"));
    CHECK(contains(output, "0. Выход"));
    CHECK(contains(runCli(""), "Выберите пункт"));
}

TEST_CASE("Меню: демо-данные и просмотр", "[cli]") {
    const std::string output = runCli("1\n4\n6\n0\n");
    CHECK(contains(output, "Созданы 2 клиента"));
    CHECK(contains(output, "1. Иван Петров, *******4567, Standard"));
    CHECK(contains(output, "Велосипед Trek FX 3"));
    CHECK(contains(output, "Автомобиль Kia Rio"));
}

TEST_CASE("Меню: полный сценарий аренды", "[cli]") {
    const std::string script =
        "1\n"
        "7\n1\n1\n2026-11-18\n3\n\n"
        "8\n1\n1\n2026-11-18\n3\n"
        "9\n1\nWELCOME10\n1\n"
        "12\n"
        "11\n1\n1\n"
        "14\n10\n"
        "13\n"
        "10\n1\n5\nн\nвсё хорошо\n"
        "15\n1\n1\n5\nОтлично\n"
        "16\n2026-11-01\n60\n"
        "17\n1\nСмазка цепи\n100\n"
        "0\n";
    const std::string output = runCli(script);
    CHECK(contains(output, "Стоимость аренды: 1500.00 RUB"));
    CHECK(contains(output, "Бронь создана, номер 1"));
    CHECK(contains(output, "Договор №1 оформлен, стоимость 1350.00 RUB"));
    CHECK(contains(output, "№1 Иван Петров — Trek FX 3"));
    CHECK(contains(output, "Аренда продлена"));
    CHECK(contains(output, "Сегодня: 2026-11-28"));
    CHECK(contains(output, "Договор №1, клиент Иван Петров, просрочка 6 дн."));
    CHECK(contains(output, "просрочка 6 дн., штрафы 3600.00 RUB"));
    CHECK(contains(output, "Спасибо за отзыв"));
    CHECK(contains(output, "выручка"));
    CHECK(contains(output, "Задача обслуживания №1 создана"));
}

TEST_CASE("Меню: оплата картой и повреждение", "[cli]") {
    const std::string script =
        "1\n"
        "8\n1\n1\n2026-11-18\n2\n"
        "9\n1\n\n2\n4111111111111111\nIVAN PETROV\n10000\n"
        "10\n1\n20\nд\n500\nПоцарапана рама\n"
        "0\n";
    const std::string output = runCli(script);
    CHECK(contains(output, "Договор №1 оформлен"));
    CHECK(contains(output, "есть повреждения"));
    CHECK(contains(output, "штрафы 500.00 RUB"));
}

TEST_CASE("Меню: регистрация клиента и удостоверение", "[cli]") {
    const std::string script =
        "2\nПётр Сидоров\n1985-03-04\n+7 912 555-66-77\npetr@mail.ru\nКазань\nБаумана\n5\n420000\n"
        "3\n1\n99 99 999999\nB\n2020-01-01\n2035-01-01\n"
        "4\n"
        "0\n";
    const std::string output = runCli(script);
    CHECK(contains(output, "Клиент зарегистрирован, номер 1"));
    CHECK(contains(output, "Удостоверение прикреплено"));
    CHECK(contains(output, "1. Пётр Сидоров"));
}

TEST_CASE("Меню: добавление предметов всех типов", "[cli]") {
    const std::string script =
        "5\n1\nВелик\n500\n54\nд\n"
        "5\n2\nАвто\n3000\nA1\n5\n1000\n"
        "5\n3\nПерфоратор\n700\n1800\nд\n"
        "5\n4\nСамокат\n400\n25\n"
        "6\n"
        "0\n";
    const std::string output = runCli(script);
    CHECK(contains(output, "Предмет добавлен, номер 4"));
    CHECK(contains(output, "Электровелосипед Велик"));
    CHECK(contains(output, "Автомобиль Авто [A1]"));
    CHECK(contains(output, "Инструмент Перфоратор, 1800 Вт"));
    CHECK(contains(output, "Самокат Самокат, до 25 км/ч"));
}

TEST_CASE("Меню: просроченных договоров нет", "[cli]") {
    CHECK(contains(runCli("13\n0\n"), "Просроченных договоров нет"));
}

TEST_CASE("Меню: обработка ошибок", "[cli]") {
    SECTION("неизвестный и нечисловой пункт") {
        CHECK(contains(runCli("99\n0\n"), "Нет такого пункта меню"));
        CHECK(contains(runCli("abc\n0\n"), "Нет такого пункта меню"));
        CHECK(contains(runCli("\n0\n"), "Нет такого пункта меню"));
    }

    SECTION("неверное число и дата") {
        CHECK(contains(runCli("14\nабв\n0\n"), "Ошибка: Ожидалось целое число"));
        CHECK(contains(runCli("7\n1\n1\n2026/11/18\n0\n"), "Ошибка: Дата должна иметь формат"));
    }

    SECTION("неизвестный тип предмета") {
        CHECK(contains(runCli("5\n9\n0\n"), "Ошибка: Нужно выбрать один из предложенных вариантов"));
    }

    SECTION("ошибки предметной области") {
        CHECK(contains(runCli("7\n1\n1\n2026-11-18\n3\n\n0\n"), "Ошибка: Клиент не найден"));
        CHECK(contains(runCli("1\n8\n2\n2\n2026-11-18\n3\n0\n"), "Ошибка: Нужны действующие водительские права"));
        CHECK(contains(runCli("2\n\n0\n"), "Ошибка: "));
    }

    SECTION("обрыв ввода посреди команды") {
        CHECK(contains(runCli("14\n"), "Ошибка: Ввод завершён"));
    }

    SECTION("после ошибки меню продолжает работать") {
        CHECK(contains(runCli("14\nабв\n1\n0\n"), "Созданы 2 клиента"));
    }
}
