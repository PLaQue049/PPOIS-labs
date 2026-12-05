#ifndef RENTAL_FINANCE_H
#define RENTAL_FINANCE_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Dates.h"
#include "Money.h"
#include "Pricing.h"

namespace rental {

/// Способ оплаты (абстрактный класс).
class PaymentMethod {
public:
    virtual ~PaymentMethod() = default;

    /// Списывает сумму. @throws PaymentException или InsufficientFundsException при отказе.
    virtual void charge(const Money& amount) = 0;
    /// Возвращает сумму. @throws PaymentException при отказе.
    virtual void refund(const Money& amount) = 0;
    /// Название способа оплаты для вывода.
    virtual std::string label() const = 0;
};

/// Оплата наличными.
class CashMethod : public PaymentMethod {
public:
    const Money& collected() const { return collected_; }

    void charge(const Money& amount) override;
    void refund(const Money& amount) override;
    std::string label() const override;

private:
    Money collected_;
};

/// Оплата банковской картой.
class CardMethod : public PaymentMethod {
public:
    /// @throws PaymentException если номер карты не из 16 цифр или владелец не указан.
    CardMethod(std::string number, std::string holder, const Money& balance);

    const std::string& holder() const { return holder_; }
    const Money& balance() const { return balance_; }

    void charge(const Money& amount) override;
    void refund(const Money& amount) override;
    std::string label() const override;
    /// Пополняет баланс. @throws PaymentException при неположительной сумме.
    void topUp(const Money& amount);
    /// Номер карты с маской, видны последние четыре цифры.
    std::string maskedNumber() const;

private:
    std::string number_;
    std::string holder_;
    Money balance_;
};

/// Состояние платежа.
enum class PaymentStatus { Pending, Completed, Refunded, Failed };

/// Платёж по договору.
class Payment {
public:
    Payment(int id, int contractId, const Money& amount, std::shared_ptr<PaymentMethod> method, const Date& paidOn);

    int id() const { return id_; }
    int contractId() const { return contractId_; }
    const Money& amount() const { return amount_; }
    const std::shared_ptr<PaymentMethod>& method() const { return method_; }
    PaymentStatus status() const { return status_; }
    const Date& paidOn() const { return paidOn_; }

    /// Проводит платёж. При отказе способа оплаты платёж получает статус Failed, исключение пробрасывается.
    void process();
    /// Засчитывает платёж за счёт удержанного залога, без списания со способа оплаты.
    void settleFromDeposit();
    /// Возвращает деньги по проведённому платежу. @throws InvalidStateException если платёж не проведён.
    void refund();
    /// Проведён ли платёж успешно.
    bool isSettled() const;

private:
    int id_;
    int contractId_;
    Money amount_;
    std::shared_ptr<PaymentMethod> method_;
    PaymentStatus status_ = PaymentStatus::Pending;
    Date paidOn_;
};

/// Состояние залога.
enum class DepositStatus { NotHeld, Held, Released };

/// Залог за предмет проката.
class Deposit {
public:
    /// @throws DepositException при отрицательной сумме.
    explicit Deposit(const Money& amount);

    const Money& amount() const { return amount_; }
    const Money& withheld() const { return withheld_; }
    DepositStatus status() const { return status_; }

    /// Принимает залог. @throws DepositException если он уже принят.
    void hold();
    /// Удерживает часть залога (например, за повреждения). @throws DepositException при ошибке.
    void withhold(const Money& amount);
    /// Сколько залога можно вернуть клиенту.
    Money refundable() const;
    /// Возвращает залог клиенту и возвращает сумму к выдаче. @throws DepositException если залог не принят.
    Money release();
    /// Принят ли залог.
    bool isHeld() const;

private:
    Money amount_;
    Money withheld_;
    DepositStatus status_ = DepositStatus::NotHeld;
};

/// Штраф по договору.
class Penalty {
public:
    /// @throws PaymentException если сумма отрицательна.
    Penalty(int contractId, std::string reason, const Money& amount);

    int contractId() const { return contractId_; }
    const std::string& reason() const { return reason_; }
    const Money& amount() const { return amount_; }
    bool isWaived() const { return waived_; }

    /// Создаёт штраф за просрочку возврата.
    static Penalty forLateReturn(int contractId, const Money& feePerDay, int lateDays);
    /// Списывает штраф.
    void waive();
    /// Сумма штрафа с учётом списания.
    Money effectiveAmount() const;

private:
    int contractId_;
    std::string reason_;
    Money amount_;
    bool waived_ = false;
};

/// Строка счёта.
class InvoiceLine {
public:
    InvoiceLine(std::string description, const Money& amount);

    const std::string& description() const { return description_; }
    const Money& amount() const { return amount_; }

    /// Является ли строка скидкой (отрицательная сумма).
    bool isDiscount() const;

private:
    std::string description_;
    Money amount_;
};

/// Счёт по договору аренды.
class Invoice {
public:
    Invoice(int id, int contractId, const Date& issuedOn);

    int id() const { return id_; }
    int contractId() const { return contractId_; }
    const Date& issuedOn() const { return issuedOn_; }
    const std::vector<InvoiceLine>& lines() const { return lines_; }
    bool isPaid() const { return paid_; }

    /// Добавляет строку. @throws InvalidStateException если счёт оплачен.
    void addLine(const std::string& description, const Money& amount);
    /// Итоговая сумма счёта.
    Money total() const;
    /// Добавляет строку скидки в процентах от текущей суммы.
    void applyDiscount(int percentValue, const std::string& label);
    /// Добавляет строку с НДС.
    void addTax(const TaxCalculator& calculator);
    /// Отмечает счёт оплаченным. @throws InvalidStateException если он уже оплачен.
    void markPaid();
    /// Число строк.
    std::size_t lineCount() const;

private:
    int id_;
    int contractId_;
    Date issuedOn_;
    std::vector<InvoiceLine> lines_;
    bool paid_ = false;
};

/// Журнал платежей.
class Ledger {
public:
    /// Добавляет платёж в журнал.
    void record(const std::shared_ptr<Payment>& payment);
    /// Следующий свободный номер платежа.
    int nextPaymentId() const;
    /// Сумма всех проведённых платежей.
    Money totalIncome() const;
    /// Сумма платежей, проведённых в указанный период.
    Money incomeOn(const Period& period) const;
    /// Сумма возвращённых платежей.
    Money refundedTotal() const;
    /// Платежи по договору.
    std::vector<std::shared_ptr<Payment>> paymentsOf(int contractId) const;
    /// Число записей.
    std::size_t count() const;

private:
    std::vector<std::shared_ptr<Payment>> payments_;
    int nextPaymentId_ = 1;
};

}  // namespace rental

#endif  // RENTAL_FINANCE_H
