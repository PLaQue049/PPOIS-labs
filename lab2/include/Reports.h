#ifndef RENTAL_REPORTS_H
#define RENTAL_REPORTS_H

#include <memory>
#include <string>
#include <vector>

#include "Contract.h"
#include "Dates.h"
#include "Finance.h"
#include "Inventory.h"
#include "Money.h"

namespace rental {

/// Формирует отчёты по прокату. Хранит ссылки на реестры, которые должны жить дольше генератора.
class ReportGenerator {
public:
    ReportGenerator(const ContractRegistry& contracts, const Ledger& ledger, const Inventory& inventory);

    /// Выручка за период.
    Money revenue(const Period& period) const;
    /// Загрузка парка за период: доля занятых предмето-суток от 0 до 1.
    double utilization(const Period& period) const;
    /// Строки отчёта по просроченным договорам.
    std::vector<std::string> overdueReport(const Date& today) const;
    /// Предмет с наибольшим числом договоров или пустой указатель, если договоров нет.
    std::shared_ptr<RentalItem> mostRentedItem() const;
    /// Средняя стоимость договора (ноль, если договоров нет).
    Money averageContractPrice() const;
    /// Текстовая сводка за период.
    std::string summary(const Period& period) const;

private:
    const ContractRegistry& contracts_;
    const Ledger& ledger_;
    const Inventory& inventory_;
};

}  // namespace rental

#endif  // RENTAL_REPORTS_H
