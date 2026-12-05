#include <catch2/catch_test_macros.hpp>

#include "Exceptions.h"
#include "Inventory.h"
#include "Items.h"
#include "TestSupport.h"

using namespace rental;

TEST_CASE("Category: parameters and deposit", "[category]") {
    const Category category = support::carCategory();
    CHECK(category.name() == "Автомобили");
    CHECK(category.requiredLicense() == "B");
    CHECK(category.needsLicense());
    CHECK(category.depositPercent() == 100);
    CHECK(category.depositFor(Money::fromUnits(1000)) == Money::fromUnits(5000));
    CHECK_FALSE(support::bikeCategory().needsLicense());
    CHECK(support::bikeCategory().depositFor(Money::fromUnits(1000)) == Money::fromUnits(2500));
}

TEST_CASE("Category: invalid data", "[category]") {
    CHECK_THROWS_AS(Category("", "", 10), InvalidItemDataException);
    CHECK_THROWS_AS(Category("Х", "", -1), InvalidItemDataException);
    CHECK_THROWS_AS(Category("Х", "", 201), InvalidItemDataException);
}

TEST_CASE("ItemStatus: names", "[item]") {
    CHECK(toString(ItemStatus::Available) == "Свободен");
    CHECK(toString(ItemStatus::Reserved) == "В резерве");
    CHECK(toString(ItemStatus::Rented) == "В аренде");
    CHECK(toString(ItemStatus::Maintenance) == "На обслуживании");
    CHECK(toString(ItemStatus::Retired) == "Списан");
}

TEST_CASE("RentalItem: creation and data validation", "[item]") {
    const auto bike = support::bicycle(5, 400);
    CHECK(bike->id() == 5);
    CHECK(bike->name() == "Trek FX 3");
    CHECK(bike->dailyRate() == Money::fromUnits(400));
    CHECK(bike->category().name() == "Велосипеды");
    CHECK(bike->isAvailable());
    CHECK(bike->wearLevel() == 0);
    CHECK(bike->requiredDeposit() == Money::fromUnits(1000));
    CHECK_THROWS_AS(Bicycle(1, "", support::bikeCategory(), Money(100), 54, false), InvalidItemDataException);
    CHECK_THROWS_AS(Bicycle(1, "X", support::bikeCategory(), Money(0), 54, false), InvalidItemDataException);
}

TEST_CASE("RentalItem: reservation and rental", "[item]") {
    const auto bike = support::bicycle();
    bike->reserve();
    CHECK(bike->status() == ItemStatus::Reserved);
    CHECK_THROWS_AS(bike->reserve(), ItemNotAvailableException);
    bike->releaseReservation();
    CHECK(bike->isAvailable());
    CHECK_THROWS_AS(bike->releaseReservation(), InvalidStateException);
    bike->markRented();
    CHECK(bike->status() == ItemStatus::Rented);
    CHECK_THROWS_AS(bike->markRented(), ItemNotAvailableException);
}

TEST_CASE("RentalItem: return and wear", "[item]") {
    const auto bike = support::bicycle();
    CHECK_THROWS_AS(bike->markReturned(5), InvalidStateException);
    bike->markRented();
    bike->markReturned(30);
    CHECK(bike->isAvailable());
    CHECK(bike->wearLevel() == 30);
    bike->addWear(500);
    CHECK(bike->wearLevel() == 100);
    CHECK_THROWS_AS(bike->addWear(-1), InvalidItemDataException);
}

TEST_CASE("RentalItem: rental from reservation", "[item]") {
    const auto bike = support::bicycle();
    bike->reserve();
    CHECK_NOTHROW(bike->markRented());
}

TEST_CASE("RentalItem: maintenance and retirement", "[item]") {
    const auto bike = support::bicycle();
    CHECK_THROWS_AS(bike->completeMaintenance(), InvalidStateException);
    bike->addWear(60);
    bike->sendToMaintenance();
    CHECK(bike->status() == ItemStatus::Maintenance);
    CHECK_THROWS_AS(bike->sendToMaintenance(), InvalidStateException);
    bike->completeMaintenance();
    CHECK(bike->isAvailable());
    CHECK(bike->wearLevel() == 0);
    bike->markRented();
    CHECK_THROWS_AS(bike->retire(), InvalidStateException);
    bike->markReturned(0);
    bike->retire();
    CHECK(bike->status() == ItemStatus::Retired);
}

TEST_CASE("Bicycle: description and late fee", "[bicycle]") {
    const auto bike = support::bicycle();
    CHECK(bike->describe() == "Велосипед Trek FX 3, рама 54 см");
    CHECK(bike->frameSizeCm() == 54);
    CHECK_FALSE(bike->isElectric());
    CHECK(bike->lateFeePerDay() == Money::fromUnits(600));
    CHECK(bike->maxRentalDays() == 30);
    const Bicycle electric(3, "Ebike", support::bikeCategory(), Money::fromUnits(900), 56, true);
    CHECK(electric.describe() == "Электровелосипед Ebike, рама 56 см");
}

TEST_CASE("Car: description, mileage, and maintenance", "[car]") {
    const auto car = support::car();
    CHECK(car->describe() == "Автомобиль Kia Rio [A123BC77], мест: 5");
    CHECK(car->lateFeePerDay() == Money::fromUnits(6000));
    CHECK(car->maxRentalDays() == 14);
    CHECK(car->plate() == "A123BC77");
    CHECK(car->seats() == 5);
    CHECK_FALSE(car->needsService());
    car->addMileage(10000);
    CHECK(car->mileageKm() == 52000);
    CHECK(car->kmSinceService() == 10000);
    CHECK(car->needsService());
    car->registerService();
    CHECK_FALSE(car->needsService());
    CHECK_THROWS_AS(car->addMileage(-5), InvalidItemDataException);
}

TEST_CASE("Car: invalid data", "[car]") {
    CHECK_THROWS_AS(Car(1, "X", support::carCategory(), Money(100), "", 5, 0), InvalidItemDataException);
    CHECK_THROWS_AS(Car(1, "X", support::carCategory(), Money(100), "A1", 0, 0), InvalidItemDataException);
    CHECK_THROWS_AS(Car(1, "X", support::carCategory(), Money(100), "A1", 5, -1), InvalidItemDataException);
}

TEST_CASE("Tool: power and training", "[tool]") {
    const Tool drill(4, "Перфоратор", Category("Инструмент", "", 80), Money::fromUnits(700), 1800, true);
    CHECK(drill.describe() == "Инструмент Перфоратор, 1800 Вт");
    CHECK(drill.isHeavyDuty());
    CHECK(drill.trainingFee() == Money(50000));
    CHECK(drill.lateFeePerDay() == Money::fromUnits(910));
    CHECK(drill.maxRentalDays() == 10);
    CHECK(drill.powerWatts() == 1800);
    CHECK(drill.needsTraining());
    const Tool light(5, "Дрель", Category("Инструмент", "", 80), Money::fromUnits(300), 600, false);
    CHECK_FALSE(light.isHeavyDuty());
    CHECK(light.trainingFee().isZero());
}

TEST_CASE("Scooter: battery", "[scooter]") {
    Scooter scooter(6, "Xiaomi Pro", Category("Самокаты", "", 60), Money::fromUnits(400), 25);
    CHECK(scooter.describe() == "Самокат Xiaomi Pro, до 25 км/ч, заряд 100%");
    CHECK(scooter.maxRentalDays() == 7);
    CHECK(scooter.maxSpeedKmh() == 25);
    CHECK(scooter.lateFeePerDay() == Money::fromUnits(600));
    scooter.drain(90);
    CHECK(scooter.batteryPercent() == 10);
    CHECK_FALSE(scooter.isRideable());
    scooter.drain(50);
    CHECK(scooter.batteryPercent() == 0);
    scooter.charge();
    CHECK(scooter.isRideable());
    CHECK_THROWS_AS(scooter.drain(-1), InvalidItemDataException);
}

TEST_CASE("Accessory: stock and reservation", "[accessory]") {
    Accessory helmet("Шлем", Money::fromUnits(50), 3);
    CHECK(helmet.available() == 3);
    helmet.reserve(2);
    CHECK(helmet.reserved() == 2);
    CHECK(helmet.available() == 1);
    CHECK_THROWS_AS(helmet.reserve(2), ItemNotAvailableException);
    CHECK_THROWS_AS(helmet.reserve(0), ItemNotAvailableException);
    helmet.release(1);
    CHECK(helmet.reserved() == 1);
    CHECK_THROWS_AS(helmet.release(5), InvalidStateException);
    CHECK_THROWS_AS(helmet.release(0), InvalidStateException);
    CHECK(helmet.costFor(3, 2) == Money::fromUnits(300));
    CHECK(helmet.name() == "Шлем");
    CHECK(helmet.stock() == 3);
    CHECK(helmet.pricePerDay() == Money::fromUnits(50));
}

TEST_CASE("Accessory: invalid data", "[accessory]") {
    CHECK_THROWS_AS(Accessory("", Money(100), 1), InvalidItemDataException);
    CHECK_THROWS_AS(Accessory("X", Money(-1), 1), InvalidItemDataException);
    CHECK_THROWS_AS(Accessory("X", Money(100), -1), InvalidItemDataException);
}

TEST_CASE("Inventory: adding and searching", "[inventory]") {
    Inventory inventory;
    CHECK(inventory.nextFreeId() == 1);
    inventory.add(support::bicycle(1));
    inventory.add(support::car(2));
    CHECK(inventory.size() == 2);
    CHECK(inventory.nextFreeId() == 3);
    CHECK(inventory.find(2)->name() == "Kia Rio");
    CHECK_THROWS_AS(inventory.find(9), ItemNotFoundException);
    CHECK_THROWS_AS(inventory.add(support::bicycle(1)), InvalidItemDataException);
    CHECK(inventory.findByName("Trek").size() == 1);
    CHECK(inventory.findByCategory("Автомобили").size() == 1);
    CHECK(inventory.findByCategory("Лодки").empty());
    CHECK(inventory.all().size() == 2);
}

TEST_CASE("Inventory: statuses and removal", "[inventory]") {
    Inventory inventory;
    inventory.add(support::bicycle(1, 500));
    inventory.add(support::car(2, 3000));
    inventory.find(1)->markRented();
    CHECK(inventory.availableItems().size() == 1);
    CHECK(inventory.countByStatus(ItemStatus::Rented) == 1);
    CHECK(inventory.countByStatus(ItemStatus::Maintenance) == 0);
    CHECK(inventory.totalDailyRate() == Money::fromUnits(3000));
    CHECK_THROWS_AS(inventory.remove(1), InvalidStateException);
    inventory.remove(2);
    CHECK(inventory.size() == 1);
    CHECK_THROWS_AS(inventory.remove(2), ItemNotFoundException);
}

TEST_CASE("Inventory: accessories", "[inventory]") {
    Inventory inventory;
    inventory.addAccessory(Accessory("Шлем", Money::fromUnits(50), 2));
    CHECK_THROWS_AS(inventory.addAccessory(Accessory("Шлем", Money::fromUnits(60), 1)), InvalidItemDataException);
    inventory.accessory("Шлем").reserve(1);
    CHECK(inventory.accessory("Шлем").available() == 1);
    CHECK_THROWS_AS(inventory.accessory("Замок"), ItemNotFoundException);
}
