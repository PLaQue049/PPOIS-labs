#ifndef RENTAL_MAINTENANCE_H
#define RENTAL_MAINTENANCE_H

#include <cstddef>
#include <string>
#include <vector>

#include "Dates.h"
#include "Finance.h"
#include "Money.h"

namespace rental {

/// Отчёт о состоянии предмета после осмотра.
class ConditionReport {
public:
    /// @throws InvalidItemDataException если износ вне диапазона 0–100.
    ConditionReport(int itemId, const Date& inspectedOn, int wearLevel, std::string notes, bool damaged);

    int itemId() const { return itemId_; }
    const Date& inspectedOn() const { return inspectedOn_; }
    int wearLevel() const { return wearLevel_; }
    const std::string& notes() const { return notes_; }
    bool isDamaged() const { return damaged_; }

    /// Насколько вырос износ по сравнению с прежним значением.
    int wearIncreaseFrom(int previousWear) const;
    /// Нужен ли ремонт: есть повреждение или износ достиг порога.
    bool requiresRepair() const;
    /// Краткая сводка для вывода.
    std::string summary() const;

private:
    int itemId_;
    Date inspectedOn_;
    int wearLevel_;
    std::string notes_;
    bool damaged_;
};

/// Состояние задачи обслуживания.
enum class MaintenanceStatus { Scheduled, InProgress, Done };

/// Задача обслуживания или ремонта предмета.
class MaintenanceTask {
public:
    /// @throws InvalidItemDataException если описание пусто или стоимость отрицательна.
    MaintenanceTask(int id, int itemId, std::string description, const Money& cost, const Date& dueOn);

    int id() const { return id_; }
    int itemId() const { return itemId_; }
    const std::string& description() const { return description_; }
    const Money& cost() const { return cost_; }
    const Date& dueOn() const { return dueOn_; }
    MaintenanceStatus status() const { return status_; }

    /// Начинает работы. @throws InvalidStateException если задача уже начата.
    void start();
    /// Завершает работы с фактической стоимостью. @throws InvalidStateException если работы не начаты.
    void complete(const Money& actualCost);
    /// Просрочена ли задача на указанную дату.
    bool isOverdueOn(const Date& today) const;
    /// Завершена ли задача.
    bool isDone() const;
    /// Переносит срок. @throws InvalidStateException если задача уже завершена.
    void postpone(int days);

private:
    int id_;
    int itemId_;
    std::string description_;
    Money cost_;
    Date dueOn_;
    MaintenanceStatus status_ = MaintenanceStatus::Scheduled;
};

/// Журнал обслуживания.
class MaintenanceLog {
public:
    /// Планирует обслуживание.
    MaintenanceTask& schedule(int itemId, const std::string& description, const Money& estimate, const Date& dueOn);
    /// @throws InvalidStateException если задачи нет.
    MaintenanceTask& task(int id);
    /// Завершает задачу по номеру с фактической стоимостью.
    void completeTask(int id, const Money& actualCost);
    /// Просроченные задачи.
    std::vector<const MaintenanceTask*> overdueTasks(const Date& today) const;
    /// Задачи по предмету.
    std::vector<const MaintenanceTask*> tasksForItem(int itemId) const;
    /// Суммарная стоимость завершённых работ.
    Money totalCost() const;
    /// Число незавершённых задач.
    std::size_t pendingCount() const;

private:
    std::vector<MaintenanceTask> tasks_;
    int nextId_ = 1;
};

/// Страховой полис на аренду.
class InsurancePolicy {
public:
    /// @throws PaymentException если покрытие вне диапазона 1–100.
    InsurancePolicy(int id, int contractId, int coveragePercent, const Money& premium, const Period& validPeriod);

    int id() const { return id_; }
    int contractId() const { return contractId_; }
    int coveragePercent() const { return coveragePercent_; }
    const Money& premium() const { return premium_; }
    const Period& validPeriod() const { return validPeriod_; }

    /// Размер страховой премии от стоимости аренды.
    static Money premiumFor(const Money& rentalPrice);
    /// Действует ли полис на дату.
    bool isActiveOn(const Date& date) const;
    /// Часть ущерба, покрываемая страховкой.
    Money coveredAmount(const Money& damage) const;
    /// Часть ущерба, которую оплачивает клиент.
    Money uncoveredAmount(const Money& damage) const;

private:
    int id_;
    int contractId_;
    int coveragePercent_;
    Money premium_;
    Period validPeriod_;
};

/// Состояние заявки на возмещение ущерба.
enum class ClaimStatus { Open, Approved, Rejected, Settled };

/// Заявка на возмещение ущерба.
class DamageClaim {
public:
    DamageClaim(int id, int contractId, const ConditionReport& report, const Money& estimatedCost);

    int id() const { return id_; }
    int contractId() const { return contractId_; }
    const ConditionReport& report() const { return report_; }
    const Money& estimatedCost() const { return estimatedCost_; }
    ClaimStatus status() const { return status_; }

    /// Уточняет оценку ущерба. @throws InvalidStateException если заявка уже рассмотрена.
    void assess(const Money& cost);
    /// Одобряет заявку. @throws InvalidStateException если она не открыта.
    void approve();
    /// Отклоняет заявку. @throws InvalidStateException если она не открыта.
    void reject();
    /// Погашает ущерб из залога с учётом страховки (может быть пустой).
    /// @return сумма, которую клиент ещё должен доплатить.
    Money settle(Deposit& deposit, const InsurancePolicy* policy, const Date& date);

private:
    int id_;
    int contractId_;
    ConditionReport report_;
    Money estimatedCost_;
    ClaimStatus status_ = ClaimStatus::Open;
};

}  // namespace rental

#endif  // RENTAL_MAINTENANCE_H
