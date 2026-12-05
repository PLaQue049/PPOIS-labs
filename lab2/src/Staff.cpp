#include "Staff.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int HOURS_IN_DAY = 24;

constexpr const char* BAD_EMPLOYEE_MESSAGE = "Имя и должность обязательны, оклад должен быть положительным";
constexpr const char* ALREADY_DISMISSED_MESSAGE = "Сотрудник уже уволен";
constexpr const char* BAD_RAISE_MESSAGE = "Повышение должно быть положительным";
constexpr const char* LIMIT_EXCEEDED_MESSAGE = "Скидка превышает лимит менеджера";
constexpr const char* RENTED_INSPECT_MESSAGE = "Нельзя осматривать предмет, который в аренде";
constexpr const char* BAD_HOURS_MESSAGE = "Некорректные часы работы пункта проката";
constexpr const char* DUPLICATE_EMPLOYEE_MESSAGE = "Сотрудник с таким номером уже работает: ";
constexpr const char* EMPLOYEE_NOT_FOUND_MESSAGE = "Сотрудник не найден: ";
constexpr const char* MANAGER_POSITION = "Менеджер";
constexpr const char* TECHNICIAN_POSITION = "Техник";
constexpr const char* INSPECTION_NOTE = "Плановый осмотр";
constexpr const char* DAMAGED_NOTE = "Требуется ремонт";
constexpr int NEEDS_REPAIR_WEAR = 70;
constexpr int MONTHS_IN_YEAR = 12;

}  // namespace

Employee::Employee(int id, std::string name, std::string position, const Money& monthlySalary, const Date& hiredOn)
    : id_(id),
      name_(std::move(name)),
      position_(std::move(position)),
      monthlySalary_(monthlySalary),
      hiredOn_(hiredOn) {
    if (name_.empty() || position_.empty() || monthlySalary_ <= Money()) {
        throw InvalidCustomerDataException(BAD_EMPLOYEE_MESSAGE);
    }
}

void Employee::dismiss() {
    if (!active_) {
        throw InvalidStateException(ALREADY_DISMISSED_MESSAGE);
    }
    active_ = false;
}

int Employee::yearsOfService(const Date& date) const {
    int years = date.year() - hiredOn_.year();
    const bool anniversaryPassed = date.month() > hiredOn_.month() ||
                                   (date.month() == hiredOn_.month() && date.day() >= hiredOn_.day());
    return anniversaryPassed ? years : years - 1;
}

void Employee::raiseSalary(int percentValue) {
    if (percentValue <= 0) {
        throw InvalidCustomerDataException(BAD_RAISE_MESSAGE);
    }
    monthlySalary_ = monthlySalary_ + monthlySalary_.percent(percentValue);
}

Money Employee::annualSalary() const {
    return monthlySalary_ * MONTHS_IN_YEAR;
}

Manager::Manager(int id, std::string name, const Money& monthlySalary, const Date& hiredOn, int discountLimitPercent)
    : Employee(id, std::move(name), MANAGER_POSITION, monthlySalary, hiredOn),
      discountLimitPercent_(discountLimitPercent) {}

bool Manager::canApproveDiscount(int percentValue) const {
    return percentValue <= discountLimitPercent_;
}

void Manager::approveDiscount(int percentValue) {
    if (!canApproveDiscount(percentValue)) {
        throw InvalidPromoCodeException(LIMIT_EXCEEDED_MESSAGE);
    }
    ++approvedCount_;
}

bool Manager::approveRental(const Customer& customer, const RentalItem& item, const Date& today) {
    const bool allowed = isActive() && customer.canRent(today) && item.isAvailable();
    approvedCount_ += allowed ? 1 : 0;
    return allowed;
}

Technician::Technician(int id, std::string name, const Money& monthlySalary, const Date& hiredOn,
                       std::string specialization)
    : Employee(id, std::move(name), TECHNICIAN_POSITION, monthlySalary, hiredOn),
      specialization_(std::move(specialization)) {}

bool Technician::canService(const RentalItem& item) const {
    return item.category().name() == specialization_;
}

ConditionReport Technician::inspect(const RentalItem& item, const Date& date) {
    if (item.status() == ItemStatus::Rented) {
        throw InvalidStateException(RENTED_INSPECT_MESSAGE);
    }
    ++inspectionsDone_;
    const bool needsRepair = item.wearLevel() >= NEEDS_REPAIR_WEAR;
    return ConditionReport(item.id(), date, item.wearLevel(), needsRepair ? DAMAGED_NOTE : INSPECTION_NOTE, needsRepair);
}

void Technician::performMaintenance(MaintenanceTask& task, RentalItem& item, const Money& actualCost) {
    ++inspectionsDone_;
    task.start();
    item.completeMaintenance();
    task.complete(actualCost);
}

RentalPoint::RentalPoint(std::string name, const Address& address, int openingHour, int closingHour)
    : name_(std::move(name)), address_(address), openingHour_(openingHour), closingHour_(closingHour) {
    const bool hoursValid = openingHour_ >= 0 && closingHour_ <= HOURS_IN_DAY && openingHour_ < closingHour_;
    if (name_.empty() || !hoursValid) {
        throw InvalidPeriodException(BAD_HOURS_MESSAGE);
    }
}

void RentalPoint::hire(const std::shared_ptr<Employee>& employee) {
    const auto duplicate = std::find_if(employees_.begin(), employees_.end(),
                                        [&employee](const auto& known) { return known->id() == employee->id(); });
    if (duplicate != employees_.end()) {
        throw InvalidStateException(DUPLICATE_EMPLOYEE_MESSAGE + std::to_string(employee->id()));
    }
    employees_.push_back(employee);
}

void RentalPoint::dismiss(int employeeId) {
    for (const auto& employee : employees_) {
        if (employee->id() == employeeId) {
            employee->dismiss();
            return;
        }
    }
    throw InvalidStateException(EMPLOYEE_NOT_FOUND_MESSAGE + std::to_string(employeeId));
}

bool RentalPoint::isOpenAt(int hour) const {
    return hour >= openingHour_ && hour < closingHour_;
}

std::size_t RentalPoint::staffCount() const {
    return static_cast<std::size_t>(
        std::count_if(employees_.begin(), employees_.end(), [](const auto& employee) { return employee->isActive(); }));
}

Money RentalPoint::monthlyPayroll() const {
    Money total;
    for (const auto& employee : employees_) {
        total = employee->isActive() ? total + employee->monthlySalary() : total;
    }
    return total;
}

std::shared_ptr<Manager> RentalPoint::findManager() const {
    for (const auto& employee : employees_) {
        auto manager = std::dynamic_pointer_cast<Manager>(employee);
        if (manager != nullptr && manager->isActive()) {
            return manager;
        }
    }
    return nullptr;
}

}  // namespace rental
