#ifndef RENTAL_CONTACTS_H
#define RENTAL_CONTACTS_H

#include <string>

namespace rental {

/// Почтовый адрес.
class Address {
public:
    /// @throws InvalidCustomerDataException если город, улица или дом пусты, либо индекс не из 6 цифр.
    Address(std::string city, std::string street, std::string house, std::string postalCode);

    const std::string& city() const { return city_; }
    const std::string& street() const { return street_; }
    const std::string& house() const { return house_; }
    const std::string& postalCode() const { return postalCode_; }

    /// Полная запись адреса одной строкой.
    std::string fullAddress() const;
    /// Находятся ли адреса в одном городе.
    bool isSameCity(const Address& other) const;
    /// Находятся ли адреса на одной улице одного города.
    bool isSameStreet(const Address& other) const;

private:
    std::string city_;
    std::string street_;
    std::string house_;
    std::string postalCode_;
};

/// Контактные данные: телефон и электронная почта.
class ContactInfo {
public:
    /// @throws InvalidCustomerDataException при некорректном телефоне или почте.
    ContactInfo(std::string phone, std::string email);

    const std::string& phone() const { return phone_; }
    const std::string& email() const { return email_; }

    /// Телефон с замаскированными цифрами, видны только последние четыре.
    std::string maskedPhone() const;
    /// Домен адреса электронной почты.
    std::string emailDomain() const;
    /// Меняет телефон. @throws InvalidCustomerDataException при некорректном значении.
    void changePhone(const std::string& newPhone);
    /// Меняет почту. @throws InvalidCustomerDataException при некорректном значении.
    void changeEmail(const std::string& newEmail);

private:
    std::string phone_;
    std::string email_;
};

}  // namespace rental

#endif  // RENTAL_CONTACTS_H
