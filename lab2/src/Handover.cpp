#include "Handover.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr const char* ALREADY_SIGNED_MESSAGE = "Акт уже подписан";
constexpr const char* DISMISSED_MESSAGE = "Акт не может быть подписан уволенным сотрудником";

}  // namespace

HandoverAct::HandoverAct(std::shared_ptr<RentalContract> contract, std::shared_ptr<Employee> employee,
                         const ConditionReport& report, const Date& date)
    : contract_(std::move(contract)), employee_(std::move(employee)), report_(report), date_(date) {}

void HandoverAct::sign() {
    if (signed_) {
        throw InvalidStateException(ALREADY_SIGNED_MESSAGE);
    }
    if (!employee_->isActive()) {
        throw InvalidStateException(DISMISSED_MESSAGE);
    }
    signed_ = true;
}

bool HandoverAct::hasDamage() const {
    return report_.isDamaged();
}

ReturnReport::ReturnReport(std::shared_ptr<RentalContract> contract, const Date& returnedOn,
                           const ConditionReport& report)
    : contract_(std::move(contract)), returnedOn_(returnedOn), report_(report) {}

int ReturnReport::lateDays() const {
    const long long late = contract_->period().end().daysUntil(returnedOn_);
    return static_cast<int>(std::max(0LL, late));
}

bool ReturnReport::isLate() const {
    return lateDays() > 0;
}

bool ReturnReport::hasDamage() const {
    return report_.isDamaged();
}

void ReturnReport::addPenalty(const Penalty& penalty) {
    penalties_.push_back(penalty);
}

Money ReturnReport::totalPenalties() const {
    Money total;
    for (const Penalty& penalty : penalties_) {
        total = total + penalty.effectiveAmount();
    }
    return total;
}

}  // namespace rental
