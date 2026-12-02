#ifndef RENTAL_HANDOVER_H
#define RENTAL_HANDOVER_H

#include <memory>
#include <vector>

#include "Contract.h"
#include "Dates.h"
#include "Finance.h"
#include "Maintenance.h"
#include "Staff.h"

namespace rental {

/// Акт выдачи предмета клиенту.
class HandoverAct {
public:
    HandoverAct(std::shared_ptr<RentalContract> contract, std::shared_ptr<Employee> employee,
                const ConditionReport& report, const Date& date);

    const std::shared_ptr<RentalContract>& contract() const { return contract_; }
    const std::shared_ptr<Employee>& employee() const { return employee_; }
    const ConditionReport& report() const { return report_; }
    const Date& date() const { return date_; }
    bool isSigned() const { return signed_; }

    /// Подписывает акт. @throws InvalidStateException если он уже подписан или сотрудник уволен.
    void sign();
    /// Зафиксированы ли повреждения на момент выдачи.
    bool hasDamage() const;

private:
    std::shared_ptr<RentalContract> contract_;
    std::shared_ptr<Employee> employee_;
    ConditionReport report_;
    Date date_;
    bool signed_ = false;
};

/// Отчёт о возврате предмета: просрочка, состояние, штрафы.
class ReturnReport {
public:
    ReturnReport(std::shared_ptr<RentalContract> contract, const Date& returnedOn, const ConditionReport& report);

    const std::shared_ptr<RentalContract>& contract() const { return contract_; }
    const Date& returnedOn() const { return returnedOn_; }
    const ConditionReport& report() const { return report_; }
    const std::vector<Penalty>& penalties() const { return penalties_; }

    /// Дней просрочки (ноль, если вернули вовремя).
    int lateDays() const;
    /// Вернули ли с опозданием.
    bool isLate() const;
    /// Есть ли повреждения.
    bool hasDamage() const;
    /// Добавляет штраф.
    void addPenalty(const Penalty& penalty);
    /// Сумма всех действующих штрафов.
    Money totalPenalties() const;

private:
    std::shared_ptr<RentalContract> contract_;
    Date returnedOn_;
    ConditionReport report_;
    std::vector<Penalty> penalties_;
};

}  // namespace rental

#endif  // RENTAL_HANDOVER_H
