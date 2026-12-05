#include <catch2/catch_test_macros.hpp>

#include "Exceptions.h"
#include "Feedback.h"
#include "Reports.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

TEST_CASE("Review: ratings and short text", "[review]") {
    const Review good(1, 5, 5, "Отличный велосипед, очень доволен поездкой", support::today());
    CHECK(good.isPositive());
    CHECK_FALSE(good.isNegative());
    CHECK(good.shortText(15) == "Отличный вел...");
    CHECK(good.shortText(1000) == good.text());
    CHECK(good.shortText(2) == good.text());
    const Review bad(1, 5, 2, "Плохо", support::today());
    CHECK(bad.isNegative());
    CHECK_FALSE(bad.isPositive());
    CHECK(good.customerId() == 1);
    CHECK(good.itemId() == 5);
    CHECK(good.rating() == 5);
    CHECK(good.writtenOn() == support::today());
    CHECK_THROWS_AS(Review(1, 5, 0, "x", support::today()), InvalidReviewException);
    CHECK_THROWS_AS(Review(1, 5, 6, "x", support::today()), InvalidReviewException);
}

TEST_CASE("ReviewBoard: average ratings and ranking", "[review]") {
    ReviewBoard board;
    CHECK(board.averageRating(1) == 0.0);
    CHECK(board.positiveShare(1) == 0.0);
    board.add(Review(1, 1, 5, "a", support::today()));
    board.add(Review(2, 1, 3, "b", support::today()));
    board.add(Review(3, 2, 4, "c", support::today()));
    board.add(Review(4, 3, 1, "d", support::today()));
    CHECK(board.count() == 4);
    CHECK(board.averageRating(1) == 4.0);
    CHECK(board.positiveShare(1) == 0.5);
    CHECK(board.reviewsFor(1).size() == 2);
    CHECK(board.reviewsFor(9).empty());
    const std::vector<int> top = board.topRated(2);
    REQUIRE(top.size() == 2);
    CHECK(top[0] == 1);
    CHECK(top[1] == 2);
    CHECK(board.topRated(10).size() == 3);
}

TEST_CASE("Notification: read status and age", "[notification]") {
    Notification notification(1, "Привет", support::today());
    CHECK_FALSE(notification.isRead());
    notification.markRead();
    CHECK(notification.isRead());
    CHECK_FALSE(notification.isOlderThan(support::today().addDays(5), 5));
    CHECK(notification.isOlderThan(support::today().addDays(6), 5));
    CHECK(notification.recipientId() == 1);
    CHECK(notification.text() == "Привет");
    CHECK(notification.createdOn() == support::today());
}

TEST_CASE("NotificationCenter: sending and purging", "[notification]") {
    NotificationCenter center;
    center.send(1, "Первое", support::today());
    center.send(1, "Второе", support::today().addDays(10));
    center.send(2, "Чужое", support::today());
    CHECK(center.count() == 3);
    CHECK(center.unreadFor(1).size() == 2);
    center.markAllRead(1);
    CHECK(center.unreadFor(1).empty());
    CHECK(center.unreadFor(2).size() == 1);
    CHECK(center.purgeOlderThan(support::today().addDays(11), 5) == 2);
    CHECK(center.count() == 1);
}

TEST_CASE("NotificationCenter: overdue notification", "[notification]") {
    NotificationCenter center;
    RentalContract contract(5, support::customer(3), support::bicycle(), support::periodOf(day(2026, 11, 18), 2),
                            Money(100), Deposit(Money(10)));
    center.notifyOverdue(contract, support::today());
    const auto unread = center.unreadFor(3);
    REQUIRE(unread.size() == 1);
    CHECK(unread[0]->text().find("№5") != std::string::npos);
}

TEST_CASE("ReportGenerator: empty data", "[report]") {
    const ContractRegistry contracts;
    const Ledger ledger;
    const Inventory inventory;
    const ReportGenerator reports(contracts, ledger, inventory);
    const Period period = support::periodOf(day(2026, 11, 1), 10);
    CHECK(reports.revenue(period).isZero());
    CHECK(reports.utilization(period) == 0.0);
    CHECK(reports.overdueReport(support::today()).empty());
    CHECK(reports.mostRentedItem() == nullptr);
    CHECK(reports.averageContractPrice().isZero());
}

TEST_CASE("ReportGenerator: reports based on data", "[report]") {
    ContractRegistry contracts;
    Ledger ledger;
    Inventory inventory;
    const auto bike = support::bicycle(1);
    const auto car = support::car(2);
    inventory.add(bike);
    inventory.add(car);
    const auto customer = support::customer(1, "Иван");
    const auto first = contracts.open(customer, bike, support::periodOf(day(2026, 11, 10), 5), Money::fromUnits(1000), Deposit(Money(1)));
    const auto second = contracts.open(customer, bike, support::periodOf(day(2026, 11, 16), 2), Money::fromUnits(500), Deposit(Money(1)));
    const auto draft = contracts.open(customer, car, support::periodOf(day(2026, 11, 10), 5), Money::fromUnits(3000), Deposit(Money(1)));
    first->activate();
    second->activate();
    auto cash = std::make_shared<CashMethod>();
    auto payment = std::make_shared<Payment>(1, 1, Money::fromUnits(1500), cash, day(2026, 11, 12));
    payment->process();
    ledger.record(payment);
    const ReportGenerator reports(contracts, ledger, inventory);
    const Period period = support::periodOf(day(2026, 11, 10), 10);
    CHECK(reports.revenue(period) == Money::fromUnits(1500));
    CHECK(reports.utilization(period) == 0.35);
    CHECK(reports.mostRentedItem() == bike);
    CHECK(reports.averageContractPrice() == Money::fromUnits(1500));
    const auto lines = reports.overdueReport(day(2026, 11, 17));
    REQUIRE(lines.size() == 1);
    CHECK(lines[0].find("Договор №1") != std::string::npos);
    CHECK(reports.summary(period).find("выручка 1500.00 RUB") != std::string::npos);
    CHECK(reports.summary(period).find("загрузка 35%") != std::string::npos);
    CHECK(draft->status() == ContractStatus::Draft);
}
