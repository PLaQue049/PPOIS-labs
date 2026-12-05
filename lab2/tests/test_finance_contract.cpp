#include <catch2/catch_test_macros.hpp>

#include "Contract.h"
#include "Exceptions.h"
#include "Finance.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

namespace {

std::shared_ptr<RentalContract> makeContract(const std::shared_ptr<RentalItem>& item, int days = 5) {
    return std::make_shared<RentalContract>(1, support::customer(), item, support::periodOf(day(2026, 11, 18), days),
                                            Money::fromUnits(2500), Deposit(Money::fromUnits(1000)));
}

}  // namespace

TEST_CASE("CashMethod: cash receipt and refund", "[payment]") {
    CashMethod cash;
    cash.charge(Money::fromUnits(500));
    CHECK(cash.collected() == Money::fromUnits(500));
    cash.refund(Money::fromUnits(200));
    CHECK(cash.collected() == Money::fromUnits(300));
    CHECK(cash.label() == "Наличные");
    CHECK_THROWS_AS(cash.charge(Money()), PaymentException);
    CHECK_THROWS_AS(cash.refund(Money::fromUnits(1000)), PaymentException);
}

TEST_CASE("CardMethod: charging and topping up", "[payment]") {
    CardMethod card("4111111111111111", "IVAN PETROV", Money::fromUnits(1000));
    card.charge(Money::fromUnits(400));
    CHECK(card.balance() == Money::fromUnits(600));
    card.refund(Money::fromUnits(100));
    card.topUp(Money::fromUnits(50));
    CHECK(card.balance() == Money::fromUnits(750));
    CHECK(card.maskedNumber() == "************1111");
    CHECK(card.label() == "Карта ************1111");
    CHECK(card.holder() == "IVAN PETROV");
    CHECK_THROWS_AS(card.charge(Money::fromUnits(5000)), InsufficientFundsException);
    CHECK_THROWS_AS(card.topUp(Money()), PaymentException);
}

TEST_CASE("CardMethod: invalid card", "[payment]") {
    CHECK_THROWS_AS(CardMethod("123", "X", Money()), PaymentException);
    CHECK_THROWS_AS(CardMethod("41111111111111aa", "X", Money()), PaymentException);
    CHECK_THROWS_AS(CardMethod("4111111111111111", "", Money()), PaymentException);
}

TEST_CASE("Payment: processing a payment", "[payment]") {
    auto card = std::make_shared<CardMethod>("4111111111111111", "X", Money::fromUnits(1000));
    Payment payment(1, 7, Money::fromUnits(400), card, support::today());
    CHECK(payment.status() == PaymentStatus::Pending);
    payment.process();
    CHECK(payment.isSettled());
    CHECK(card->balance() == Money::fromUnits(600));
    CHECK_THROWS_AS(payment.process(), InvalidStateException);
    payment.refund();
    CHECK(payment.status() == PaymentStatus::Refunded);
    CHECK(card->balance() == Money::fromUnits(1000));
    CHECK_THROWS_AS(payment.refund(), InvalidStateException);
    CHECK(payment.id() == 1);
    CHECK(payment.contractId() == 7);
    CHECK(payment.amount() == Money::fromUnits(400));
    CHECK(payment.method() == card);
    CHECK(payment.paidOn() == support::today());
}

TEST_CASE("Payment: failure and settlement from deposit", "[payment]") {
    auto card = std::make_shared<CardMethod>("4111111111111111", "X", Money::fromUnits(100));
    Payment failing(1, 1, Money::fromUnits(400), card, support::today());
    CHECK_THROWS_AS(failing.process(), InsufficientFundsException);
    CHECK(failing.status() == PaymentStatus::Failed);
    Payment fromDeposit(2, 1, Money::fromUnits(50), card, support::today());
    fromDeposit.settleFromDeposit();
    CHECK(fromDeposit.isSettled());
    CHECK_THROWS_AS(fromDeposit.settleFromDeposit(), InvalidStateException);
    CHECK(card->balance() == Money::fromUnits(100));
}

TEST_CASE("Deposit: holding, withholding, release", "[deposit]") {
    Deposit deposit(Money::fromUnits(1000));
    CHECK(deposit.status() == DepositStatus::NotHeld);
    CHECK_THROWS_AS(deposit.withhold(Money(1)), DepositException);
    CHECK_THROWS_AS(deposit.release(), DepositException);
    deposit.hold();
    CHECK(deposit.isHeld());
    CHECK_THROWS_AS(deposit.hold(), DepositException);
    deposit.withhold(Money::fromUnits(300));
    CHECK(deposit.withheld() == Money::fromUnits(300));
    CHECK(deposit.refundable() == Money::fromUnits(700));
    CHECK_THROWS_AS(deposit.withhold(Money::fromUnits(800)), DepositException);
    CHECK_THROWS_AS(deposit.withhold(Money(-1)), DepositException);
    CHECK(deposit.release() == Money::fromUnits(700));
    CHECK(deposit.status() == DepositStatus::Released);
    CHECK(deposit.amount() == Money::fromUnits(1000));
    CHECK_THROWS_AS(Deposit(Money(-1)), DepositException);
}

TEST_CASE("Penalty: penalties", "[penalty]") {
    Penalty late = Penalty::forLateReturn(5, Money::fromUnits(600), 3);
    CHECK(late.amount() == Money::fromUnits(1800));
    CHECK(late.reason() == "Просрочка возврата, дней: 3");
    CHECK(late.contractId() == 5);
    CHECK(late.effectiveAmount() == Money::fromUnits(1800));
    CHECK_FALSE(late.isWaived());
    late.waive();
    CHECK(late.isWaived());
    CHECK(late.effectiveAmount().isZero());
    CHECK_THROWS_AS(Penalty(1, "x", Money(-1)), PaymentException);
}

TEST_CASE("InvoiceLine and Invoice: lines and totals", "[invoice]") {
    CHECK(InvoiceLine("Скидка", Money(-100)).isDiscount());
    CHECK_FALSE(InvoiceLine("Аренда", Money(100)).isDiscount());
    Invoice invoice(1, 7, support::today());
    invoice.addLine("Аренда", Money::fromUnits(1000));
    invoice.addLine("Шлем", Money::fromUnits(100));
    CHECK(invoice.total() == Money::fromUnits(1100));
    invoice.applyDiscount(10, "Скидка 10%");
    CHECK(invoice.total() == Money::fromUnits(990));
    invoice.addTax(TaxCalculator(20));
    CHECK(invoice.total() == Money::fromUnits(1188));
    CHECK(invoice.lineCount() == 4);
    CHECK(invoice.lines().front().description() == "Аренда");
    CHECK(invoice.id() == 1);
    CHECK(invoice.contractId() == 7);
    CHECK(invoice.issuedOn() == support::today());
}

TEST_CASE("Invoice: payment", "[invoice]") {
    Invoice invoice(1, 7, support::today());
    invoice.addLine("Аренда", Money(100));
    CHECK_FALSE(invoice.isPaid());
    invoice.markPaid();
    CHECK(invoice.isPaid());
    CHECK_THROWS_AS(invoice.markPaid(), InvalidStateException);
    CHECK_THROWS_AS(invoice.addLine("Ещё", Money(1)), InvalidStateException);
}

TEST_CASE("Ledger: payment accounting", "[ledger]") {
    Ledger ledger;
    CHECK(ledger.nextPaymentId() == 1);
    auto cash = std::make_shared<CashMethod>();
    auto paid = std::make_shared<Payment>(1, 10, Money::fromUnits(500), cash, day(2026, 11, 18));
    auto refunded = std::make_shared<Payment>(2, 10, Money::fromUnits(200), cash, day(2026, 11, 19));
    auto other = std::make_shared<Payment>(3, 11, Money::fromUnits(100), cash, day(2026, 12, 25));
    for (const auto& payment : {paid, refunded, other}) {
        payment->process();
        ledger.record(payment);
    }
    refunded->refund();
    CHECK(ledger.count() == 3);
    CHECK(ledger.nextPaymentId() == 4);
    CHECK(ledger.totalIncome() == Money::fromUnits(600));
    CHECK(ledger.refundedTotal() == Money::fromUnits(200));
    CHECK(ledger.incomeOn(support::periodOf(day(2026, 11, 1), 30)) == Money::fromUnits(500));
    CHECK(ledger.paymentsOf(10).size() == 2);
    CHECK(ledger.paymentsOf(99).empty());
}

TEST_CASE("ContractStatus: names", "[contract]") {
    CHECK(toString(ContractStatus::Draft) == "Черновик");
    CHECK(toString(ContractStatus::Active) == "Действует");
    CHECK(toString(ContractStatus::Closed) == "Закрыт");
    CHECK(toString(ContractStatus::Cancelled) == "Отменён");
}

TEST_CASE("RentalContract: lifecycle", "[contract]") {
    const auto contract = makeContract(support::bicycle());
    CHECK(contract->status() == ContractStatus::Draft);
    CHECK_THROWS_AS(contract->close(support::today()), InvalidStateException);
    contract->activate();
    CHECK(contract->isActive());
    CHECK_THROWS_AS(contract->activate(), InvalidStateException);
    CHECK_THROWS_AS(contract->cancel(), InvalidStateException);
    contract->close(day(2026, 11, 23));
    CHECK(contract->status() == ContractStatus::Closed);
    CHECK(contract->overdueDays(day(2027, 1, 1)) == 0);
}

TEST_CASE("RentalContract: draft cancellation and data access", "[contract]") {
    const auto contract = makeContract(support::bicycle());
    contract->cancel();
    CHECK(contract->status() == ContractStatus::Cancelled);
    CHECK(contract->id() == 1);
    CHECK(contract->customer()->id() == 1);
    CHECK(contract->item()->id() == 1);
    CHECK(contract->totalPrice() == Money::fromUnits(2500));
    CHECK(contract->deposit().amount() == Money::fromUnits(1000));
    const RentalContract& constRef = *contract;
    CHECK(constRef.deposit().amount() == Money::fromUnits(1000));
    CHECK(contract->plannedDays() == 5);
}

TEST_CASE("RentalContract: terms and overdue", "[contract]") {
    const auto contract = makeContract(support::bicycle());
    contract->activate();
    CHECK(contract->remainingDays(day(2026, 11, 20)) == 3);
    CHECK(contract->remainingDays(day(2026, 12, 1)) == 0);
    CHECK(contract->overdueDays(day(2026, 11, 22)) == 0);
    CHECK(contract->overdueDays(day(2026, 11, 26)) == 3);
    CHECK_FALSE(contract->isOverdueOn(day(2026, 11, 23)));
    CHECK(contract->isOverdueOn(day(2026, 11, 24)));
}

TEST_CASE("RentalContract: extension", "[contract]") {
    const auto contract = makeContract(support::bicycle());
    CHECK_THROWS_AS(contract->extend(2, Money(100)), InvalidStateException);
    contract->activate();
    contract->extend(2, Money::fromUnits(1000));
    CHECK(contract->plannedDays() == 7);
    CHECK(contract->totalPrice() == Money::fromUnits(3500));
    CHECK_THROWS_AS(contract->extend(0, Money(1)), InvalidPeriodException);
    CHECK_THROWS_AS(contract->extend(40, Money(1)), InvalidPeriodException);
}

TEST_CASE("ContractRegistry: storage and queries", "[contract]") {
    ContractRegistry registry;
    const auto customer = support::customer(1);
    const auto bike = support::bicycle(1);
    const auto car = support::car(2);
    const auto first = registry.open(customer, bike, support::periodOf(day(2026, 11, 10), 3), Money(100), Deposit(Money(10)));
    const auto second = registry.open(customer, car, support::periodOf(day(2026, 11, 10), 5), Money(200), Deposit(Money(20)));
    first->activate();
    second->activate();
    CHECK(registry.find(1) == first);
    CHECK_THROWS_AS(registry.find(9), ContractNotFoundException);
    CHECK(registry.all().size() == 2);
    CHECK(registry.activeCount() == 2);
    CHECK(registry.activeOf(1).size() == 2);
    CHECK(registry.activeOf(5).empty());
    CHECK(registry.byItem(2).size() == 1);
    CHECK(registry.overdueOn(day(2026, 11, 14)).size() == 1);
    first->close(day(2026, 11, 13));
    CHECK(registry.activeCount() == 1);
}
