#ifndef RENTAL_STAFF_H
#define RENTAL_STAFF_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Contacts.h"
#include "Customer.h"
#include "Dates.h"
#include "Inventory.h"
#include "Items.h"
#include "Maintenance.h"
#include "Money.h"

namespace rental {

/// Сотрудник проката.
class Employee {
public:
    /// @throws InvalidCustomerDataException если имя или должность пусты, либо оклад не положителен.
    Employee(int id, std::string name, std::string position, const Money& monthlySalary, const Date& hiredOn);
    virtual ~Employee() = default;

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& position() const { return position_; }
    const Money& monthlySalary() const { return monthlySalary_; }
    const Date& hiredOn() const { return hiredOn_; }
    bool isActive() const { return active_; }

    /// Увольняет сотрудника. @throws InvalidStateException если он уже уволен.
    void dismiss();
    /// Полных лет стажа на дату.
    int yearsOfService(const Date& date) const;
    /// Повышает оклад на процент. @throws InvalidCustomerDataException при неположительном проценте.
    void raiseSalary(int percentValue);
    /// Годовой оклад.
    Money annualSalary() const;

private:
    int id_;
    std::string name_;
    std::string position_;
    Money monthlySalary_;
    Date hiredOn_;
    bool active_ = true;
};

/// Менеджер: утверждает скидки и аренду.
class Manager : public Employee {
public:
    Manager(int id, std::string name, const Money& monthlySalary, const Date& hiredOn, int discountLimitPercent);

    int discountLimitPercent() const { return discountLimitPercent_; }
    int approvedCount() const { return approvedCount_; }

    /// Может ли менеджер утвердить такую скидку.
    bool canApproveDiscount(int percentValue) const;
    /// Утверждает скидку. @throws InvalidPromoCodeException если скидка превышает лимит.
    void approveDiscount(int percentValue);
    /// Разрешает ли менеджер выдачу предмета клиенту.
    bool approveRental(const Customer& customer, const RentalItem& item, const Date& today);

private:
    int discountLimitPercent_;
    int approvedCount_ = 0;
};

/// Техник: осматривает и обслуживает предметы.
class Technician : public Employee {
public:
    Technician(int id, std::string name, const Money& monthlySalary, const Date& hiredOn, std::string specialization);

    const std::string& specialization() const { return specialization_; }
    int inspectionsDone() const { return inspectionsDone_; }

    /// Умеет ли техник обслуживать предметы этой категории.
    bool canService(const RentalItem& item) const;
    /// Осматривает предмет. @throws InvalidStateException если предмет в аренде.
    ConditionReport inspect(const RentalItem& item, const Date& date);
    /// Выполняет обслуживание: задача и предмет переводятся в нужные состояния.
    void performMaintenance(MaintenanceTask& task, RentalItem& item, const Money& actualCost);

private:
    std::string specialization_;
    int inspectionsDone_ = 0;
};

/// Пункт проката: адрес, склад и сотрудники.
class RentalPoint {
public:
    /// @throws InvalidPeriodException если часы работы некорректны.
    RentalPoint(std::string name, const Address& address, int openingHour, int closingHour);

    const std::string& name() const { return name_; }
    const Address& address() const { return address_; }
    Inventory& inventory() { return inventory_; }
    const Inventory& inventory() const { return inventory_; }
    int openingHour() const { return openingHour_; }
    int closingHour() const { return closingHour_; }

    /// Принимает сотрудника на работу. @throws InvalidStateException если номер занят.
    void hire(const std::shared_ptr<Employee>& employee);
    /// Увольняет сотрудника по номеру.
    void dismiss(int employeeId);
    /// Работает ли пункт в указанный час.
    bool isOpenAt(int hour) const;
    /// Число работающих сотрудников.
    std::size_t staffCount() const;
    /// Месячный фонд оплаты труда работающих сотрудников.
    Money monthlyPayroll() const;
    /// Первый работающий менеджер или пустой указатель.
    std::shared_ptr<Manager> findManager() const;

private:
    std::string name_;
    Address address_;
    Inventory inventory_;
    std::vector<std::shared_ptr<Employee>> employees_;
    int openingHour_;
    int closingHour_;
};

}  // namespace rental

#endif  // RENTAL_STAFF_H
