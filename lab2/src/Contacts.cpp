#include "Contacts.h"

#include <algorithm>
#include <cctype>
#include <iterator>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr std::size_t POSTAL_CODE_LENGTH = 6;
constexpr std::size_t MIN_PHONE_DIGITS = 10;
constexpr std::size_t MAX_PHONE_DIGITS = 15;
constexpr std::size_t VISIBLE_PHONE_DIGITS = 4;
constexpr char MASK_SYMBOL = '*';
constexpr char AT_SIGN = '@';
constexpr char DOT = '.';

constexpr const char* EMPTY_ADDRESS_MESSAGE = "Город, улица и дом не могут быть пустыми";
constexpr const char* BAD_POSTAL_CODE_MESSAGE = "Почтовый индекс должен состоять из 6 цифр";
constexpr const char* BAD_PHONE_MESSAGE = "Телефон должен содержать от 10 до 15 цифр";
constexpr const char* BAD_EMAIL_MESSAGE = "Некорректный адрес электронной почты";

bool isDigit(char symbol) {
    return std::isdigit(static_cast<unsigned char>(symbol)) != 0;
}

std::string digitsOf(const std::string& text) {
    std::string digits;
    std::copy_if(text.begin(), text.end(), std::back_inserter(digits), isDigit);
    return digits;
}

void validatePhone(const std::string& phone) {
    const std::size_t count = digitsOf(phone).size();
    if (count < MIN_PHONE_DIGITS || count > MAX_PHONE_DIGITS) {
        throw InvalidCustomerDataException(BAD_PHONE_MESSAGE);
    }
}

void validateEmail(const std::string& email) {
    const std::size_t atPosition = email.find(AT_SIGN);
    const bool hasLocalPart = atPosition != std::string::npos && atPosition > 0;
    const std::size_t dotPosition = email.find(DOT, hasLocalPart ? atPosition : 0);
    const bool dotInside = dotPosition != std::string::npos && dotPosition > atPosition + 1 &&
                           dotPosition + 1 < email.size();
    if (!hasLocalPart || !dotInside) {
        throw InvalidCustomerDataException(BAD_EMAIL_MESSAGE);
    }
}

}  // namespace

Address::Address(std::string city, std::string street, std::string house, std::string postalCode)
    : city_(std::move(city)), street_(std::move(street)), house_(std::move(house)), postalCode_(std::move(postalCode)) {
    if (city_.empty() || street_.empty() || house_.empty()) {
        throw InvalidCustomerDataException(EMPTY_ADDRESS_MESSAGE);
    }
    const bool postalValid = postalCode_.size() == POSTAL_CODE_LENGTH && digitsOf(postalCode_).size() == POSTAL_CODE_LENGTH;
    if (!postalValid) {
        throw InvalidCustomerDataException(BAD_POSTAL_CODE_MESSAGE);
    }
}

std::string Address::fullAddress() const {
    return postalCode_ + ", " + city_ + ", " + street_ + ", " + house_;
}

bool Address::isSameCity(const Address& other) const {
    return city_ == other.city_;
}

bool Address::isSameStreet(const Address& other) const {
    return isSameCity(other) && street_ == other.street_;
}

ContactInfo::ContactInfo(std::string phone, std::string email) : phone_(std::move(phone)), email_(std::move(email)) {
    validatePhone(phone_);
    validateEmail(email_);
}

std::string ContactInfo::maskedPhone() const {
    const std::string digits = digitsOf(phone_);
    const std::size_t hidden = digits.size() - VISIBLE_PHONE_DIGITS;
    return std::string(hidden, MASK_SYMBOL) + digits.substr(hidden);
}

std::string ContactInfo::emailDomain() const {
    return email_.substr(email_.find(AT_SIGN) + 1);
}

void ContactInfo::changePhone(const std::string& newPhone) {
    validatePhone(newPhone);
    phone_ = newPhone;
}

void ContactInfo::changeEmail(const std::string& newEmail) {
    validateEmail(newEmail);
    email_ = newEmail;
}

}  // namespace rental
