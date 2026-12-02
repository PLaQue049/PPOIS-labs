#ifndef RENTAL_CONTRACT_H
#define RENTAL_CONTRACT_H

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Customer.h"
#include "Dates.h"
#include "Finance.h"
#include "Items.h"

namespace rental {

/// Состояние договора аренды.
enum class ContractStatus { Draft, Active, Closed, Cancelled };

/// Название статуса договора для вывода.
std::string toString(ContractStatus status);

/// Договор аренды.
class RentalContract {
public:
    RentalContract(int id, std::shared_ptr<Customer> customer, std::shared_ptr<RentalItem> item, const Period& period,
                   const Money& totalPrice, const Deposit& deposit);

    int id() const { return id_; }
    const std::shared_ptr<Customer>& customer() const { return customer_; }
    const std::shared_ptr<RentalItem>& item() const { return item_; }
    const Period& period() const { return period_; }
    const Money& totalPrice() const { return totalPrice_; }
    Deposit& deposit() { return deposit_; }
    const Deposit& deposit() const { return deposit_; }
    ContractStatus status() const { return status_; }

    /// Активирует договор. @throws InvalidStateException если он не черновик.
    void activate();
    /// Закрывает договор с датой возврата. @throws InvalidStateException если он не активен.
    void close(const Date& returnedOn);
    /// Отменяет черновик. @throws InvalidStateException если договор уже активирован.
    void cancel();
    /// Продлевает аренду. @throws InvalidPeriodException если срок превысит допустимый для предмета.
    void extend(int days, const Money& extraCost);
    /// Активен ли договор.
    bool isActive() const;
    /// Плановая длительность в днях.
    int plannedDays() const;
    /// Сколько дней осталось до планового возврата (ноль, если срок вышел).
    int remainingDays(const Date& today) const;
    /// Сколько дней просрочки (по дате возврата или по текущей дате).
    int overdueDays(const Date& today) const;
    /// Просрочен ли активный договор на указанную дату.
    bool isOverdueOn(const Date& today) const;

private:
    int id_;
    std::shared_ptr<Customer> customer_;
    std::shared_ptr<RentalItem> item_;
    Period period_;
    Money totalPrice_;
    Deposit deposit_;
    ContractStatus status_ = ContractStatus::Draft;
    std::optional<Date> returnedOn_;
};

/// Реестр договоров.
class ContractRegistry {
public:
    /// Создаёт договор-черновик и присваивает ему номер.
    std::shared_ptr<RentalContract> open(const std::shared_ptr<Customer>& customer,
                                         const std::shared_ptr<RentalItem>& item, const Period& period,
                                         const Money& totalPrice, const Deposit& deposit);
    /// @throws ContractNotFoundException если договора нет.
    std::shared_ptr<RentalContract> find(int id) const;
    /// Активные договоры клиента.
    std::vector<std::shared_ptr<RentalContract>> activeOf(int customerId) const;
    /// Просроченные активные договоры.
    std::vector<std::shared_ptr<RentalContract>> overdueOn(const Date& today) const;
    /// Договоры по предмету.
    std::vector<std::shared_ptr<RentalContract>> byItem(int itemId) const;
    /// Все договоры по возрастанию номера.
    std::vector<std::shared_ptr<RentalContract>> all() const;
    /// Число активных договоров.
    std::size_t activeCount() const;

private:
    std::map<int, std::shared_ptr<RentalContract>> contracts_;
    int nextId_ = 1;
};

}  // namespace rental

#endif  // RENTAL_CONTRACT_H
