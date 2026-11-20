#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <stdexcept>
#include <string>

#include "Set.h"

using sets::Element;
using sets::Set;

namespace {

    constexpr std::size_t MODERATE_DEPTH = 100;
    constexpr std::size_t EXCESSIVE_DEPTH = 1000;

    std::string nestedText(std::size_t depth) {
        return std::string(depth, '{') + std::string(depth, '}');
    }

}  // namespace

TEST_CASE("Parser: parse set from string", "[parse]") {
    SECTION("пример из задания") {
        const Set set = Set::parse("{a, b, c, {a, b}, {}, {a, {c}}}");
        CHECK(set.cardinality() == 6);
        CHECK(set.toString() == "{a, b, c, {a, b}, {}, {a, {c}}}");
        CHECK(set[Set{ "a", "b" }]);
        CHECK(set[Set{}]);
        CHECK(set[Set{ "a", Set{"c"} }]);
        CHECK_FALSE(set[Set{ "c" }]);
    }

    SECTION("пустое множество") {
        CHECK(Set::parse("{}").isEmpty());
        CHECK(Set::parse("{ }").isEmpty());
    }

    SECTION("пробелы вокруг элементов не важны") {
        CHECK(Set::parse("  {  a ,b\t,\n{ c }  }  ") == Set{ "a", "b", Set{"c"} });
    }

    SECTION("повторы сливаются") {
        CHECK(Set::parse("{a, a, b}").cardinality() == 2);
        CHECK(Set::parse("{{a, b}, {b, a}}").cardinality() == 1);
    }

    SECTION("запись и разбор взаимно обратны") {
        // ИСПРАВЛЕНО: добавлено Element{} для корректного создания вложенного множества {{c}}
        const Set original{ "a", Set{"b", Set{}}, Set{Element{Set{"c"}}} };
        CHECK(Set::parse(original.toString()) == original);
    }

    SECTION("атомы могут содержать цифры и знаки") {
        CHECK(Set::parse("{x1, y_2, z-3}").cardinality() == 3);
    }
}

TEST_CASE("Parser: parse errors", "[parse]") {
    const char* invalidTexts[] = { "",     "a",    "{",   "}",    "{a",    "{a}}", "{a}x",
                                  "{a,}", "{,a}", "{,}", "{a b}", "{{a}", "{a,,b}", "   " };
    for (const char* text : invalidTexts) {
        INFO("текст: '" << text << "'");
        CHECK_THROWS_AS(Set::parse(text), std::invalid_argument);
    }
}

TEST_CASE("Parser: nesting depth limit", "[parse]") {
    CHECK_NOTHROW(Set::parse(nestedText(MODERATE_DEPTH)));
    CHECK_THROWS_AS(Set::parse(nestedText(EXCESSIVE_DEPTH)), std::invalid_argument);
}

TEST_CASE("Parser: error message contains position", "[parse]") {
    try {
        Set::parse("{a b}");
        FAIL("Ожидалось исключение");
    }
    catch (const std::invalid_argument& error) {
        CHECK(std::string(error.what()).find("позиция") != std::string::npos);
    }
}

TEST_CASE("Parser: stream I/O", "[stream]") {
    SECTION("вывод") {
        std::ostringstream out;
        out << Set{ "a", Set{"b"} };
        CHECK(out.str() == "{a, {b}}");
    }

    SECTION("чтение множества с пробелами") {
        std::istringstream in("  { a, {b, c} ,  d }  ");
        Set set;
        in >> set;
        CHECK_FALSE(in.fail());
        CHECK(set == Set{ "a", Set{"b", "c"}, "d" });
    }

    SECTION("чтение нескольких множеств подряд") {
        std::istringstream in("{a} {b, c}");
        Set first;
        Set second;
        in >> first >> second;
        CHECK(first == Set{ "a" });
        CHECK(second == Set{ "b", "c" });
    }

    SECTION("неверный формат ставит failbit и не меняет значение") {
        std::istringstream in("{a b}");
        Set set{ "keep" };
        in >> set;
        CHECK(in.fail());
        CHECK(set == Set{ "keep" });
    }

    SECTION("текст не начинается с фигурной скобки") {
        std::istringstream in("abc");
        Set set;
        in >> set;
        CHECK(in.fail());
    }

    SECTION("незакрытая скобка") {
        std::istringstream in("{a, {b}");
        Set set;
        in >> set;
        CHECK(in.fail());
    }

    SECTION("пустой поток") {
        std::istringstream in("");
        Set set;
        in >> set;
        CHECK(in.fail());
    }

    SECTION("запись и чтение возвращают то же множество") {
        const Set original{ "a", Set{"b", Set{}} };
        std::stringstream stream;
        stream << original;
        Set restored;
        stream >> restored;
        CHECK(restored == original);
    }
}