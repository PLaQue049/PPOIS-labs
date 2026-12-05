#include "Reports.h"

#include <algorithm>
#include <map>

namespace rental {
namespace {

constexpr int PERCENT_BASE = 100;

long long overlapDays(const Period& first, const Period& second) {
    const Date from = std::max(first.start(), second.start());
    const Date to = std::min(first.end(), second.end());
    return std::max(0LL, from.daysUntil(to));
}

}  // namespace

ReportGenerator::ReportGenerator(const ContractRegistry& contracts, const Ledger& ledger, const Inventory& inventory)
    : contracts_(contracts), ledger_(ledger), inventory_(inventory) {}

Money ReportGenerator::revenue(const Period& period) const {
    return ledger_.incomeOn(period);
}

double ReportGenerator::utilization(const Period& period) const {
    if (inventory_.size() == 0) {
        return 0.0;
    }
    long long rentedDays = 0;
    for (const auto& contract : contracts_.all()) {
        const bool counts = contract->status() == ContractStatus::Active || contract->status() == ContractStatus::Closed;
        rentedDays += counts ? overlapDays(contract->period(), period) : 0;
    }
    const double capacity = static_cast<double>(inventory_.size()) * period.lengthInDays();
    return std::min(1.0, static_cast<double>(rentedDays) / capacity);
}

std::vector<std::string> ReportGenerator::overdueReport(const Date& today) const {
    std::vector<std::string> lines;
    for (const auto& contract : contracts_.overdueOn(today)) {
        const Money fine = contract->item()->lateFeePerDay() * contract->overdueDays(today);
        lines.push_back("Договор №" + std::to_string(contract->id()) + ", клиент " + contract->customer()->name() +
                        ", просрочка " + std::to_string(contract->overdueDays(today)) + " дн., штраф " + fine.toString());
    }
    return lines;
}

std::shared_ptr<RentalItem> ReportGenerator::mostRentedItem() const {
    std::map<int, int> counts;
    std::shared_ptr<RentalItem> best;
    int bestCount = 0;
    for (const auto& contract : contracts_.all()) {
        const int count = ++counts[contract->item()->id()];
        if (count > bestCount) {
            bestCount = count;
            best = contract->item();
        }
    }
    return best;
}

Money ReportGenerator::averageContractPrice() const {
    const auto contracts = contracts_.all();
    if (contracts.empty()) {
        return Money();
    }
    Money total;
    for (const auto& contract : contracts) {
        total = total + contract->totalPrice();
    }
    return Money(total.cents() / static_cast<long long>(contracts.size()));
}

std::string ReportGenerator::summary(const Period& period) const {
    const int loadPercent = static_cast<int>(utilization(period) * PERCENT_BASE);
    return "Период " + period.start().toString() + " — " + period.end().toString() + ": выручка " +
           revenue(period).toString() + ", загрузка " + std::to_string(loadPercent) + "%, активных договоров " +
           std::to_string(contracts_.activeCount());
}

}  // namespace rental
