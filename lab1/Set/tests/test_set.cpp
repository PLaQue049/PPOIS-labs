#include <catch2/catch_test_macros.hpp>

#include <random>
#include <set>
#include <stdexcept>
#include <string>

#include "Set.h"

using sets::Element;
using sets::Set;

namespace {

    constexpr unsigned RANDOM_SEED = 20240902;
    constexpr int RANDOM_ITERATIONS = 500;
    constexpr int RANDOM_ALPHABET_SIZE = 8;
    constexpr int OVERSIZED_CARDINALITY = 17;
    constexpr std::size_t MEDIUM_CARDINALITY = 6;

    Set makeAtomSet(int count) {
        Set result;
        for (int index = 0; index < count; ++index) {
            result.add(Element("x" + std::to_string(index)));
        }
        return result;
    }

}  // namespace

TEST_CASE("Set: creation and basic properties", "[set]") {
    SECTION("пустое множество") {
        const Set empty;
        CHECK(empty.isEmpty());
        CHECK(empty.cardinality() == 0);
        CHECK(empty.toString() == "{}");
    }

    SECTION("список инициализации отбрасывает повторы") {
        const Set set{ "a", "b", "a" };
        CHECK(set.cardinality() == 2);
        CHECK_FALSE(set.isEmpty());
    }

    SECTION("множество, содержащее пустое множество, не пусто") {
        // ИСПРАВЛЕНО: добавлено Element{}
        const Set containsEmpty{ Element{Set{}} };
        CHECK(containsEmpty.cardinality() == 1);
        CHECK(containsEmpty.toString() == "{{}}");
    }
}

TEST_CASE("Set: add, remove, contains", "[set]") {
    Set set;

    SECTION("добавление") {
        CHECK(set.add("a"));
        CHECK_FALSE(set.add("a"));
        CHECK(set.add(Set{ "b" }));
        CHECK_FALSE(set.add(Set{ "b" }));
        CHECK(set.cardinality() == 2);
    }

    SECTION("добавление вложенного множества учитывает равенство без порядка") {
        CHECK(set.add(Set{ "a", "b" }));
        CHECK_FALSE(set.add(Set{ "b", "a" }));
    }

    SECTION("удаление") {
        set.add("a");
        set.add(Set{ "b" });
        CHECK(set.remove("a"));
        CHECK_FALSE(set.remove("a"));
        CHECK(set.remove(Set{ "b" }));
        CHECK(set.isEmpty());
    }

    SECTION("принадлежность через contains и []") {
        set.add("a");
        set.add(Set{ "b", "c" });
        CHECK(set.contains("a"));
        CHECK(set["a"]);
        CHECK(set[Set{ "c", "b" }]);
        CHECK_FALSE(set["b"]);
        CHECK_FALSE(set[Set{ "b" }]);
    }

    SECTION("атом и множество с тем же именем — разные элементы") {
        set.add("a");
        CHECK_FALSE(set[Set{ "a" }]);
    }
}

TEST_CASE("Set: equality", "[set]") {
    CHECK(Set{ "a", "b" } == Set{ "b", "a" });
    CHECK(Set{} == Set{});
    CHECK(Set{ "a" } != Set{ "a", "b" });
    CHECK(Set{ "a", "b" } != Set{ "a", "c" });
    CHECK(Set{ Set{"a", "b"}, "c" } == Set{ "c", Set{"b", "a"} });
    CHECK(Set{ Set{"a"} } != Set{ Set{"b"} });
}

TEST_CASE("Set: copy", "[set][copy]") {
    const Set original{ "a", Set{"b", Set{"c"}} };

    SECTION("конструктор копирования — глубокая копия") {
        Set copy(original);
        copy.add("z");
        CHECK(original.cardinality() == 2);
        CHECK(copy.cardinality() == 3);
        CHECK(copy != original);
    }

    SECTION("присваивание копированием") {
        Set target{ "q" };
        target = original;
        target.remove("a");
        CHECK(original.contains("a"));
        CHECK(target.cardinality() == 1);
    }

    SECTION("самоприсваивание") {
        Set value(original);
        const Set& alias = value;
        value = alias;
        CHECK(value == original);
    }

    SECTION("перемещение") {
        Set source(original);
        const Set moved(std::move(source));
        CHECK(moved == original);
        Set target;
        target = Set(original);
        CHECK(target == original);
    }

    SECTION("изменение исходного множества не меняет вложенную копию") {
        Set source{ "a" };
        Set holder;
        holder.add(source);
        source.add("b");
        CHECK(holder.contains(Set{ "a" }));
        CHECK_FALSE(holder.contains(Set{ "a", "b" }));
    }
}

TEST_CASE("Set: union", "[set][union]") {
    CHECK(Set{ "a", "b" } + Set{ "b", "c" } == Set{ "a", "b", "c" });
    CHECK(Set{ "a" } + Set{} == Set{ "a" });
    CHECK(Set{} + Set{} == Set{});
    // ИСПРАВЛЕНО: добавлено Element{}
    CHECK(Set{ Element{Set{"a"}} } + Set{ Element{Set{"a"}}, "b" } == Set{ Element{Set{"a"}}, "b" });

    Set accumulator{ "a" };
    accumulator += Set{ "b" };
    CHECK(accumulator == Set{ "a", "b" });
    accumulator += accumulator;
    CHECK(accumulator == Set{ "a", "b" });
}

TEST_CASE("Set: intersection", "[set][intersection]") {
    CHECK(Set{ "a", "b", "c" } *Set{ "b", "c", "d" } == Set{ "b", "c" });
    CHECK(Set{ "a" } *Set{ "b" } == Set{});
    CHECK(Set{ "a" } *Set{} == Set{});
    // ИСПРАВЛЕНО: добавлено Element{}
    CHECK(Set{ Element{Set{"a"}}, "b" } *Set{ Element{Set{"a"}} } == Set{ Element{Set{"a"}} });

    Set accumulator{ "a", "b" };
    accumulator *= Set{ "b" };
    CHECK(accumulator == Set{ "b" });
    accumulator *= accumulator;
    CHECK(accumulator == Set{ "b" });
}

TEST_CASE("Set: difference", "[set][difference]") {
    CHECK(Set{ "a", "b", "c" } - Set{ "b" } == Set{ "a", "c" });
    CHECK(Set{ "a" } - Set{ "a" } == Set{});
    CHECK(Set{ "a" } - Set{} == Set{ "a" });
    CHECK(Set{} - Set{ "a" } == Set{});
    // ИСПРАВЛЕНО: добавлено Element{}
    CHECK(Set{ Element{Set{"a"}}, "a" } - Set{ "a" } == Set{ Element{Set{"a"}} });

    Set accumulator{ "a", "b" };
    accumulator -= Set{ "a" };
    CHECK(accumulator == Set{ "b" });
    accumulator -= accumulator;
    CHECK(accumulator.isEmpty());
}

TEST_CASE("Set: powerset", "[set][powerset]") {
    SECTION("булеан пустого множества — множество из пустого множества") {
        // ИСПРАВЛЕНО: добавлено Element{}
        CHECK(Set{}.powerSet() == Set{ Element{Set{}} });
    }

    SECTION("булеан одноэлементного множества") {
        CHECK(Set{ "a" }.powerSet() == Set{ Set{}, Set{"a"} });
    }

    SECTION("булеан двухэлементного множества и порядок вывода") {
        const Set powerSet = Set{ "a", "b" }.powerSet();
        CHECK(powerSet.toString() == "{{}, {a}, {b}, {a, b}}");
    }

    SECTION("булеан содержит 2^n подмножеств") {
        const Set powerSet = makeAtomSet(static_cast<int>(MEDIUM_CARDINALITY)).powerSet();
        CHECK(powerSet.cardinality() == (std::size_t{ 1 } << MEDIUM_CARDINALITY));
    }

    SECTION("булеан множества с вложенными элементами") {
        const Set powerSet = Set{ Set{}, "a" }.powerSet();
        // ИСПРАВЛЕНО: добавлены Element{} для сложных вложенных конструкций
        CHECK(powerSet == Set{ Element{Set{}}, Element{Set{Element{Set{}}}}, Element{Set{"a"}}, Element{Set{Element{Set{}}, "a"}} });
    }

    SECTION("слишком большое множество") {
        CHECK_THROWS_AS(makeAtomSet(OVERSIZED_CARDINALITY).powerSet(), std::length_error);
    }
}

TEST_CASE("Set: iteration", "[set]") {
    const Set set{ "a", "b", "c" };
    std::string collected;
    for (const Element& element : set) {
        collected += element.toString();
    }
    CHECK(collected == "abc");
}

TEST_CASE("Set: random data comparison with std::set", "[set][random]") {
    std::mt19937 generator(RANDOM_SEED);
    std::uniform_int_distribution<int> atomIndex(0, RANDOM_ALPHABET_SIZE - 1);
    std::uniform_int_distribution<int> sizeDistribution(0, RANDOM_ALPHABET_SIZE);

    const auto randomPair = [&]() {
        Set mine;
        std::set<std::string> reference;
        const int size = sizeDistribution(generator);
        for (int i = 0; i < size; ++i) {
            const std::string atom = "e" + std::to_string(atomIndex(generator));
            mine.add(Element(atom));
            reference.insert(atom);
        }
        return std::make_pair(mine, reference);
        };
    const auto toReference = [](const Set& set) {
        std::set<std::string> result;
        for (const Element& element : set) {
            result.insert(element.atom());
        }
        return result;
        };

    for (int iteration = 0; iteration < RANDOM_ITERATIONS; ++iteration) {
        const auto [left, leftReference] = randomPair();
        const auto [right, rightReference] = randomPair();
        std::set<std::string> expectedUnion = leftReference;
        expectedUnion.insert(rightReference.begin(), rightReference.end());
        std::set<std::string> expectedIntersection;
        std::set<std::string> expectedDifference;
        for (const std::string& atom : leftReference) {
            (rightReference.count(atom) != 0 ? expectedIntersection : expectedDifference).insert(atom);
        }

        REQUIRE(left.cardinality() == leftReference.size());
        REQUIRE(toReference(left + right) == expectedUnion);
        REQUIRE(toReference(left * right) == expectedIntersection);
        REQUIRE(toReference(left - right) == expectedDifference);
        REQUIRE((left == right) == (leftReference == rightReference));
    }
}