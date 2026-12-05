#include <catch2/catch_test_macros.hpp>

#include "Dates.h"
#include "Exceptions.h"
#include "Money.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

TEST_CASE("Date: creation and validity checking", "[date]") {
    CHECK(Date(2026, 11, 18).toString() == "2026-11-18");
    CHECK_THROWS_AS(Date(2026, 13, 1), InvalidPeriodException);
    CHECK_THROWS_AS(Date(2026, 0, 1), InvalidPeriodException);
    CHECK_THROWS_AS(Date(2026, 4, 31), InvalidPeriodException);
    CHECK_THROWS_AS(Date(2026, 2, 29), InvalidPeriodException);
    CHECK_THROWS_AS(Date(1969, 12, 31), InvalidPeriodException);
    CHECK_THROWS_AS(Date(2201, 1, 1), InvalidPeriodException);
    CHECK_NOTHROW(Date(2024, 2, 29));
}

TEST_CASE("Date: leap years and days in month", "[date]") {
    CHECK(Date::isLeapYear(2000));
    CHECK_FALSE(Date::isLeapYear(1900));
    CHECK(Date::isLeapYear(2024));
    CHECK_FALSE(Date::isLeapYear(2023));
    CHECK(Date::daysInMonth(2024, 2) == 29);
    CHECK(Date::daysInMonth(2023, 2) == 28);
    CHECK(Date::daysInMonth(2023, 12) == 31);
}

TEST_CASE("Date: day number and arithmetic", "[date]") {
    CHECK(day(1970, 1, 1).toDayNumber() == 0);
    CHECK(Date::fromDayNumber(0) == day(1970, 1, 1));
    CHECK(Date::fromDayNumber(day(2026, 11, 18).toDayNumber()) == day(2026, 11, 18));
    CHECK_THROWS_AS(Date::fromDayNumber(-1), InvalidPeriodException);
    CHECK(day(2026, 12, 30).addDays(5) == day(2027, 1, 4));
    CHECK(day(2026, 3, 1).addDays(-1) == day(2026, 2, 28));
    CHECK(day(2026, 11, 18).daysUntil(day(2026, 11, 25)) == 7);
    CHECK(day(2026, 11, 25).daysUntil(day(2026, 11, 18)) == -7);
}

TEST_CASE("Date: day of week", "[date]") {
    CHECK(day(1970, 1, 1).dayOfWeek() == 3);
    CHECK(day(2026, 11, 18).dayOfWeek() == 2);
    CHECK_FALSE(day(2026, 11, 20).isWeekend());
    CHECK(day(2026, 11, 21).isWeekend());
    CHECK(day(2026, 11, 22).isWeekend());
}

TEST_CASE("Date: string parsing", "[date]") {
    CHECK(Date::parse("2026-11-18") == day(2026, 11, 18));
    for (const char* text : {"", "2026/11/18", "2026-1-18", "abcd-ef-gh", "2026-13-01", "2026-11-181"}) {
        CHECK_THROWS_AS(Date::parse(text), InvalidPeriodException);
    }
}

TEST_CASE("Date: comparison operators", "[date]") {
    CHECK(day(2026, 1, 1) < day(2026, 1, 2));
    CHECK(day(2026, 1, 1) <= day(2026, 1, 1));
    CHECK(day(2026, 1, 2) > day(2026, 1, 1));
    CHECK(day(2026, 1, 2) >= day(2026, 1, 2));
    CHECK(day(2026, 1, 1) != day(2026, 1, 2));
}

TEST_CASE("Period: creation and properties", "[period]") {
    const Period period(day(2026, 11, 18), day(2026, 11, 21));
    CHECK(period.lengthInDays() == 3);
    CHECK(period.start() == day(2026, 11, 18));
    CHECK(period.end() == day(2026, 11, 21));
    CHECK_THROWS_AS(Period(day(2026, 11, 18), day(2026, 11, 18)), InvalidPeriodException);
    CHECK_THROWS_AS(Period(day(2026, 11, 18), day(2026, 11, 17)), InvalidPeriodException);
}

TEST_CASE("Period: overlaps and date containment", "[period]") {
    const Period base = support::periodOf(day(2026, 11, 10), 5);
    CHECK(base.overlaps(support::periodOf(day(2026, 11, 14), 3)));
    CHECK_FALSE(base.overlaps(support::periodOf(day(2026, 11, 15), 3)));
    CHECK_FALSE(base.overlaps(support::periodOf(day(2026, 11, 5), 5)));
    CHECK(base.contains(day(2026, 11, 10)));
    CHECK(base.contains(day(2026, 11, 14)));
    CHECK_FALSE(base.contains(day(2026, 11, 15)));
    CHECK_FALSE(base.contains(day(2026, 11, 9)));
}

TEST_CASE("Period: extension, shift, completion", "[period]") {
    const Period base = support::periodOf(day(2026, 11, 10), 5);
    CHECK(base.extendedBy(2).lengthInDays() == 7);
    CHECK(base.shiftedBy(3).start() == day(2026, 11, 13));
    CHECK(base.isBefore(day(2026, 11, 15)));
    CHECK_FALSE(base.isBefore(day(2026, 11, 14)));
}

TEST_CASE("Clock: date management", "[clock]") {
    Clock clock(day(2026, 11, 18));
    clock.advanceDays(2);
    CHECK(clock.today() == day(2026, 11, 20));
    clock.setToday(day(2027, 1, 1));
    CHECK(clock.today() == day(2027, 1, 1));
    CHECK_THROWS_AS(clock.advanceDays(-1), InvalidPeriodException);
}

TEST_CASE("Money: creation and arithmetic", "[money]") {
    CHECK(Money().isZero());
    CHECK(Money::fromUnits(12, 50).cents() == 1250);
    CHECK((Money(500) + Money(250)).cents() == 750);
    CHECK((Money(500) - Money(700)).cents() == -200);
    CHECK((Money(500) * 3).cents() == 1500);
    CHECK(Money(500).negated().isNegative());
    CHECK_FALSE(Money(500).isNegative());
}

TEST_CASE("Money: percentages with rounding", "[money]") {
    CHECK(Money(10000).percent(15).cents() == 1500);
    CHECK(Money(1005).percent(10).cents() == 101);
    CHECK(Money(-1005).percent(10).cents() == -101);
    CHECK(Money(100).percent(0).isZero());
}

TEST_CASE("Money: text representation and comparison", "[money]") {
    CHECK(Money::fromUnits(1234, 50).toString() == "1234.50 RUB");
    CHECK(Money(-5).toString() == "-0.05 RUB");
    CHECK(Money().toString() == "0.00 RUB");
    CHECK(Money(100) == Money(100));
    CHECK(Money(100) != Money(101));
    CHECK(Money(100) < Money(101));
    CHECK(Money(100) <= Money(100));
    CHECK(Money(101) > Money(100));
    CHECK(Money(101) >= Money(101));
    CHECK(minimum(Money(5), Money(9)) == Money(5));
    CHECK(minimum(Money(9), Money(5)) == Money(5));
}
