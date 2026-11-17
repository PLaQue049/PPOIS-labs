#include <catch2/catch_test_macros.hpp>

#include <sstream>
#include <stdexcept>
#include <string>

#include "sets/Set.h"

using sets::Element;
using sets::Set;

TEST_CASE("Element: атомы", "[element]") {
    SECTION("создание атома из const char* и std::string") {
        const Element fromLiteral("a");
        const Element fromString(std::string("abc"));
        CHECK_FALSE(fromLiteral.isSet());
        CHECK(fromLiteral.atom() == "a");
        CHECK(fromString.toString() == "abc");
    }

    SECTION("недопустимые атомы отвергаются") {
        for (const char* text : {"", " ", "a b", "a,b", "{a", "a}", "\t"}) {
            CHECK_THROWS_AS(Element(text), std::invalid_argument);
        }
        CHECK_THROWS_AS(Element(std::string()), std::invalid_argument);
    }

    SECTION("атом нельзя прочитать как множество") {
        CHECK_THROWS_AS(Element("a").asSet(), std::logic_error);
    }
}

TEST_CASE("Element: вложенные множества", "[element]") {
    const Element nested(Set{"a", "b"});

    SECTION("элемент-множество") {
        CHECK(nested.isSet());
        CHECK(nested.asSet().cardinality() == 2);
        CHECK(nested.toString() == "{a, b}");
    }

    SECTION("множество нельзя прочитать как атом") {
        CHECK_THROWS_AS(nested.atom(), std::logic_error);
    }
}

TEST_CASE("Element: равенство", "[element]") {
    CHECK(Element("a") == Element("a"));
    CHECK(Element("a") != Element("b"));
    CHECK(Element(Set{"a", "b"}) == Element(Set{"b", "a"}));
    CHECK(Element(Set{"a"}) != Element(Set{"b"}));
    CHECK(Element("a") != Element(Set{"a"}));
    CHECK(Element(Set{"a"}) != Element("a"));
}

TEST_CASE("Element: копирование и перемещение", "[element][copy]") {
    const Element original(Set{"a", Set{"b"}});

    SECTION("конструктор копирования делает независимую копию") {
        Element copy(original);
        CHECK(copy == original);
        CHECK(&copy.asSet() != &original.asSet());
    }

    SECTION("копия атома") {
        const Element atom("x");
        const Element copy(atom);
        CHECK(copy == atom);
    }

    SECTION("присваивание копированием") {
        Element target("z");
        target = original;
        CHECK(target == original);
        CHECK(&target.asSet() != &original.asSet());
    }

    SECTION("присваивание множества атому и обратно") {
        Element target(Set{"p"});
        target = Element("q");
        CHECK_FALSE(target.isSet());
        CHECK(target.atom() == "q");
    }

    SECTION("самоприсваивание") {
        Element value(original);
        const Element& alias = value;
        value = alias;
        CHECK(value == original);
    }

    SECTION("перемещение") {
        Element source(original);
        const Element moved(std::move(source));
        CHECK(moved == original);
        Element target("t");
        target = Element(original);
        CHECK(target == original);
    }
}

TEST_CASE("Element: разбор и вывод", "[element]") {
    SECTION("разбор атома и множества") {
        CHECK(Element::parse("a") == Element("a"));
        CHECK(Element::parse("  {a, {b}}  ") == Element(Set{"a", Set{"b"}}));
    }

    SECTION("ошибки разбора") {
        for (const char* text : {"", "a b", "{a", "{a}}", ",", "a,"}) {
            CHECK_THROWS_AS(Element::parse(text), std::invalid_argument);
        }
    }

    SECTION("вывод в поток") {
        std::ostringstream out;
        out << Element(Set{"a", Set{}});
        CHECK(out.str() == "{a, {}}");
    }
}
