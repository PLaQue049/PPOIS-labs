#include "Items.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int MAX_DEPOSIT_PERCENT = 200;
constexpr int DEPOSIT_DAYS = 5;
constexpr int MAX_WEAR = 100;
constexpr int DEFAULT_LATE_FEE_PERCENT = 150;
constexpr int CAR_LATE_FEE_PERCENT = 200;
constexpr int BICYCLE_LATE_FEE_PERCENT = 120;
constexpr int TOOL_LATE_FEE_PERCENT = 130;
constexpr int DEFAULT_MAX_DAYS = 30;
constexpr int CAR_MAX_DAYS = 14;
constexpr int TOOL_MAX_DAYS = 10;
constexpr int SCOOTER_MAX_DAYS = 7;
constexpr int SERVICE_INTERVAL_KM = 10000;
constexpr int HEAVY_DUTY_WATTS = 1500;
constexpr long long TRAINING_FEE_CENTS = 50000;
constexpr int FULL_BATTERY = 100;
constexpr int MIN_RIDE_BATTERY = 15;

constexpr const char* EMPTY_NAME_MESSAGE = "Название не может быть пустым";
constexpr const char* BAD_DEPOSIT_MESSAGE = "Процент залога должен быть от 0 до 200";
constexpr const char* BAD_RATE_MESSAGE = "Суточный тариф должен быть положительным";
constexpr const char* NOT_AVAILABLE_MESSAGE = "Предмет недоступен: ";
constexpr const char* NOT_RESERVED_MESSAGE = "Предмет не находится в резерве";
constexpr const char* NOT_RENTED_MESSAGE = "Предмет не находится в аренде";
constexpr const char* NOT_FREE_MESSAGE = "Предмет должен быть свободен";
constexpr const char* NOT_IN_MAINTENANCE_MESSAGE = "Предмет не на обслуживании";
constexpr const char* RENTED_RETIRE_MESSAGE = "Нельзя списать предмет, который в аренде";
constexpr const char* NEGATIVE_VALUE_MESSAGE = "Значение не может быть отрицательным";
constexpr const char* BAD_PLATE_MESSAGE = "Номер и число мест автомобиля должны быть корректны";
constexpr const char* BAD_ACCESSORY_MESSAGE = "Некорректные данные аксессуара";
constexpr const char* NOT_ENOUGH_STOCK_MESSAGE = "Недостаточно аксессуаров на складе";
constexpr const char* BAD_RELEASE_MESSAGE = "Возвращается больше аксессуаров, чем выдано";

}  // namespace

std::string toString(ItemStatus status) {
    switch (status) {
        case ItemStatus::Available:
            return "Свободен";
        case ItemStatus::Reserved:
            return "В резерве";
        case ItemStatus::Rented:
            return "В аренде";
        case ItemStatus::Maintenance:
            return "На обслуживании";
        default:
            return "Списан";
    }
}

Category::Category(std::string name, std::string requiredLicense, int depositPercent)
    : name_(std::move(name)), requiredLicense_(std::move(requiredLicense)), depositPercent_(depositPercent) {
    if (name_.empty()) {
        throw InvalidItemDataException(EMPTY_NAME_MESSAGE);
    }
    if (depositPercent_ < 0 || depositPercent_ > MAX_DEPOSIT_PERCENT) {
        throw InvalidItemDataException(BAD_DEPOSIT_MESSAGE);
    }
}

bool Category::needsLicense() const {
    return !requiredLicense_.empty();
}

Money Category::depositFor(const Money& dailyRate) const {
    return (dailyRate * DEPOSIT_DAYS).percent(depositPercent_);
}

RentalItem::RentalItem(int id, std::string name, Category category, const Money& dailyRate)
    : id_(id), name_(std::move(name)), category_(std::move(category)), dailyRate_(dailyRate) {
    if (name_.empty()) {
        throw InvalidItemDataException(EMPTY_NAME_MESSAGE);
    }
    if (dailyRate_ <= Money()) {
        throw InvalidItemDataException(BAD_RATE_MESSAGE);
    }
}

Money RentalItem::lateFeePerDay() const {
    return dailyRate_.percent(DEFAULT_LATE_FEE_PERCENT);
}

int RentalItem::maxRentalDays() const {
    return DEFAULT_MAX_DAYS;
}

bool RentalItem::isAvailable() const {
    return status_ == ItemStatus::Available;
}

void RentalItem::reserve() {
    if (!isAvailable()) {
        throw ItemNotAvailableException(NOT_AVAILABLE_MESSAGE + name_);
    }
    status_ = ItemStatus::Reserved;
}

void RentalItem::releaseReservation() {
    if (status_ != ItemStatus::Reserved) {
        throw InvalidStateException(NOT_RESERVED_MESSAGE);
    }
    status_ = ItemStatus::Available;
}

void RentalItem::markRented() {
    if (status_ != ItemStatus::Available && status_ != ItemStatus::Reserved) {
        throw ItemNotAvailableException(NOT_AVAILABLE_MESSAGE + name_);
    }
    status_ = ItemStatus::Rented;
}

void RentalItem::markReturned(int wearAdded) {
    if (status_ != ItemStatus::Rented) {
        throw InvalidStateException(NOT_RENTED_MESSAGE);
    }
    addWear(wearAdded);
    status_ = ItemStatus::Available;
}

void RentalItem::sendToMaintenance() {
    if (!isAvailable()) {
        throw InvalidStateException(NOT_FREE_MESSAGE);
    }
    status_ = ItemStatus::Maintenance;
}

void RentalItem::completeMaintenance() {
    if (status_ != ItemStatus::Maintenance) {
        throw InvalidStateException(NOT_IN_MAINTENANCE_MESSAGE);
    }
    wearLevel_ = 0;
    status_ = ItemStatus::Available;
}

void RentalItem::retire() {
    if (status_ == ItemStatus::Rented) {
        throw InvalidStateException(RENTED_RETIRE_MESSAGE);
    }
    status_ = ItemStatus::Retired;
}

void RentalItem::addWear(int points) {
    if (points < 0) {
        throw InvalidItemDataException(NEGATIVE_VALUE_MESSAGE);
    }
    wearLevel_ = std::min(MAX_WEAR, wearLevel_ + points);
}

Money RentalItem::requiredDeposit() const {
    return category_.depositFor(dailyRate_);
}

Bicycle::Bicycle(int id, std::string name, Category category, const Money& dailyRate, int frameSizeCm, bool electric)
    : RentalItem(id, std::move(name), std::move(category), dailyRate), frameSizeCm_(frameSizeCm), electric_(electric) {}

std::string Bicycle::describe() const {
    const std::string kind = electric_ ? "Электровелосипед " : "Велосипед ";
    return kind + name() + ", рама " + std::to_string(frameSizeCm_) + " см";
}

Money Bicycle::lateFeePerDay() const {
    return dailyRate().percent(BICYCLE_LATE_FEE_PERCENT);
}

Car::Car(int id, std::string name, Category category, const Money& dailyRate, std::string plate, int seats,
         int mileageKm)
    : RentalItem(id, std::move(name), std::move(category), dailyRate),
      plate_(std::move(plate)),
      seats_(seats),
      mileageKm_(mileageKm),
      lastServiceKm_(mileageKm) {
    if (plate_.empty() || seats_ <= 0 || mileageKm_ < 0) {
        throw InvalidItemDataException(BAD_PLATE_MESSAGE);
    }
}

std::string Car::describe() const {
    return "Автомобиль " + name() + " [" + plate_ + "], мест: " + std::to_string(seats_);
}

Money Car::lateFeePerDay() const {
    return dailyRate().percent(CAR_LATE_FEE_PERCENT);
}

int Car::maxRentalDays() const {
    return CAR_MAX_DAYS;
}

void Car::addMileage(int km) {
    if (km < 0) {
        throw InvalidItemDataException(NEGATIVE_VALUE_MESSAGE);
    }
    mileageKm_ += km;
}

int Car::kmSinceService() const {
    return mileageKm_ - lastServiceKm_;
}

bool Car::needsService() const {
    return kmSinceService() >= SERVICE_INTERVAL_KM;
}

void Car::registerService() {
    lastServiceKm_ = mileageKm_;
}

Tool::Tool(int id, std::string name, Category category, const Money& dailyRate, int powerWatts, bool needsTraining)
    : RentalItem(id, std::move(name), std::move(category), dailyRate),
      powerWatts_(powerWatts),
      needsTraining_(needsTraining) {}

std::string Tool::describe() const {
    return "Инструмент " + name() + ", " + std::to_string(powerWatts_) + " Вт";
}

Money Tool::lateFeePerDay() const {
    return dailyRate().percent(TOOL_LATE_FEE_PERCENT);
}

int Tool::maxRentalDays() const {
    return TOOL_MAX_DAYS;
}

bool Tool::isHeavyDuty() const {
    return powerWatts_ >= HEAVY_DUTY_WATTS;
}

Money Tool::trainingFee() const {
    return needsTraining_ ? Money(TRAINING_FEE_CENTS) : Money();
}

Scooter::Scooter(int id, std::string name, Category category, const Money& dailyRate, int maxSpeedKmh)
    : RentalItem(id, std::move(name), std::move(category), dailyRate),
      maxSpeedKmh_(maxSpeedKmh),
      batteryPercent_(FULL_BATTERY) {}

std::string Scooter::describe() const {
    return "Самокат " + name() + ", до " + std::to_string(maxSpeedKmh_) + " км/ч, заряд " +
           std::to_string(batteryPercent_) + "%";
}

int Scooter::maxRentalDays() const {
    return SCOOTER_MAX_DAYS;
}

void Scooter::drain(int percent) {
    if (percent < 0) {
        throw InvalidItemDataException(NEGATIVE_VALUE_MESSAGE);
    }
    batteryPercent_ = std::max(0, batteryPercent_ - percent);
}

void Scooter::charge() {
    batteryPercent_ = FULL_BATTERY;
}

bool Scooter::isRideable() const {
    return batteryPercent_ >= MIN_RIDE_BATTERY;
}

Accessory::Accessory(std::string name, const Money& pricePerDay, int stock)
    : name_(std::move(name)), pricePerDay_(pricePerDay), stock_(stock) {
    if (name_.empty() || pricePerDay_.isNegative() || stock_ < 0) {
        throw InvalidItemDataException(BAD_ACCESSORY_MESSAGE);
    }
}

int Accessory::available() const {
    return stock_ - reserved_;
}

void Accessory::reserve(int quantity) {
    if (quantity <= 0 || quantity > available()) {
        throw ItemNotAvailableException(NOT_ENOUGH_STOCK_MESSAGE);
    }
    reserved_ += quantity;
}

void Accessory::release(int quantity) {
    if (quantity <= 0 || quantity > reserved_) {
        throw InvalidStateException(BAD_RELEASE_MESSAGE);
    }
    reserved_ -= quantity;
}

Money Accessory::costFor(int days, int quantity) const {
    return pricePerDay_ * days * quantity;
}

}  // namespace rental
