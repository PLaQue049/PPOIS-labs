#ifndef RENTAL_TEST_SUPPORT_H
#define RENTAL_TEST_SUPPORT_H

#include <memory>
#include <string>

#include "Contacts.h"
#include "Customer.h"
#include "Dates.h"
#include "Items.h"
#include "Money.h"

/// Общие фабрики для тестов.
namespace support {

inline rental::Date day(int year, int month, int dayOfMonth) {
    return rental::Date(year, month, dayOfMonth);
}

inline rental::Date today() {
    return day(2026, 11, 18);
}

inline rental::Period periodOf(const rental::Date& start, int days) {
    return rental::Period(start, start.addDays(days));
}

inline rental::Address address() {
    return rental::Address("Москва", "Тверская", "1", "125009");
}

inline rental::ContactInfo contact() {
    return rental::ContactInfo("+7 900 123-45-67", "ivan@example.com");
}

inline std::shared_ptr<rental::Customer> customer(int id = 1, const std::string& name = "Иван Петров") {
    return std::make_shared<rental::Customer>(id, name, day(1990, 5, 17), contact(), address());
}

inline rental::Category bikeCategory() {
    return rental::Category("Велосипеды", "", 50);
}

inline rental::Category carCategory() {
    return rental::Category("Автомобили", "B", 100);
}

inline std::shared_ptr<rental::Bicycle> bicycle(int id = 1, long long rubles = 500) {
    return std::make_shared<rental::Bicycle>(id, "Trek FX 3", bikeCategory(), rental::Money::fromUnits(rubles), 54, false);
}

inline std::shared_ptr<rental::Car> car(int id = 2, long long rubles = 3000) {
    return std::make_shared<rental::Car>(id, "Kia Rio", carCategory(), rental::Money::fromUnits(rubles), "A123BC77", 5,
                                         42000);
}

inline rental::DriverLicense license(const std::string& categories = "B") {
    return rental::DriverLicense("77 12 345678", day(2015, 1, 1), day(2035, 1, 1), categories);
}

}  // namespace support

#endif  // RENTAL_TEST_SUPPORT_H
