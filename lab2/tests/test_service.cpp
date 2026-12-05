#include <catch2/catch_test_macros.hpp>

#include "Exceptions.h"
#include "Service.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

namespace {

constexpr long long CARD_BALANCE = 10000;

struct Shop {
    RentalService service{support::today()};
    std::shared_ptr<Customer> customer;
    std::shared_ptr<RentalItem> bike;

    Shop() {
        customer = service.customers().registerCustomer("Иван Петров", day(1990, 5, 17), support::contact(), support::address());
        bike = support::bicycle(1, 500);
        service.inventory().add(bike);
    }

    std::shared_ptr<CardMethod> card(long long rubles = CARD_BALANCE) const {
        return std::make_shared<CardMethod>("4111111111111111", "IVAN PETROV", Money::fromUnits(rubles));
    }

    std::shared_ptr<RentalContract> rent(const std::shared_ptr<CardMethod>& method, int days = 3) {
        const auto booking = service.bookItem(customer->id(), bike->id(), support::periodOf(support::today(), days));
        return service.startRental(booking->id(), method);
    }
};

}  // namespace

TEST_CASE("Service: full rental cycle without violations", "[service]") {
    Shop shop;
    const auto card = shop.card();
    const auto contract = shop.rent(card);
    CHECK(contract->isActive());
    CHECK(contract->totalPrice() == Money::fromUnits(1500));
    CHECK(shop.bike->status() == ItemStatus::Rented);
    CHECK(card->balance() == Money::fromUnits(CARD_BALANCE - 1500 - 1250));
    CHECK(shop.service.ledger().totalIncome() == Money::fromUnits(1500));
    CHECK(shop.customer->loyalty().totalSpent() == Money::fromUnits(1500));
    CHECK(shop.service.notifications().unreadFor(shop.customer->id()).size() == 1);

    const auto report = shop.service.returnItem(contract->id(), ReturnCondition{});
    CHECK_FALSE(report->isLate());
    CHECK(contract->status() == ContractStatus::Closed);
    CHECK(shop.bike->isAvailable());
    CHECK(card->balance() == Money::fromUnits(CARD_BALANCE - 1500));
    CHECK(shop.service.calendar().activeCount() == 0);
}

TEST_CASE("Service: overdue covered by deposit", "[service]") {
    Shop shop;
    const auto card = shop.card();
    const auto contract = shop.rent(card);
    shop.service.advanceDays(5);
    CHECK(shop.service.overdueContracts().size() == 1);
    CHECK(shop.service.notifications().unreadFor(shop.customer->id()).size() == 2);
    const auto report = shop.service.returnItem(contract->id(), ReturnCondition{});
    CHECK(report->lateDays() == 2);
    CHECK(report->totalPenalties() == Money::fromUnits(1200));
    CHECK(card->balance() == Money::fromUnits(CARD_BALANCE - 1500 - 1200));
    CHECK(shop.service.ledger().totalIncome() == Money::fromUnits(2700));
}

TEST_CASE("Service: overdue exceeding deposit is paid extra", "[service]") {
    Shop shop;
    const auto card = shop.card();
    const auto contract = shop.rent(card);
    shop.service.advanceDays(7);
    shop.service.returnItem(contract->id(), ReturnCondition{});
    CHECK(card->balance() == Money::fromUnits(CARD_BALANCE - 1500 - 2400));
    CHECK_FALSE(shop.customer->isBlocked());
}

TEST_CASE("Service: unpaid debt blocks customer", "[service]") {
    Shop shop;
    const auto card = shop.card(2800);
    const auto contract = shop.rent(card);
    shop.service.advanceDays(7);
    shop.service.returnItem(contract->id(), ReturnCondition{});
    CHECK(shop.customer->isBlocked());
    CHECK(shop.service.notifications().unreadFor(shop.customer->id()).size() >= 2);
}

TEST_CASE("Service: damage with insurance", "[service]") {
    Shop shop;
    const auto card = shop.card();
    const auto contract = shop.rent(card);
    const InsurancePolicy policy = shop.service.insureContract(contract->id());
    CHECK(policy.premium() == Money::fromUnits(120));
    CHECK_THROWS_AS(shop.service.insureContract(contract->id()), InvalidStateException);

    ReturnCondition condition;
    condition.wearAdded = 10;
    condition.damaged = true;
    condition.damageCost = Money::fromUnits(1000);
    condition.notes = "Погнуто колесо";
    const auto report = shop.service.returnItem(contract->id(), condition);
    CHECK(report->hasDamage());
    CHECK(card->balance() == Money::fromUnits(CARD_BALANCE - 1500 - 120 - 200));
    CHECK(shop.bike->status() == ItemStatus::Maintenance);
    CHECK(shop.service.maintenance().pendingCount() == 1);
    shop.service.finishMaintenance(1, Money::fromUnits(150));
    CHECK(shop.bike->isAvailable());
    CHECK(shop.service.maintenance().totalCost() == Money::fromUnits(150));
}

TEST_CASE("Service: damage without insurance exceeding deposit", "[service]") {
    Shop shop;
    const auto card = shop.card();
    const auto contract = shop.rent(card);
    ReturnCondition condition;
    condition.damaged = true;
    condition.damageCost = Money::fromUnits(2000);
    shop.service.returnItem(contract->id(), condition);
    CHECK(card->balance() == Money::fromUnits(CARD_BALANCE - 1500 - 2000));
}

TEST_CASE("Service: payment failure cancels contract", "[service]") {
    Shop shop;
    const auto poor = shop.card(100);
    const auto booking = shop.service.bookItem(shop.customer->id(), 1, support::periodOf(support::today(), 3));
    CHECK_THROWS_AS(shop.service.startRental(booking->id(), poor), InsufficientFundsException);
    CHECK(shop.service.contracts().all().front()->status() == ContractStatus::Cancelled);
    CHECK(shop.bike->isAvailable());
    CHECK(booking->isActive());
}

TEST_CASE("Service: deposit charge failed - rental is rolled back", "[service]") {
    Shop shop;
    const auto card = shop.card(2000);
    const auto booking = shop.service.bookItem(shop.customer->id(), 1, support::periodOf(support::today(), 3));
    CHECK_THROWS_AS(shop.service.startRental(booking->id(), card), InsufficientFundsException);
    CHECK(card->balance() == Money::fromUnits(2000));
    CHECK(shop.service.ledger().refundedTotal() == Money::fromUnits(1500));
}

TEST_CASE("Service: zero deposit", "[service]") {
    Shop shop;
    const auto free = std::make_shared<Bicycle>(5, "Бесплатный залог", Category("Акция", "", 0), Money::fromUnits(100), 50, false);
    shop.service.inventory().add(free);
    const auto booking = shop.service.bookItem(shop.customer->id(), 5, support::periodOf(support::today(), 2));
    const auto card = shop.card(1000);
    const auto contract = shop.service.startRental(booking->id(), card);
    CHECK(contract->deposit().amount().isZero());
    shop.service.returnItem(contract->id(), ReturnCondition{});
    CHECK(card->balance() == Money::fromUnits(800));
}

TEST_CASE("Service: booking restrictions", "[service]") {
    Shop shop;
    shop.service.inventory().add(support::car(2));
    const Period period = support::periodOf(support::today(), 3);
    CHECK_THROWS_AS(shop.service.bookItem(shop.customer->id(), 2, period), InvalidDocumentException);
    shop.customer->attachLicense(support::license("B"));
    CHECK_NOTHROW(shop.service.bookItem(shop.customer->id(), 2, period));
    CHECK_THROWS_AS(shop.service.bookItem(shop.customer->id(), 2, support::periodOf(support::today(), 15)), InvalidPeriodException);
    CHECK_THROWS_AS(shop.service.bookItem(shop.customer->id(), 2, support::periodOf(support::today().addDays(1), 2)), BookingConflictException);
    shop.customer->block("долг");
    CHECK_THROWS_AS(shop.service.bookItem(shop.customer->id(), 1, period), CustomerBlockedException);
    CHECK_THROWS_AS(shop.service.bookItem(99, 1, period), CustomerNotFoundException);
    CHECK_THROWS_AS(shop.service.bookItem(1, 99, period), ItemNotFoundException);
}

TEST_CASE("Service: price calculation with discounts and promo code", "[service]") {
    Shop shop;
    const Period period = support::periodOf(support::today(), 3);
    shop.service.addPromoCode(PromoCode("SALE10", 10, support::periodOf(support::today(), 30), 1));
    CHECK_THROWS_AS(shop.service.addPromoCode(PromoCode("SALE10", 10, period, 1)), InvalidPromoCodeException);
    CHECK(shop.service.quote(1, 1, period) == Money::fromUnits(1500));
    CHECK(shop.service.quote(1, 1, period, "SALE10") == Money::fromUnits(1350));
    CHECK_THROWS_AS(shop.service.quote(1, 1, period, "NOPE"), InvalidPromoCodeException);
    shop.service.addPromoCode(PromoCode("OLD", 10, support::periodOf(day(2026, 1, 1), 5), 1));
    CHECK_THROWS_AS(shop.service.quote(1, 1, period, "OLD"), InvalidPromoCodeException);
    shop.customer->loyalty().recordPurchase(Money::fromUnits(10000));
    CHECK(shop.service.quote(1, 1, period) == Money::fromUnits(1425));
}

TEST_CASE("Service: promo code is consumed on rental", "[service]") {
    Shop shop;
    shop.service.addPromoCode(PromoCode("ONCE", 10, support::periodOf(support::today(), 30), 1));
    const auto booking = shop.service.bookItem(1, 1, support::periodOf(support::today(), 2));
    const auto contract = shop.service.startRental(booking->id(), shop.card(), "ONCE");
    CHECK(contract->totalPrice() == Money::fromUnits(900));
    CHECK_THROWS_AS(shop.service.quote(1, 1, support::periodOf(support::today(), 2), "ONCE"), InvalidPromoCodeException);
}

TEST_CASE("Service: tariff change", "[service]") {
    Shop shop;
    shop.service.setTariff(Tariff("Недельный", std::make_shared<DiscountPricing>(10, 20), 1));
    CHECK(shop.service.tariff().name() == "Недельный");
    CHECK(shop.service.quote(1, 1, support::periodOf(support::today(), 7)) == Money::fromUnits(3150));
    CHECK(shop.service.tax().vatPercent() == 20);
}

TEST_CASE("Service: rental start conditions", "[service]") {
    Shop shop;
    const auto future = shop.service.bookItem(1, 1, support::periodOf(support::today().addDays(5), 2));
    CHECK_THROWS_AS(shop.service.startRental(future->id(), shop.card()), InvalidPeriodException);
    shop.service.cancelBooking(future->id());
    CHECK_THROWS_AS(shop.service.startRental(future->id(), shop.card()), InvalidStateException);
    const auto booking = shop.service.bookItem(1, 1, support::periodOf(support::today(), 2));
    shop.bike->markRented();
    CHECK_THROWS_AS(shop.service.startRental(booking->id(), shop.card()), ItemNotAvailableException);
    CHECK_THROWS_AS(shop.service.startRental(99, shop.card()), BookingNotFoundException);
}

TEST_CASE("Service: rental extension", "[service]") {
    Shop shop;
    const auto card = shop.card();
    const auto contract = shop.rent(card);
    shop.service.extendRental(contract->id(), 2);
    CHECK(contract->plannedDays() == 5);
    CHECK(shop.service.ledger().totalIncome() == Money::fromUnits(2500));
    shop.service.bookItem(1, 1, support::periodOf(support::today().addDays(5), 2));
    CHECK_THROWS_AS(shop.service.extendRental(contract->id(), 2), BookingConflictException);
    CHECK_THROWS_AS(shop.service.extendRental(99, 1), ContractNotFoundException);
}

TEST_CASE("Service: extension and insurance of inactive contract", "[service]") {
    Shop shop;
    const auto contract = shop.rent(shop.card());
    shop.service.returnItem(contract->id(), ReturnCondition{});
    CHECK_THROWS_AS(shop.service.extendRental(contract->id(), 1), InvalidStateException);
    CHECK_THROWS_AS(shop.service.insureContract(contract->id()), InvalidStateException);
    CHECK_THROWS_AS(shop.service.returnItem(contract->id(), ReturnCondition{}), InvalidStateException);
}

TEST_CASE("Service: reviews only after rental", "[service]") {
    Shop shop;
    CHECK_THROWS_AS(shop.service.leaveReview(1, 1, 5, "Хорошо"), InvalidReviewException);
    const auto contract = shop.rent(shop.card());
    CHECK_THROWS_AS(shop.service.leaveReview(1, 1, 5, "Хорошо"), InvalidReviewException);
    shop.service.returnItem(contract->id(), ReturnCondition{});
    shop.service.leaveReview(1, 1, 5, "Хорошо");
    CHECK(shop.service.reviews().count() == 1);
    CHECK_THROWS_AS(shop.service.leaveReview(1, 1, 9, "Плохая оценка"), InvalidReviewException);
}

TEST_CASE("Service: time, bookings, and maintenance", "[service]") {
    Shop shop;
    shop.service.bookItem(1, 1, support::periodOf(support::today(), 2));
    shop.service.advanceDays(5);
    CHECK(shop.service.calendar().activeCount() == 0);
    CHECK(shop.service.clock().today() == support::today().addDays(5));
    const MaintenanceTask& task = shop.service.sendToMaintenance(1, "Профилактика", Money::fromUnits(100));
    CHECK(task.id() == 1);
    CHECK(shop.bike->status() == ItemStatus::Maintenance);
    shop.service.finishMaintenance(task.id(), Money::fromUnits(90));
    CHECK(shop.bike->isAvailable());
    CHECK_THROWS_AS(shop.service.finishMaintenance(99, Money(1)), InvalidStateException);
}
