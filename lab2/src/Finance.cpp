#include "Finance.h"

#include <algorithm>
#include <cctype>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr std::size_t CARD_NUMBER_LENGTH = 16;
constexpr std::size_t VISIBLE_CARD_DIGITS = 4;
constexpr char MASK_SYMBOL = '*';

constexpr const char* NON_POSITIVE_MESSAGE = "Сумма должна быть положительной";
constexpr const char* REFUND_TOO_LARGE_MESSAGE = "Возврат превышает собранную сумму";
constexpr const char* BAD_CARD_MESSAGE = "Номер карты должен состоять из 16 цифр, владелец обязателен";
constexpr const char* NOT_ENOUGH_FUNDS_MESSAGE = "Недостаточно средств на карте";
constexpr const char* CASH_LABEL = "Наличные";
constexpr const char* CARD_LABEL = "Карта ";
constexpr const char* NOT_PENDING_MESSAGE = "Платёж уже обработан";
constexpr const char* NOT_SETTLED_MESSAGE = "Вернуть можно только проведённый платёж";
constexpr const char* NEGATIVE_DEPOSIT_MESSAGE = "Сумма залога не может быть отрицательной";
constexpr const char* ALREADY_HELD_MESSAGE = "Залог уже принят";
constexpr const char* NOT_HELD_MESSAGE = "Залог не принят";
constexpr const char* WITHHOLD_TOO_LARGE_MESSAGE = "Удержание превышает доступную сумму залога";
constexpr const char* NEGATIVE_PENALTY_MESSAGE = "Штраф не может быть отрицательным";
constexpr const char* LATE_RETURN_REASON = "Просрочка возврата, дней: ";
constexpr const char* INVOICE_PAID_MESSAGE = "Счёт уже оплачен";
constexpr const char* TAX_LABEL = "НДС";

void requirePositive(const Money& amount) {
    if (amount <= Money()) {
        throw PaymentException(NON_POSITIVE_MESSAGE);
    }
}

bool allDigits(const std::string& text) {
    return std::all_of(text.begin(), text.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
}

}  // namespace

void CashMethod::charge(const Money& amount) {
    requirePositive(amount);
    collected_ = collected_ + amount;
}

void CashMethod::refund(const Money& amount) {
    requirePositive(amount);
    if (amount > collected_) {
        throw PaymentException(REFUND_TOO_LARGE_MESSAGE);
    }
    collected_ = collected_ - amount;
}

std::string CashMethod::label() const {
    return CASH_LABEL;
}

CardMethod::CardMethod(std::string number, std::string holder, const Money& balance)
    : number_(std::move(number)), holder_(std::move(holder)), balance_(balance) {
    const bool numberValid = number_.size() == CARD_NUMBER_LENGTH && allDigits(number_);
    if (!numberValid || holder_.empty()) {
        throw PaymentException(BAD_CARD_MESSAGE);
    }
}

void CardMethod::charge(const Money& amount) {
    requirePositive(amount);
    if (amount > balance_) {
        throw InsufficientFundsException(NOT_ENOUGH_FUNDS_MESSAGE);
    }
    balance_ = balance_ - amount;
}

void CardMethod::refund(const Money& amount) {
    requirePositive(amount);
    balance_ = balance_ + amount;
}

std::string CardMethod::label() const {
    return CARD_LABEL + maskedNumber();
}

void CardMethod::topUp(const Money& amount) {
    requirePositive(amount);
    balance_ = balance_ + amount;
}

std::string CardMethod::maskedNumber() const {
    const std::size_t hidden = number_.size() - VISIBLE_CARD_DIGITS;
    return std::string(hidden, MASK_SYMBOL) + number_.substr(hidden);
}

Payment::Payment(int id, int contractId, const Money& amount, std::shared_ptr<PaymentMethod> method, const Date& paidOn)
    : id_(id), contractId_(contractId), amount_(amount), method_(std::move(method)), paidOn_(paidOn) {}

void Payment::process() {
    if (status_ != PaymentStatus::Pending) {
        throw InvalidStateException(NOT_PENDING_MESSAGE);
    }
    try {
        method_->charge(amount_);
    } catch (const RentalException&) {
        status_ = PaymentStatus::Failed;
        throw;
    }
    status_ = PaymentStatus::Completed;
}

void Payment::settleFromDeposit() {
    if (status_ != PaymentStatus::Pending) {
        throw InvalidStateException(NOT_PENDING_MESSAGE);
    }
    status_ = PaymentStatus::Completed;
}

void Payment::refund() {
    if (!isSettled()) {
        throw InvalidStateException(NOT_SETTLED_MESSAGE);
    }
    method_->refund(amount_);
    status_ = PaymentStatus::Refunded;
}

bool Payment::isSettled() const {
    return status_ == PaymentStatus::Completed;
}

Deposit::Deposit(const Money& amount) : amount_(amount) {
    if (amount_.isNegative()) {
        throw DepositException(NEGATIVE_DEPOSIT_MESSAGE);
    }
}

void Deposit::hold() {
    if (status_ != DepositStatus::NotHeld) {
        throw DepositException(ALREADY_HELD_MESSAGE);
    }
    status_ = DepositStatus::Held;
}

void Deposit::withhold(const Money& amount) {
    if (!isHeld()) {
        throw DepositException(NOT_HELD_MESSAGE);
    }
    if (amount.isNegative() || amount > refundable()) {
        throw DepositException(WITHHOLD_TOO_LARGE_MESSAGE);
    }
    withheld_ = withheld_ + amount;
}

Money Deposit::refundable() const {
    return amount_ - withheld_;
}

Money Deposit::release() {
    if (!isHeld()) {
        throw DepositException(NOT_HELD_MESSAGE);
    }
    status_ = DepositStatus::Released;
    return refundable();
}

bool Deposit::isHeld() const {
    return status_ == DepositStatus::Held;
}

Penalty::Penalty(int contractId, std::string reason, const Money& amount)
    : contractId_(contractId), reason_(std::move(reason)), amount_(amount) {
    if (amount_.isNegative()) {
        throw PaymentException(NEGATIVE_PENALTY_MESSAGE);
    }
}

Penalty Penalty::forLateReturn(int contractId, const Money& feePerDay, int lateDays) {
    return Penalty(contractId, LATE_RETURN_REASON + std::to_string(lateDays), feePerDay * lateDays);
}

void Penalty::waive() {
    waived_ = true;
}

Money Penalty::effectiveAmount() const {
    return waived_ ? Money() : amount_;
}

InvoiceLine::InvoiceLine(std::string description, const Money& amount)
    : description_(std::move(description)), amount_(amount) {}

bool InvoiceLine::isDiscount() const {
    return amount_.isNegative();
}

Invoice::Invoice(int id, int contractId, const Date& issuedOn) : id_(id), contractId_(contractId), issuedOn_(issuedOn) {}

void Invoice::addLine(const std::string& description, const Money& amount) {
    if (paid_) {
        throw InvalidStateException(INVOICE_PAID_MESSAGE);
    }
    lines_.emplace_back(description, amount);
}

Money Invoice::total() const {
    Money sum;
    for (const InvoiceLine& line : lines_) {
        sum = sum + line.amount();
    }
    return sum;
}

void Invoice::applyDiscount(int percentValue, const std::string& label) {
    addLine(label, total().percent(percentValue).negated());
}

void Invoice::addTax(const TaxCalculator& calculator) {
    addLine(TAX_LABEL, calculator.taxFor(total()));
}

void Invoice::markPaid() {
    if (paid_) {
        throw InvalidStateException(INVOICE_PAID_MESSAGE);
    }
    paid_ = true;
}

std::size_t Invoice::lineCount() const {
    return lines_.size();
}

void Ledger::record(const std::shared_ptr<Payment>& payment) {
    payments_.push_back(payment);
    nextPaymentId_ = std::max(nextPaymentId_, payment->id() + 1);
}

int Ledger::nextPaymentId() const {
    return nextPaymentId_;
}

Money Ledger::totalIncome() const {
    Money total;
    for (const auto& payment : payments_) {
        total = payment->isSettled() ? total + payment->amount() : total;
    }
    return total;
}

Money Ledger::incomeOn(const Period& period) const {
    Money total;
    for (const auto& payment : payments_) {
        const bool counts = payment->isSettled() && period.contains(payment->paidOn());
        total = counts ? total + payment->amount() : total;
    }
    return total;
}

Money Ledger::refundedTotal() const {
    Money total;
    for (const auto& payment : payments_) {
        const bool refunded = payment->status() == PaymentStatus::Refunded;
        total = refunded ? total + payment->amount() : total;
    }
    return total;
}

std::vector<std::shared_ptr<Payment>> Ledger::paymentsOf(int contractId) const {
    std::vector<std::shared_ptr<Payment>> result;
    for (const auto& payment : payments_) {
        if (payment->contractId() == contractId) {
            result.push_back(payment);
        }
    }
    return result;
}

std::size_t Ledger::count() const {
    return payments_.size();
}

}  // namespace rental
