#include <catch2/catch_test_macros.hpp>

#include "Contacts.h"
#include "Customer.h"
#include "Documents.h"
#include "Exceptions.h"
#include "TestSupport.h"

using namespace rental;
using support::day;

TEST_CASE("Address: создание и сравнение", "[address]") {
    const Address address = support::address();
    CHECK(address.fullAddress() == "125009, Москва, Тверская, 1");
    CHECK(address.isSameCity(Address("Москва", "Арбат", "5", "119019")));
    CHECK_FALSE(address.isSameCity(Address("Казань", "Тверская", "1", "420000")));
    CHECK(address.isSameStreet(Address("Москва", "Тверская", "9", "125009")));
    CHECK_FALSE(address.isSameStreet(Address("Москва", "Арбат", "1", "125009")));
    CHECK(address.city() == "Москва");
    CHECK(address.street() == "Тверская");
    CHECK(address.house() == "1");
    CHECK(address.postalCode() == "125009");
}

TEST_CASE("Address: некорректные данные", "[address]") {
    CHECK_THROWS_AS(Address("", "Тверская", "1", "125009"), InvalidCustomerDataException);
    CHECK_THROWS_AS(Address("Москва", "", "1", "125009"), InvalidCustomerDataException);
    CHECK_THROWS_AS(Address("Москва", "Тверская", "", "125009"), InvalidCustomerDataException);
    CHECK_THROWS_AS(Address("Москва", "Тверская", "1", "12500"), InvalidCustomerDataException);
    CHECK_THROWS_AS(Address("Москва", "Тверская", "1", "12500a"), InvalidCustomerDataException);
}

TEST_CASE("ContactInfo: данные и маскирование", "[contact]") {
    ContactInfo contact = support::contact();
    CHECK(contact.maskedPhone() == "*******4567");
    CHECK(contact.emailDomain() == "example.com");
    CHECK(contact.phone() == "+7 900 123-45-67");
    CHECK(contact.email() == "ivan@example.com");
}

TEST_CASE("ContactInfo: изменение и проверка", "[contact]") {
    ContactInfo contact = support::contact();
    contact.changePhone("+7 911 000-11-22");
    contact.changeEmail("new@mail.ru");
    CHECK(contact.phone() == "+7 911 000-11-22");
    CHECK(contact.emailDomain() == "mail.ru");
    CHECK_THROWS_AS(contact.changePhone("123"), InvalidCustomerDataException);
    CHECK_THROWS_AS(contact.changeEmail("broken"), InvalidCustomerDataException);
}

TEST_CASE("ContactInfo: некорректные значения", "[contact]") {
    CHECK_THROWS_AS(ContactInfo("12345", "a@b.ru"), InvalidCustomerDataException);
    CHECK_THROWS_AS(ContactInfo("1234567890123456", "a@b.ru"), InvalidCustomerDataException);
    for (const char* email : {"", "no-at.ru", "@b.ru", "a@b", "a@.ru", "a@b."}) {
        CHECK_THROWS_AS(ContactInfo("+7 900 123-45-67", email), InvalidCustomerDataException);
    }
}

TEST_CASE("IdentityDocument: срок действия", "[document]") {
    IdentityDocument passport("45 01 123456", day(2020, 1, 1), day(2030, 1, 1));
    CHECK(passport.kind() == "Документ");
    CHECK(passport.isValidOn(day(2026, 1, 1)));
    CHECK_FALSE(passport.isValidOn(day(2019, 12, 31)));
    CHECK_FALSE(passport.isValidOn(day(2030, 1, 1)));
    CHECK(passport.isExpiredOn(day(2030, 1, 1)));
    CHECK_FALSE(passport.isExpiredOn(day(2029, 12, 31)));
    CHECK(passport.daysUntilExpiry(day(2029, 12, 25)) == 7);
    CHECK(passport.daysUntilExpiry(day(2030, 1, 3)) == -2);
    CHECK(passport.number() == "45 01 123456");
    CHECK(passport.issueDate() == day(2020, 1, 1));
}

TEST_CASE("IdentityDocument: продление и ошибки", "[document]") {
    IdentityDocument passport("45 01 123456", day(2020, 1, 1), day(2030, 1, 1));
    passport.renew(day(2040, 1, 1));
    CHECK(passport.expiryDate() == day(2040, 1, 1));
    CHECK_THROWS_AS(passport.renew(day(2035, 1, 1)), InvalidDocumentException);
    CHECK_THROWS_AS(IdentityDocument("", day(2020, 1, 1), day(2030, 1, 1)), InvalidDocumentException);
    CHECK_THROWS_AS(IdentityDocument("1", day(2020, 1, 1), day(2020, 1, 1)), InvalidDocumentException);
}

TEST_CASE("DriverLicense: категории", "[document]") {
    const DriverLicense license = support::license("B,C");
    CHECK(license.kind() == "Водительское удостоверение");
    CHECK(license.allowsCategory("B"));
    CHECK(license.allowsCategory("C"));
    CHECK_FALSE(license.allowsCategory("D"));
    CHECK_FALSE(license.allowsCategory(""));
    CHECK(license.categories() == "B,C");
    CHECK_THROWS_AS(DriverLicense("1", day(2020, 1, 1), day(2030, 1, 1), ""), InvalidDocumentException);
}

TEST_CASE("DriverLicense: скорое окончание", "[document]") {
    const DriverLicense license = support::license();
    CHECK(license.needsRenewalSoon(day(2034, 12, 20), 30));
    CHECK_FALSE(license.needsRenewalSoon(day(2030, 1, 1), 30));
}

TEST_CASE("LoyaltyCard: баллы и уровни", "[loyalty]") {
    LoyaltyCard card;
    CHECK(card.tier() == LoyaltyTier::Standard);
    CHECK(card.discountPercent() == 0);
    card.recordPurchase(Money::fromUnits(10000));
    CHECK(card.points() == 100);
    CHECK(card.tier() == LoyaltyTier::Silver);
    CHECK(card.discountPercent() == 5);
    card.recordPurchase(Money::fromUnits(40000));
    CHECK(card.tier() == LoyaltyTier::Gold);
    CHECK(card.discountPercent() == 10);
    CHECK(card.totalSpent() == Money::fromUnits(50000));
}

TEST_CASE("LoyaltyCard: списание баллов", "[loyalty]") {
    LoyaltyCard card;
    card.recordPurchase(Money::fromUnits(1000));
    card.spendPoints(4);
    CHECK(card.points() == 6);
    CHECK_THROWS_AS(card.spendPoints(100), PaymentException);
    CHECK_THROWS_AS(card.spendPoints(0), PaymentException);
}

TEST_CASE("LoyaltyTier: названия", "[loyalty]") {
    CHECK(toString(LoyaltyTier::Standard) == "Standard");
    CHECK(toString(LoyaltyTier::Silver) == "Silver");
    CHECK(toString(LoyaltyTier::Gold) == "Gold");
}

TEST_CASE("Customer: возраст и совершеннолетие", "[customer]") {
    const auto customer = support::customer();
    CHECK(customer->ageOn(day(2026, 5, 17)) == 36);
    CHECK(customer->ageOn(day(2026, 5, 16)) == 35);
    CHECK(customer->ageOn(day(2026, 3, 1)) == 35);
    CHECK(customer->isAdult(day(2026, 1, 1)));
    const Customer minor(2, "Юный", day(2015, 1, 1), support::contact(), support::address());
    CHECK_FALSE(minor.isAdult(day(2026, 1, 1)));
}

TEST_CASE("Customer: блокировка и право аренды", "[customer]") {
    const auto customer = support::customer();
    CHECK(customer->canRent(support::today()));
    customer->block("Не вернул предмет");
    CHECK(customer->isBlocked());
    CHECK(customer->blockReason() == "Не вернул предмет");
    CHECK_FALSE(customer->canRent(support::today()));
    CHECK_THROWS_AS(customer->requireCanRent(support::today()), CustomerBlockedException);
    customer->unblock();
    CHECK_FALSE(customer->isBlocked());
    CHECK(customer->blockReason().empty());
    CHECK_NOTHROW(customer->requireCanRent(support::today()));
}

TEST_CASE("Customer: несовершеннолетний не может арендовать", "[customer]") {
    const Customer minor(2, "Юный", day(2015, 1, 1), support::contact(), support::address());
    CHECK_THROWS_AS(minor.requireCanRent(support::today()), CustomerBlockedException);
}

TEST_CASE("Customer: водительское удостоверение", "[customer]") {
    const auto customer = support::customer();
    CHECK_FALSE(customer->hasValidLicenseFor("B", support::today()));
    customer->attachLicense(support::license("B"));
    CHECK(customer->hasValidLicenseFor("B", support::today()));
    CHECK_FALSE(customer->hasValidLicenseFor("C", support::today()));
    CHECK_FALSE(customer->hasValidLicenseFor("B", day(2040, 1, 1)));
}

TEST_CASE("Customer: некорректное имя и доступ к данным", "[customer]") {
    CHECK_THROWS_AS(Customer(1, "", day(1990, 1, 1), support::contact(), support::address()),
                    InvalidCustomerDataException);
    const auto customer = support::customer(7, "Анна");
    CHECK(customer->id() == 7);
    CHECK(customer->name() == "Анна");
    CHECK(customer->birthDate() == day(1990, 5, 17));
    CHECK(customer->contact().emailDomain() == "example.com");
    CHECK(customer->address().city() == "Москва");
    CHECK(customer->status() == CustomerStatus::Active);
    customer->loyalty().recordPurchase(Money::fromUnits(100));
    const Customer& constRef = *customer;
    CHECK(constRef.loyalty().totalSpent() == Money::fromUnits(100));
}

TEST_CASE("CustomerRegistry: регистрация и поиск", "[registry]") {
    CustomerRegistry registry;
    const auto first = registry.registerCustomer("Иван Петров", day(1990, 1, 1), support::contact(), support::address());
    const auto second = registry.registerCustomer("Анна Смирнова", day(1992, 2, 2), support::contact(), support::address());
    CHECK(first->id() == 1);
    CHECK(second->id() == 2);
    CHECK(registry.count() == 2);
    CHECK(registry.find(2)->name() == "Анна Смирнова");
    CHECK(registry.findByName("Анна").size() == 1);
    CHECK(registry.findByName("Сидоров").empty());
    CHECK(registry.all().size() == 2);
}

TEST_CASE("CustomerRegistry: блокировка и удаление", "[registry]") {
    CustomerRegistry registry;
    const auto first = registry.registerCustomer("Иван", day(1990, 1, 1), support::contact(), support::address());
    registry.registerCustomer("Анна", day(1992, 2, 2), support::contact(), support::address());
    first->block("долг");
    CHECK(registry.blockedCustomers().size() == 1);
    registry.remove(1);
    CHECK(registry.count() == 1);
    CHECK_THROWS_AS(registry.find(1), CustomerNotFoundException);
    CHECK_THROWS_AS(registry.remove(1), CustomerNotFoundException);
}
