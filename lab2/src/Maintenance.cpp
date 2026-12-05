#include "Maintenance.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int MAX_WEAR = 100;
constexpr int REPAIR_WEAR_THRESHOLD = 70;
constexpr int PREMIUM_PERCENT = 8;
constexpr int PERCENT_MAX = 100;

constexpr const char* BAD_WEAR_MESSAGE = "Износ должен быть от 0 до 100";
constexpr const char* BAD_TASK_MESSAGE = "Описание обязательно, стоимость не может быть отрицательной";
constexpr const char* ALREADY_STARTED_MESSAGE = "Работы уже начаты";
constexpr const char* NOT_STARTED_MESSAGE = "Работы ещё не начаты";
constexpr const char* ALREADY_DONE_MESSAGE = "Задача уже завершена";
constexpr const char* TASK_NOT_FOUND_MESSAGE = "Задача обслуживания не найдена: ";
constexpr const char* BAD_COVERAGE_MESSAGE = "Покрытие страховки должно быть от 1 до 100 процентов";
constexpr const char* NOT_OPEN_MESSAGE = "Заявка уже рассмотрена";
constexpr const char* NOT_APPROVED_MESSAGE = "Погасить можно только одобренную заявку";

}  // namespace

ConditionReport::ConditionReport(int itemId, const Date& inspectedOn, int wearLevel, std::string notes, bool damaged)
    : itemId_(itemId), inspectedOn_(inspectedOn), wearLevel_(wearLevel), notes_(std::move(notes)), damaged_(damaged) {
    if (wearLevel_ < 0 || wearLevel_ > MAX_WEAR) {
        throw InvalidItemDataException(BAD_WEAR_MESSAGE);
    }
}

int ConditionReport::wearIncreaseFrom(int previousWear) const {
    return std::max(0, wearLevel_ - previousWear);
}

bool ConditionReport::requiresRepair() const {
    return damaged_ || wearLevel_ >= REPAIR_WEAR_THRESHOLD;
}

std::string ConditionReport::summary() const {
    const std::string state = damaged_ ? "есть повреждения" : "повреждений нет";
    return "Предмет " + std::to_string(itemId_) + ": износ " + std::to_string(wearLevel_) + "%, " + state;
}

MaintenanceTask::MaintenanceTask(int id, int itemId, std::string description, const Money& cost, const Date& dueOn)
    : id_(id), itemId_(itemId), description_(std::move(description)), cost_(cost), dueOn_(dueOn) {
    if (description_.empty() || cost_.isNegative()) {
        throw InvalidItemDataException(BAD_TASK_MESSAGE);
    }
}

void MaintenanceTask::start() {
    if (status_ != MaintenanceStatus::Scheduled) {
        throw InvalidStateException(ALREADY_STARTED_MESSAGE);
    }
    status_ = MaintenanceStatus::InProgress;
}

void MaintenanceTask::complete(const Money& actualCost) {
    if (status_ != MaintenanceStatus::InProgress) {
        throw InvalidStateException(NOT_STARTED_MESSAGE);
    }
    cost_ = actualCost;
    status_ = MaintenanceStatus::Done;
}

bool MaintenanceTask::isOverdueOn(const Date& today) const {
    return !isDone() && dueOn_ < today;
}

bool MaintenanceTask::isDone() const {
    return status_ == MaintenanceStatus::Done;
}

void MaintenanceTask::postpone(int days) {
    if (isDone()) {
        throw InvalidStateException(ALREADY_DONE_MESSAGE);
    }
    dueOn_ = dueOn_.addDays(days);
}

MaintenanceTask& MaintenanceLog::schedule(int itemId, const std::string& description, const Money& estimate,
                                          const Date& dueOn) {
    tasks_.emplace_back(nextId_, itemId, description, estimate, dueOn);
    ++nextId_;
    return tasks_.back();
}

MaintenanceTask& MaintenanceLog::task(int id) {
    for (MaintenanceTask& candidate : tasks_) {
        if (candidate.id() == id) {
            return candidate;
        }
    }
    throw InvalidStateException(TASK_NOT_FOUND_MESSAGE + std::to_string(id));
}

void MaintenanceLog::completeTask(int id, const Money& actualCost) {
    MaintenanceTask& target = task(id);
    if (target.status() == MaintenanceStatus::Scheduled) {
        target.start();
    }
    target.complete(actualCost);
}

std::vector<const MaintenanceTask*> MaintenanceLog::overdueTasks(const Date& today) const {
    std::vector<const MaintenanceTask*> result;
    for (const MaintenanceTask& candidate : tasks_) {
        if (candidate.isOverdueOn(today)) {
            result.push_back(&candidate);
        }
    }
    return result;
}

std::vector<const MaintenanceTask*> MaintenanceLog::tasksForItem(int itemId) const {
    std::vector<const MaintenanceTask*> result;
    for (const MaintenanceTask& candidate : tasks_) {
        if (candidate.itemId() == itemId) {
            result.push_back(&candidate);
        }
    }
    return result;
}

Money MaintenanceLog::totalCost() const {
    Money total;
    for (const MaintenanceTask& candidate : tasks_) {
        total = candidate.isDone() ? total + candidate.cost() : total;
    }
    return total;
}

std::size_t MaintenanceLog::pendingCount() const {
    return static_cast<std::size_t>(std::count_if(tasks_.begin(), tasks_.end(),
                                                  [](const MaintenanceTask& candidate) { return !candidate.isDone(); }));
}

InsurancePolicy::InsurancePolicy(int id, int contractId, int coveragePercent, const Money& premium,
                                 const Period& validPeriod)
    : id_(id), contractId_(contractId), coveragePercent_(coveragePercent), premium_(premium), validPeriod_(validPeriod) {
    if (coveragePercent_ < 1 || coveragePercent_ > PERCENT_MAX) {
        throw PaymentException(BAD_COVERAGE_MESSAGE);
    }
}

Money InsurancePolicy::premiumFor(const Money& rentalPrice) {
    return rentalPrice.percent(PREMIUM_PERCENT);
}

bool InsurancePolicy::isActiveOn(const Date& date) const {
    return validPeriod_.contains(date);
}

Money InsurancePolicy::coveredAmount(const Money& damage) const {
    return damage.percent(coveragePercent_);
}

Money InsurancePolicy::uncoveredAmount(const Money& damage) const {
    return damage - coveredAmount(damage);
}

DamageClaim::DamageClaim(int id, int contractId, const ConditionReport& report, const Money& estimatedCost)
    : id_(id), contractId_(contractId), report_(report), estimatedCost_(estimatedCost) {}

void DamageClaim::assess(const Money& cost) {
    if (status_ != ClaimStatus::Open) {
        throw InvalidStateException(NOT_OPEN_MESSAGE);
    }
    estimatedCost_ = cost;
}

void DamageClaim::approve() {
    if (status_ != ClaimStatus::Open) {
        throw InvalidStateException(NOT_OPEN_MESSAGE);
    }
    status_ = ClaimStatus::Approved;
}

void DamageClaim::reject() {
    if (status_ != ClaimStatus::Open) {
        throw InvalidStateException(NOT_OPEN_MESSAGE);
    }
    status_ = ClaimStatus::Rejected;
}

Money DamageClaim::settle(Deposit& deposit, const InsurancePolicy* policy, const Date& date) {
    if (status_ != ClaimStatus::Approved) {
        throw InvalidStateException(NOT_APPROVED_MESSAGE);
    }
    const bool insured = policy != nullptr && policy->isActiveOn(date);
    const Money payable = insured ? policy->uncoveredAmount(estimatedCost_) : estimatedCost_;
    const Money fromDeposit = minimum(payable, deposit.refundable());
    deposit.withhold(fromDeposit);
    status_ = ClaimStatus::Settled;
    return payable - fromDeposit;
}

}  // namespace rental
