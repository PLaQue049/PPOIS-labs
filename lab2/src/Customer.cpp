#include "Customer.h"

#include "Exceptions.h"

namespace rental {
namespace {

constexpr long long CENTS_PER_POINT = 10000;  // один балл за каждые 100 рублей
constexpr long long SILVER_THRESHOLD_CENTS = 1000000;
constexpr long long GOLD_THRESHOLD_CENTS = 5000000;
constexpr int SILVER_DISCOUNT_PERCENT = 5;
constexpr int GOLD_DISCOUNT_PERCENT = 10;
constexpr int ADULT_AGE = 18;

constexpr const char* EMPTY_NAME_MESSAGE = "Имя клиента не может быть пустым";
constexpr const char* NOT_ENOUGH_POINTS_MESSAGE = "Недостаточно баллов лояльности";
constexpr const char* INVALID_POINTS_MESSAGE = "Число баллов должно быть положительным";
constexpr const char* BLOCKED_MESSAGE = "Клиент заблокирован: ";
constexpr const char* UNDERAGE_MESSAGE = "Клиент не достиг совершеннолетия";
constexpr const char* CUSTOMER_NOT_FOUND_MESSAGE = "Клиент не найден: ";

}  // namespace

std::string toString(LoyaltyTier tier) {
    switch (tier) {
        case LoyaltyTier::Silver:
            return "Silver";
        case LoyaltyTier::Gold:
            return "Gold";
        default:
            return "Standard";
    }
}

void LoyaltyCard::recordPurchase(const Money& amount) {
    totalSpent_ = totalSpent_ + amount;
    points_ += static_cast<int>(amount.cents() / CENTS_PER_POINT);
}

void LoyaltyCard::spendPoints(int amount) {
    if (amount <= 0) {
        throw PaymentException(INVALID_POINTS_MESSAGE);
    }
    if (amount > points_) {
        throw PaymentException(NOT_ENOUGH_POINTS_MESSAGE);
    }
    points_ -= amount;
}

LoyaltyTier LoyaltyCard::tier() const {
    if (totalSpent_.cents() >= GOLD_THRESHOLD_CENTS) {
        return LoyaltyTier::Gold;
    }
    return totalSpent_.cents() >= SILVER_THRESHOLD_CENTS ? LoyaltyTier::Silver : LoyaltyTier::Standard;
}

int LoyaltyCard::discountPercent() const {
    switch (tier()) {
        case LoyaltyTier::Gold:
            return GOLD_DISCOUNT_PERCENT;
        case LoyaltyTier::Silver:
            return SILVER_DISCOUNT_PERCENT;
        default:
            return 0;
    }
}

Customer::Customer(int id, std::string name, const Date& birthDate, ContactInfo contact, Address address)
    : id_(id),
      name_(std::move(name)),
      birthDate_(birthDate),
      contact_(std::move(contact)),
      address_(std::move(address)) {
    if (name_.empty()) {
        throw InvalidCustomerDataException(EMPTY_NAME_MESSAGE);
    }
}

int Customer::ageOn(const Date& date) const {
    int age = date.year() - birthDate_.year();
    const bool birthdayPassed = date.month() > birthDate_.month() ||
                                (date.month() == birthDate_.month() && date.day() >= birthDate_.day());
    return birthdayPassed ? age : age - 1;
}

bool Customer::isAdult(const Date& date) const {
    return ageOn(date) >= ADULT_AGE;
}

void Customer::block(const std::string& reason) {
    status_ = CustomerStatus::Blocked;
    blockReason_ = reason;
}

void Customer::unblock() {
    status_ = CustomerStatus::Active;
    blockReason_.clear();
}

bool Customer::isBlocked() const {
    return status_ == CustomerStatus::Blocked;
}

bool Customer::canRent(const Date& today) const {
    return !isBlocked() && isAdult(today);
}

void Customer::requireCanRent(const Date& today) const {
    if (isBlocked()) {
        throw CustomerBlockedException(BLOCKED_MESSAGE + blockReason_);
    }
    if (!isAdult(today)) {
        throw CustomerBlockedException(UNDERAGE_MESSAGE);
    }
}

void Customer::attachLicense(const DriverLicense& license) {
    license_ = license;
}

bool Customer::hasValidLicenseFor(const std::string& category, const Date& date) const {
    return license_.has_value() && license_->isValidOn(date) && license_->allowsCategory(category);
}

std::shared_ptr<Customer> CustomerRegistry::registerCustomer(const std::string& name, const Date& birthDate,
                                                             const ContactInfo& contact, const Address& address) {
    auto customer = std::make_shared<Customer>(nextId_, name, birthDate, contact, address);
    customers_[nextId_] = customer;
    ++nextId_;
    return customer;
}

std::shared_ptr<Customer> CustomerRegistry::find(int id) const {
    const auto found = customers_.find(id);
    if (found == customers_.end()) {
        throw CustomerNotFoundException(CUSTOMER_NOT_FOUND_MESSAGE + std::to_string(id));
    }
    return found->second;
}

void CustomerRegistry::remove(int id) {
    find(id);
    customers_.erase(id);
}

std::vector<std::shared_ptr<Customer>> CustomerRegistry::findByName(const std::string& part) const {
    std::vector<std::shared_ptr<Customer>> result;
    for (const auto& entry : customers_) {
        if (entry.second->name().find(part) != std::string::npos) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<Customer>> CustomerRegistry::blockedCustomers() const {
    std::vector<std::shared_ptr<Customer>> result;
    for (const auto& entry : customers_) {
        if (entry.second->isBlocked()) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<Customer>> CustomerRegistry::all() const {
    std::vector<std::shared_ptr<Customer>> result;
    for (const auto& entry : customers_) {
        result.push_back(entry.second);
    }
    return result;
}

std::size_t CustomerRegistry::count() const {
    return customers_.size();
}

}  // namespace rental
