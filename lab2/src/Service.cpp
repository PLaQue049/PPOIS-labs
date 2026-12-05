#include "Service.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int DEFAULT_VAT_PERCENT = 20;
constexpr int INSURANCE_COVERAGE_PERCENT = 80;
constexpr int REPAIR_DAYS = 7;
constexpr int MIN_RENTAL_DAYS = 1;

constexpr const char* DEFAULT_TARIFF_NAME = "Стандартный";
constexpr const char* DUPLICATE_PROMO_MESSAGE = "Промокод уже существует: ";
constexpr const char* UNKNOWN_PROMO_MESSAGE = "Промокод не найден: ";
constexpr const char* PROMO_EXPIRED_MESSAGE = "Промокод не действует сегодня: ";
constexpr const char* LICENSE_REQUIRED_MESSAGE = "Нужны действующие водительские права категории ";
constexpr const char* TOO_LONG_MESSAGE = "Срок аренды превышает допустимый для предмета";
constexpr const char* NOT_STARTED_MESSAGE = "Аренда по этой брони ещё не может начаться";
constexpr const char* BOOKING_INACTIVE_MESSAGE = "Бронь неактивна";
constexpr const char* DEBT_REASON = "Задолженность по договору";
constexpr const char* INSURED_MESSAGE = "Договор уже застрахован";
constexpr const char* NO_RENTAL_MESSAGE = "Отзыв можно оставить только после аренды предмета";
constexpr const char* NOT_ACTIVE_MESSAGE = "Договор не активен";
constexpr const char* CONTRACT_OPENED_TEXT = "Оформлен договор аренды №";
constexpr const char* CONTRACT_CLOSED_TEXT = "Предмет принят, договор закрыт №";
constexpr const char* DEBT_TEXT = "Не удалось списать задолженность по договору №";
constexpr const char* REPAIR_TEXT = "Ремонт после аренды";
constexpr const char* DAMAGE_REASON = "Повреждение предмета";
constexpr const char* LATE_FEE_NOTE = "Просрочка возврата";
constexpr const char* PREMIUM_TEXT = "Страховая премия";

}  // namespace

RentalService::RentalService(const Date& today)
    : clock_(today),
      tariff_(DEFAULT_TARIFF_NAME, std::make_shared<FlatPricing>(), MIN_RENTAL_DAYS),
      tax_(DEFAULT_VAT_PERCENT) {}

void RentalService::setTariff(const Tariff& tariff) {
    tariff_ = tariff;
}

void RentalService::addPromoCode(const PromoCode& promo) {
    if (promoCodes_.count(promo.code()) != 0) {
        throw InvalidPromoCodeException(DUPLICATE_PROMO_MESSAGE + promo.code());
    }
    promoCodes_.emplace(promo.code(), promo);
}

const PromoCode& RentalService::validPromo(const std::string& code) const {
    const auto found = promoCodes_.find(code);
    if (found == promoCodes_.end()) {
        throw InvalidPromoCodeException(UNKNOWN_PROMO_MESSAGE + code);
    }
    if (!found->second.isValidOn(clock_.today())) {
        throw InvalidPromoCodeException(PROMO_EXPIRED_MESSAGE + code);
    }
    return found->second;
}

void RentalService::validateRequest(const Customer& customer, const RentalItem& item, const Period& period) const {
    customer.requireCanRent(clock_.today());
    const Category& category = item.category();
    if (category.needsLicense() && !customer.hasValidLicenseFor(category.requiredLicense(), clock_.today())) {
        throw InvalidDocumentException(LICENSE_REQUIRED_MESSAGE + category.requiredLicense());
    }
    if (period.lengthInDays() > item.maxRentalDays()) {
        throw InvalidPeriodException(TOO_LONG_MESSAGE);
    }
}

Money RentalService::applyDiscounts(const Money& price, const Customer& customer, const std::string& promoCode) const {
    Money result = price - price.percent(customer.loyalty().discountPercent());
    if (!promoCode.empty()) {
        result = validPromo(promoCode).apply(result);
    }
    return result;
}

Money RentalService::quote(int customerId, int itemId, const Period& period, const std::string& promoCode) const {
    const auto customer = customers_.find(customerId);
    const auto item = inventory_.find(itemId);
    validateRequest(*customer, *item, period);
    const Money base = tariff_.quote(item->dailyRate(), period);
    return applyDiscounts(base, *customer, promoCode);
}

std::shared_ptr<Booking> RentalService::bookItem(int customerId, int itemId, const Period& period) {
    const auto customer = customers_.find(customerId);
    const auto item = inventory_.find(itemId);
    validateRequest(*customer, *item, period);
    return calendar_.book(customer, item, period, clock_.today());
}

void RentalService::cancelBooking(int bookingId) {
    calendar_.cancel(bookingId);
}

void RentalService::requireStartable(const Booking& booking) const {
    if (!booking.isActive()) {
        throw InvalidStateException(BOOKING_INACTIVE_MESSAGE);
    }
    if (booking.period().start() > clock_.today()) {
        throw InvalidPeriodException(NOT_STARTED_MESSAGE);
    }
    if (!booking.item()->isAvailable()) {
        throw ItemNotAvailableException(booking.item()->name());
    }
}

void RentalService::takePayment(int contractId, const Money& amount, const std::shared_ptr<PaymentMethod>& method) {
    auto payment = std::make_shared<Payment>(ledger_.nextPaymentId(), contractId, amount, method, clock_.today());
    ledger_.record(payment);
    payment->process();
}

void RentalService::collectPayment(RentalContract& contract, const Money& price,
                                   const std::shared_ptr<PaymentMethod>& method) {
    auto payment = std::make_shared<Payment>(ledger_.nextPaymentId(), contract.id(), price, method, clock_.today());
    ledger_.record(payment);
    try {
        payment->process();
        if (contract.deposit().amount() > Money()) {
            method->charge(contract.deposit().amount());
        }
    } catch (const RentalException&) {
        if (payment->isSettled()) {
            payment->refund();
        }
        contract.cancel();
        throw;
    }
}

void RentalService::completeStart(RentalContract& contract, Booking& booking, const Money& price,
                                  const std::shared_ptr<PaymentMethod>& method, const std::string& promoCode) {
    contract.deposit().hold();
    contract.activate();
    if (booking.status() == BookingStatus::Pending) {
        booking.confirm();
    }
    booking.complete();
    contract.item()->markRented();
    contract.customer()->loyalty().recordPurchase(price);
    if (!promoCode.empty()) {
        promoCodes_.at(promoCode).registerUse(clock_.today());
    }
    contractMethods_[contract.id()] = method;
    notifications_.send(contract.customer()->id(), CONTRACT_OPENED_TEXT + std::to_string(contract.id()), clock_.today());
}

std::shared_ptr<RentalContract> RentalService::startRental(int bookingId, const std::shared_ptr<PaymentMethod>& method,
                                                           const std::string& promoCode) {
    const auto booking = calendar_.find(bookingId);
    requireStartable(*booking);
    const auto item = booking->item();
    const Money price = quote(booking->customer()->id(), item->id(), booking->period(), promoCode);
    auto contract = contracts_.open(booking->customer(), item, booking->period(), price, Deposit(item->requiredDeposit()));
    collectPayment(*contract, price, method);
    completeStart(*contract, *booking, price, method, promoCode);
    return contract;
}

void RentalService::recordDepositPayment(const RentalContract& contract) {
    const Money withheld = contract.deposit().withheld();
    if (withheld.isZero()) {
        return;
    }
    auto payment = std::make_shared<Payment>(ledger_.nextPaymentId(), contract.id(), withheld,
                                             contractMethods_.at(contract.id()), clock_.today());
    payment->settleFromDeposit();
    ledger_.record(payment);
}

void RentalService::chargeExtra(const RentalContract& contract, const Money& amount) {
    if (amount <= Money()) {
        return;
    }
    try {
        takePayment(contract.id(), amount, contractMethods_.at(contract.id()));
    } catch (const InsufficientFundsException&) {
        contract.customer()->block(DEBT_REASON);
        notifications_.send(contract.customer()->id(), DEBT_TEXT + std::to_string(contract.id()), clock_.today());
    }
}

Money RentalService::settleDamage(RentalContract& contract, ReturnReport& report, const ReturnCondition& condition) {
    if (!condition.damaged) {
        return Money();
    }
    report.addPenalty(Penalty(contract.id(), DAMAGE_REASON, condition.damageCost));
    DamageClaim claim(nextClaimId_++, contract.id(), report.report(), condition.damageCost);
    claim.approve();
    const auto policy = policies_.find(contract.id());
    const InsurancePolicy* insurance = policy == policies_.end() ? nullptr : &policy->second;
    return claim.settle(contract.deposit(), insurance, clock_.today());
}

void RentalService::scheduleRepair(const RentalItem& item, const ReturnCondition& condition) {
    const auto stored = inventory_.find(item.id());
    stored->sendToMaintenance();
    maintenance_.schedule(item.id(), REPAIR_TEXT, condition.damageCost, clock_.today().addDays(REPAIR_DAYS));
}

void RentalService::settleReturn(RentalContract& contract, ReturnReport& report, const ReturnCondition& condition) {
    Money extraDue = settleDamage(contract, report, condition);
    if (report.isLate()) {
        const Penalty late = Penalty::forLateReturn(contract.id(), contract.item()->lateFeePerDay(), report.lateDays());
        report.addPenalty(late);
        const Money fromDeposit = minimum(late.amount(), contract.deposit().refundable());
        contract.deposit().withhold(fromDeposit);
        extraDue = extraDue + late.amount() - fromDeposit;
    }
    recordDepositPayment(contract);
    const Money refund = contract.deposit().release();
    if (refund > Money()) {
        contractMethods_.at(contract.id())->refund(refund);
    }
    chargeExtra(contract, extraDue);
}

std::shared_ptr<ReturnReport> RentalService::returnItem(int contractId, const ReturnCondition& condition) {
    const auto contract = contracts_.find(contractId);
    const Date today = clock_.today();
    contract->close(today);
    const auto item = contract->item();
    item->markReturned(condition.wearAdded);
    const ConditionReport state(item->id(), today, item->wearLevel(), condition.notes, condition.damaged);
    auto report = std::make_shared<ReturnReport>(contract, today, state);
    settleReturn(*contract, *report, condition);
    if (state.requiresRepair()) {
        scheduleRepair(*item, condition);
    }
    notifications_.send(contract->customer()->id(), CONTRACT_CLOSED_TEXT + std::to_string(contractId), today);
    return report;
}

void RentalService::extendRental(int contractId, int days) {
    const auto contract = contracts_.find(contractId);
    if (!contract->isActive()) {
        throw InvalidStateException(NOT_ACTIVE_MESSAGE);
    }
    const Period extra(contract->period().end(), contract->period().end().addDays(days));
    if (!calendar_.isFree(contract->item()->id(), extra)) {
        throw BookingConflictException(contract->item()->name());
    }
    const Money cost = contract->item()->dailyRate() * days;
    contract->extend(days, cost);
    takePayment(contractId, cost, contractMethods_.at(contractId));
}

InsurancePolicy RentalService::insureContract(int contractId) {
    const auto contract = contracts_.find(contractId);
    if (!contract->isActive()) {
        throw InvalidStateException(NOT_ACTIVE_MESSAGE);
    }
    if (policies_.count(contractId) != 0) {
        throw InvalidStateException(INSURED_MESSAGE);
    }
    const Money premium = InsurancePolicy::premiumFor(contract->totalPrice());
    takePayment(contractId, premium, contractMethods_.at(contractId));
    const InsurancePolicy policy(nextPolicyId_++, contractId, INSURANCE_COVERAGE_PERCENT, premium, contract->period());
    policies_.emplace(contractId, policy);
    notifications_.send(contract->customer()->id(), std::string(PREMIUM_TEXT) + ": " + premium.toString(), clock_.today());
    return policy;
}

MaintenanceTask& RentalService::sendToMaintenance(int itemId, const std::string& description, const Money& estimate) {
    inventory_.find(itemId)->sendToMaintenance();
    return maintenance_.schedule(itemId, description, estimate, clock_.today().addDays(REPAIR_DAYS));
}

void RentalService::finishMaintenance(int taskId, const Money& actualCost) {
    const int itemId = maintenance_.task(taskId).itemId();
    maintenance_.completeTask(taskId, actualCost);
    inventory_.find(itemId)->completeMaintenance();
}

void RentalService::leaveReview(int customerId, int itemId, int rating, const std::string& text) {
    const auto history = contracts_.byItem(itemId);
    const bool rented = std::any_of(history.begin(), history.end(), [customerId](const auto& contract) {
        return contract->customer()->id() == customerId && contract->status() == ContractStatus::Closed;
    });
    if (!rented) {
        throw InvalidReviewException(NO_RENTAL_MESSAGE);
    }
    reviews_.add(Review(customerId, itemId, rating, text, clock_.today()));
}

void RentalService::advanceDays(int days) {
    clock_.advanceDays(days);
    calendar_.expireStale(clock_.today());
    for (const auto& contract : overdueContracts()) {
        notifications_.notifyOverdue(*contract, clock_.today());
    }
}

std::vector<std::shared_ptr<RentalContract>> RentalService::overdueContracts() const {
    return contracts_.overdueOn(clock_.today());
}

}  // namespace rental
