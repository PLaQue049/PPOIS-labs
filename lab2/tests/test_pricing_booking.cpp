#include <catch2/catch_test_macros.hpp>

#include "Booking.h"
#include "Exceptions.h"
#include "Pricing.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

TEST_CASE("FlatPricing: суточный расчёт", "[pricing]") {
    const FlatPricing pricing;
    CHECK(pricing.price(Money::fromUnits(500), support::periodOf(day(2026, 11, 18), 3)) == Money::fromUnits(1500));
    CHECK(pricing.name() == "Стандартный");
}

TEST_CASE("DiscountPricing: скидки за длительность", "[pricing]") {
    const DiscountPricing pricing(10, 20);
    CHECK(pricing.discountForDays(3) == 0);
    CHECK(pricing.discountForDays(7) == 10);
    CHECK(pricing.discountForDays(30) == 20);
    CHECK(pricing.price(Money::fromUnits(100), support::periodOf(day(2026, 11, 1), 10)) == Money::fromUnits(900));
    CHECK(pricing.price(Money::fromUnits(100), support::periodOf(day(2026, 11, 1), 2)) == Money::fromUnits(200));
    CHECK(pricing.weeklyDiscountPercent() == 10);
    CHECK(pricing.monthlyDiscountPercent() == 20);
    CHECK(pricing.name() == "Скидки за длительную аренду");
    CHECK_THROWS_AS(DiscountPricing(-1, 5), InvalidPeriodException);
    CHECK_THROWS_AS(DiscountPricing(5, 101), InvalidPeriodException);
}

TEST_CASE("SeasonalPricing: наценка в сезон", "[pricing]") {
    const SeasonalPricing pricing(support::periodOf(day(2026, 12, 20), 10), 50);
    const Period inside = support::periodOf(day(2026, 12, 22), 2);
    const Period partly = support::periodOf(day(2026, 12, 28), 5);
    CHECK(pricing.seasonalDays(inside) == 2);
    CHECK(pricing.seasonalDays(partly) == 2);
    CHECK(pricing.price(Money::fromUnits(100), inside) == Money::fromUnits(300));
    CHECK(pricing.price(Money::fromUnits(100), support::periodOf(day(2026, 11, 1), 2)) == Money::fromUnits(200));
    CHECK(pricing.surchargePercent() == 50);
    CHECK(pricing.season().lengthInDays() == 10);
    CHECK(pricing.name() == "Сезонный");
    CHECK_THROWS_AS(SeasonalPricing(support::periodOf(day(2026, 12, 20), 10), -5), InvalidPeriodException);
}

TEST_CASE("Tariff: минимальный срок и стратегия", "[tariff]") {
    const Tariff tariff("Неделя", std::make_shared<FlatPricing>(), 3);
    CHECK(tariff.name() == "Неделя");
    CHECK(tariff.minDays() == 3);
    CHECK(tariff.policyName() == "Стандартный");
    CHECK(tariff.quote(Money::fromUnits(100), support::periodOf(day(2026, 11, 1), 3)) == Money::fromUnits(300));
    CHECK_THROWS_AS(tariff.quote(Money::fromUnits(100), support::periodOf(day(2026, 11, 1), 2)), InvalidPeriodException);
    CHECK_THROWS_AS(Tariff("X", std::make_shared<FlatPricing>(), 0), InvalidPeriodException);
}

TEST_CASE("PromoCode: действие и использование", "[promo]") {
    PromoCode promo("SALE20", 20, support::periodOf(day(2026, 11, 1), 30), 2);
    CHECK(promo.isValidOn(day(2026, 11, 18)));
    CHECK_FALSE(promo.isValidOn(day(2026, 12, 31)));
    CHECK(promo.apply(Money::fromUnits(1000)) == Money::fromUnits(800));
    CHECK(promo.remainingUses() == 2);
    promo.registerUse(day(2026, 11, 18));
    promo.registerUse(day(2026, 11, 19));
    CHECK(promo.usedCount() == 2);
    CHECK_FALSE(promo.isValidOn(day(2026, 11, 20)));
    CHECK_THROWS_AS(promo.registerUse(day(2026, 11, 20)), InvalidPromoCodeException);
    CHECK(promo.code() == "SALE20");
    CHECK(promo.discountPercent() == 20);
    CHECK(promo.usageLimit() == 2);
    CHECK(promo.validPeriod().lengthInDays() == 30);
}

TEST_CASE("PromoCode: некорректные параметры", "[promo]") {
    const Period valid = support::periodOf(day(2026, 11, 1), 30);
    CHECK_THROWS_AS(PromoCode("", 10, valid, 1), InvalidPromoCodeException);
    CHECK_THROWS_AS(PromoCode("A", 0, valid, 1), InvalidPromoCodeException);
    CHECK_THROWS_AS(PromoCode("A", 101, valid, 1), InvalidPromoCodeException);
    CHECK_THROWS_AS(PromoCode("A", 10, valid, 0), InvalidPromoCodeException);
}

TEST_CASE("TaxCalculator: налог", "[tax]") {
    const TaxCalculator tax(20);
    CHECK(tax.vatPercent() == 20);
    CHECK(tax.taxFor(Money::fromUnits(1000)) == Money::fromUnits(200));
    CHECK(tax.withTax(Money::fromUnits(1000)) == Money::fromUnits(1200));
    CHECK(tax.includedTax(Money::fromUnits(1200)) == Money::fromUnits(200));
    CHECK_THROWS_AS(TaxCalculator(-1), InvalidPeriodException);
    CHECK_THROWS_AS(TaxCalculator(101), InvalidPeriodException);
}

TEST_CASE("BookingStatus: названия", "[booking]") {
    CHECK(toString(BookingStatus::Pending) == "Ожидает подтверждения");
    CHECK(toString(BookingStatus::Confirmed) == "Подтверждена");
    CHECK(toString(BookingStatus::Cancelled) == "Отменена");
    CHECK(toString(BookingStatus::Expired) == "Истекла");
    CHECK(toString(BookingStatus::Completed) == "Завершена");
}

TEST_CASE("Booking: жизненный цикл", "[booking]") {
    Booking booking(1, support::customer(), support::bicycle(), support::periodOf(day(2026, 11, 20), 3), support::today());
    CHECK(booking.status() == BookingStatus::Pending);
    CHECK(booking.isActive());
    CHECK_THROWS_AS(booking.complete(), InvalidStateException);
    booking.confirm();
    CHECK_THROWS_AS(booking.confirm(), InvalidStateException);
    booking.complete();
    CHECK_FALSE(booking.isActive());
    CHECK_THROWS_AS(booking.cancel(), InvalidStateException);
    CHECK(booking.id() == 1);
    CHECK(booking.customer()->id() == 1);
    CHECK(booking.item()->id() == 1);
    CHECK(booking.createdOn() == support::today());
    CHECK(booking.period().lengthInDays() == 3);
}

TEST_CASE("Booking: отмена и истечение", "[booking]") {
    Booking cancelled(1, support::customer(), support::bicycle(), support::periodOf(day(2026, 11, 20), 3), support::today());
    cancelled.cancel();
    CHECK(cancelled.status() == BookingStatus::Cancelled);
    Booking stale(2, support::customer(), support::bicycle(), support::periodOf(day(2026, 11, 20), 3), support::today());
    CHECK_FALSE(stale.expireIfStale(support::today().addDays(3)));
    CHECK(stale.expireIfStale(support::today().addDays(4)));
    CHECK(stale.status() == BookingStatus::Expired);
    CHECK_FALSE(stale.expireIfStale(support::today().addDays(10)));
}

TEST_CASE("Booking: конфликт периодов", "[booking]") {
    Booking booking(1, support::customer(), support::bicycle(), support::periodOf(day(2026, 11, 20), 3), support::today());
    CHECK(booking.conflictsWith(support::periodOf(day(2026, 11, 22), 2)));
    CHECK_FALSE(booking.conflictsWith(support::periodOf(day(2026, 11, 23), 2)));
    booking.cancel();
    CHECK_FALSE(booking.conflictsWith(support::periodOf(day(2026, 11, 22), 2)));
}

TEST_CASE("BookingCalendar: бронирование и конфликты", "[calendar]") {
    BookingCalendar calendar;
    const auto customer = support::customer();
    const auto bike = support::bicycle();
    const Period period = support::periodOf(day(2026, 11, 20), 3);
    const auto booking = calendar.book(customer, bike, period, support::today());
    CHECK(booking->id() == 1);
    CHECK_THROWS_AS(calendar.book(customer, bike, support::periodOf(day(2026, 11, 21), 2), support::today()),
                    BookingConflictException);
    CHECK(calendar.isFree(bike->id(), support::periodOf(day(2026, 11, 23), 2)));
    CHECK_FALSE(calendar.isFree(bike->id(), period));
    CHECK(calendar.activeCount() == 1);
    CHECK(calendar.find(1) == booking);
    CHECK_THROWS_AS(calendar.find(7), BookingNotFoundException);
}

TEST_CASE("BookingCalendar: выборки, отмена, истечение", "[calendar]") {
    BookingCalendar calendar;
    const auto first = support::customer(1);
    const auto second = support::customer(2);
    const auto bike = support::bicycle(1);
    const auto car = support::car(2);
    calendar.book(first, bike, support::periodOf(day(2026, 11, 20), 2), support::today());
    calendar.book(second, car, support::periodOf(day(2026, 11, 20), 2), support::today());
    CHECK(calendar.bookingsForItem(1).size() == 1);
    CHECK(calendar.bookingsForCustomer(2).size() == 1);
    calendar.cancel(1);
    CHECK(calendar.activeCount() == 1);
    CHECK(calendar.expireStale(support::today().addDays(10)) == 1);
    CHECK(calendar.activeCount() == 0);
}
