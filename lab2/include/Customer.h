#ifndef RENTAL_CUSTOMER_H
#define RENTAL_CUSTOMER_H

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Contacts.h"
#include "Dates.h"
#include "Documents.h"
#include "Money.h"

namespace rental {

/// Уровень клиента в программе лояльности.
enum class LoyaltyTier { Standard, Silver, Gold };

/// Название уровня лояльности для вывода.
std::string toString(LoyaltyTier tier);

/// Карта лояльности: баллы и накопленные траты.
class LoyaltyCard {
public:
    LoyaltyCard() = default;

    int points() const { return points_; }
    const Money& totalSpent() const { return totalSpent_; }

    /// Учитывает оплаченную аренду: увеличивает траты и начисляет баллы.
    void recordPurchase(const Money& amount);
    /// Списывает баллы. @throws PaymentException если баллов не хватает.
    void spendPoints(int amount);
    /// Текущий уровень по накопленным тратам.
    LoyaltyTier tier() const;
    /// Скидка клиента в процентах согласно уровню.
    int discountPercent() const;

private:
    int points_ = 0;
    Money totalSpent_;
};

/// Статус клиента.
enum class CustomerStatus { Active, Blocked };

/// Клиент проката.
class Customer {
public:
    /// @throws InvalidCustomerDataException если имя пустое.
    Customer(int id, std::string name, const Date& birthDate, ContactInfo contact, Address address);

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const Date& birthDate() const { return birthDate_; }
    const ContactInfo& contact() const { return contact_; }
    const Address& address() const { return address_; }
    CustomerStatus status() const { return status_; }
    const std::string& blockReason() const { return blockReason_; }
    LoyaltyCard& loyalty() { return loyalty_; }
    const LoyaltyCard& loyalty() const { return loyalty_; }

    /// Полных лет клиента на указанную дату.
    int ageOn(const Date& date) const;
    /// Совершеннолетний ли клиент на указанную дату.
    bool isAdult(const Date& date) const;
    /// Блокирует клиента с указанием причины.
    void block(const std::string& reason);
    /// Снимает блокировку.
    void unblock();
    /// Заблокирован ли клиент.
    bool isBlocked() const;
    /// Может ли клиент арендовать: не заблокирован и совершеннолетний.
    bool canRent(const Date& today) const;
    /// Проверяет право аренды. @throws CustomerBlockedException если аренда запрещена.
    void requireCanRent(const Date& today) const;
    /// Прикрепляет водительское удостоверение.
    void attachLicense(const DriverLicense& license);
    /// Есть ли действующее удостоверение с нужной категорией.
    bool hasValidLicenseFor(const std::string& category, const Date& date) const;

private:
    int id_;
    std::string name_;
    Date birthDate_;
    ContactInfo contact_;
    Address address_;
    CustomerStatus status_ = CustomerStatus::Active;
    std::string blockReason_;
    std::optional<DriverLicense> license_;
    LoyaltyCard loyalty_;
};

/// Реестр клиентов.
class CustomerRegistry {
public:
    /// Создаёт и регистрирует нового клиента, присваивая ему номер.
    std::shared_ptr<Customer> registerCustomer(const std::string& name, const Date& birthDate,
                                               const ContactInfo& contact, const Address& address);
    /// @throws CustomerNotFoundException если клиента нет.
    std::shared_ptr<Customer> find(int id) const;
    /// Удаляет клиента. @throws CustomerNotFoundException если клиента нет.
    void remove(int id);
    /// Клиенты, в имени которых есть указанная подстрока.
    std::vector<std::shared_ptr<Customer>> findByName(const std::string& part) const;
    /// Заблокированные клиенты.
    std::vector<std::shared_ptr<Customer>> blockedCustomers() const;
    /// Все клиенты по возрастанию номера.
    std::vector<std::shared_ptr<Customer>> all() const;
    /// Число клиентов.
    std::size_t count() const;

private:
    std::map<int, std::shared_ptr<Customer>> customers_;
    int nextId_ = 1;
};

}  // namespace rental

#endif  // RENTAL_CUSTOMER_H
