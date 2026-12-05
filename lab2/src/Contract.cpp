#include "Contract.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr const char* NOT_DRAFT_MESSAGE = "Активировать можно только черновик договора";
constexpr const char* NOT_ACTIVE_MESSAGE = "Договор не активен";
constexpr const char* CANCEL_MESSAGE = "Отменить можно только черновик договора";
constexpr const char* TOO_LONG_MESSAGE = "Срок аренды превышает допустимый для этого предмета";
constexpr const char* NEGATIVE_EXTENSION_MESSAGE = "Продление должно быть положительным";
constexpr const char* NOT_FOUND_MESSAGE = "Договор не найден: ";

}  // namespace

std::string toString(ContractStatus status) {
    switch (status) {
        case ContractStatus::Draft:
            return "Черновик";
        case ContractStatus::Active:
            return "Действует";
        case ContractStatus::Closed:
            return "Закрыт";
        default:
            return "Отменён";
    }
}

RentalContract::RentalContract(int id, std::shared_ptr<Customer> customer, std::shared_ptr<RentalItem> item,
                               const Period& period, const Money& totalPrice, const Deposit& deposit)
    : id_(id),
      customer_(std::move(customer)),
      item_(std::move(item)),
      period_(period),
      totalPrice_(totalPrice),
      deposit_(deposit) {}

void RentalContract::activate() {
    if (status_ != ContractStatus::Draft) {
        throw InvalidStateException(NOT_DRAFT_MESSAGE);
    }
    status_ = ContractStatus::Active;
}

void RentalContract::close(const Date& returnedOn) {
    if (!isActive()) {
        throw InvalidStateException(NOT_ACTIVE_MESSAGE);
    }
    returnedOn_ = returnedOn;
    status_ = ContractStatus::Closed;
}

void RentalContract::cancel() {
    if (status_ != ContractStatus::Draft) {
        throw InvalidStateException(CANCEL_MESSAGE);
    }
    status_ = ContractStatus::Cancelled;
}

void RentalContract::extend(int days, const Money& extraCost) {
    if (!isActive()) {
        throw InvalidStateException(NOT_ACTIVE_MESSAGE);
    }
    if (days <= 0) {
        throw InvalidPeriodException(NEGATIVE_EXTENSION_MESSAGE);
    }
    const Period extended = period_.extendedBy(days);
    if (extended.lengthInDays() > item_->maxRentalDays()) {
        throw InvalidPeriodException(TOO_LONG_MESSAGE);
    }
    period_ = extended;
    totalPrice_ = totalPrice_ + extraCost;
}

bool RentalContract::isActive() const {
    return status_ == ContractStatus::Active;
}

int RentalContract::plannedDays() const {
    return period_.lengthInDays();
}

int RentalContract::remainingDays(const Date& today) const {
    const long long left = today.daysUntil(period_.end());
    return static_cast<int>(std::max(0LL, left));
}

int RentalContract::overdueDays(const Date& today) const {
    const Date reference = returnedOn_.value_or(today);
    const long long late = period_.end().daysUntil(reference);
    return static_cast<int>(std::max(0LL, late));
}

bool RentalContract::isOverdueOn(const Date& today) const {
    return isActive() && overdueDays(today) > 0;
}

std::shared_ptr<RentalContract> ContractRegistry::open(const std::shared_ptr<Customer>& customer,
                                                       const std::shared_ptr<RentalItem>& item, const Period& period,
                                                       const Money& totalPrice, const Deposit& deposit) {
    auto contract = std::make_shared<RentalContract>(nextId_, customer, item, period, totalPrice, deposit);
    contracts_[nextId_] = contract;
    ++nextId_;
    return contract;
}

std::shared_ptr<RentalContract> ContractRegistry::find(int id) const {
    const auto found = contracts_.find(id);
    if (found == contracts_.end()) {
        throw ContractNotFoundException(NOT_FOUND_MESSAGE + std::to_string(id));
    }
    return found->second;
}

std::vector<std::shared_ptr<RentalContract>> ContractRegistry::activeOf(int customerId) const {
    std::vector<std::shared_ptr<RentalContract>> result;
    for (const auto& entry : contracts_) {
        if (entry.second->isActive() && entry.second->customer()->id() == customerId) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<RentalContract>> ContractRegistry::overdueOn(const Date& today) const {
    std::vector<std::shared_ptr<RentalContract>> result;
    for (const auto& entry : contracts_) {
        if (entry.second->isOverdueOn(today)) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<RentalContract>> ContractRegistry::byItem(int itemId) const {
    std::vector<std::shared_ptr<RentalContract>> result;
    for (const auto& entry : contracts_) {
        if (entry.second->item()->id() == itemId) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<RentalContract>> ContractRegistry::all() const {
    std::vector<std::shared_ptr<RentalContract>> result;
    for (const auto& entry : contracts_) {
        result.push_back(entry.second);
    }
    return result;
}

std::size_t ContractRegistry::activeCount() const {
    std::size_t count = 0;
    for (const auto& entry : contracts_) {
        count += entry.second->isActive() ? 1 : 0;
    }
    return count;
}

}  // namespace rental
