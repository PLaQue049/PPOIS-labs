#ifndef RENTAL_ITEMS_H
#define RENTAL_ITEMS_H

#include <string>

#include "Money.h"

namespace rental {

/// Состояние предмета проката.
enum class ItemStatus { Available, Reserved, Rented, Maintenance, Retired };

/// Название статуса предмета для вывода.
std::string toString(ItemStatus status);

/// Категория предметов: требования к правам и размер залога.
class Category {
public:
    /// @throws InvalidItemDataException если название пусто или процент залога вне диапазона 0–200.
    Category(std::string name, std::string requiredLicense, int depositPercent);

    const std::string& name() const { return name_; }
    const std::string& requiredLicense() const { return requiredLicense_; }
    int depositPercent() const { return depositPercent_; }

    /// Нужны ли водительские права для аренды предметов категории.
    bool needsLicense() const;
    /// Залог за предмет с указанной стоимостью суток.
    Money depositFor(const Money& dailyRate) const;

private:
    std::string name_;
    std::string requiredLicense_;
    int depositPercent_;
};

/// Предмет проката (абстрактный базовый класс).
class RentalItem {
public:
    /// @throws InvalidItemDataException если название пусто или тариф не положителен.
    RentalItem(int id, std::string name, Category category, const Money& dailyRate);
    virtual ~RentalItem() = default;

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const Category& category() const { return category_; }
    const Money& dailyRate() const { return dailyRate_; }
    ItemStatus status() const { return status_; }
    int wearLevel() const { return wearLevel_; }

    /// Описание предмета для вывода.
    virtual std::string describe() const = 0;
    /// Штраф за каждый день просрочки.
    virtual Money lateFeePerDay() const;
    /// Максимальный срок одной аренды в днях.
    virtual int maxRentalDays() const;

    /// Свободен ли предмет.
    bool isAvailable() const;
    /// Резервирует предмет. @throws ItemNotAvailableException если он не свободен.
    void reserve();
    /// Снимает резерв. @throws InvalidStateException если предмет не в резерве.
    void releaseReservation();
    /// Выдаёт предмет в аренду. @throws ItemNotAvailableException если он недоступен.
    void markRented();
    /// Принимает предмет из аренды и добавляет износ. @throws InvalidStateException если он не в аренде.
    void markReturned(int wearAdded);
    /// Отправляет на обслуживание. @throws InvalidStateException если предмет не свободен.
    void sendToMaintenance();
    /// Завершает обслуживание и сбрасывает износ. @throws InvalidStateException если он не на обслуживании.
    void completeMaintenance();
    /// Списывает предмет. @throws InvalidStateException если он в аренде.
    void retire();
    /// Увеличивает износ (максимум 100). @throws InvalidItemDataException при отрицательном значении.
    void addWear(int points);
    /// Залог за аренду предмета.
    Money requiredDeposit() const;

private:
    int id_;
    std::string name_;
    Category category_;
    Money dailyRate_;
    ItemStatus status_ = ItemStatus::Available;
    int wearLevel_ = 0;
};

/// Велосипед.
class Bicycle : public RentalItem {
public:
    Bicycle(int id, std::string name, Category category, const Money& dailyRate, int frameSizeCm, bool electric);

    int frameSizeCm() const { return frameSizeCm_; }
    bool isElectric() const { return electric_; }

    std::string describe() const override;
    Money lateFeePerDay() const override;

private:
    int frameSizeCm_;
    bool electric_;
};

/// Автомобиль.
class Car : public RentalItem {
public:
    /// @throws InvalidItemDataException если номер пуст или число мест не положительно.
    Car(int id, std::string name, Category category, const Money& dailyRate, std::string plate, int seats,
        int mileageKm);

    const std::string& plate() const { return plate_; }
    int seats() const { return seats_; }
    int mileageKm() const { return mileageKm_; }

    std::string describe() const override;
    Money lateFeePerDay() const override;
    int maxRentalDays() const override;

    /// Добавляет пробег. @throws InvalidItemDataException при отрицательном значении.
    void addMileage(int km);
    /// Пробег с последнего обслуживания.
    int kmSinceService() const;
    /// Пора ли на техобслуживание.
    bool needsService() const;
    /// Фиксирует проведённое техобслуживание.
    void registerService();

private:
    std::string plate_;
    int seats_;
    int mileageKm_;
    int lastServiceKm_;
};

/// Электроинструмент.
class Tool : public RentalItem {
public:
    Tool(int id, std::string name, Category category, const Money& dailyRate, int powerWatts, bool needsTraining);

    int powerWatts() const { return powerWatts_; }
    bool needsTraining() const { return needsTraining_; }

    std::string describe() const override;
    Money lateFeePerDay() const override;
    int maxRentalDays() const override;

    /// Относится ли инструмент к мощным.
    bool isHeavyDuty() const;
    /// Плата за инструктаж (ноль, если инструктаж не нужен).
    Money trainingFee() const;

private:
    int powerWatts_;
    bool needsTraining_;
};

/// Электросамокат.
class Scooter : public RentalItem {
public:
    Scooter(int id, std::string name, Category category, const Money& dailyRate, int maxSpeedKmh);

    int maxSpeedKmh() const { return maxSpeedKmh_; }
    int batteryPercent() const { return batteryPercent_; }

    std::string describe() const override;
    int maxRentalDays() const override;

    /// Разряжает батарею. @throws InvalidItemDataException при отрицательном значении.
    void drain(int percent);
    /// Полностью заряжает батарею.
    void charge();
    /// Достаточно ли заряда для поездки.
    bool isRideable() const;

private:
    int maxSpeedKmh_;
    int batteryPercent_;
};

/// Аксессуар (шлем, детское кресло и т. п.), выдаваемый вместе с предметом.
class Accessory {
public:
    /// @throws InvalidItemDataException если название пусто, цена отрицательна или остаток отрицателен.
    Accessory(std::string name, const Money& pricePerDay, int stock);

    const std::string& name() const { return name_; }
    const Money& pricePerDay() const { return pricePerDay_; }
    int stock() const { return stock_; }
    int reserved() const { return reserved_; }

    /// Сколько штук доступно.
    int available() const;
    /// Резервирует штуки. @throws ItemNotAvailableException если не хватает.
    void reserve(int quantity);
    /// Возвращает штуки в наличие. @throws InvalidStateException если возвращается больше, чем выдано.
    void release(int quantity);
    /// Стоимость аренды аксессуара.
    Money costFor(int days, int quantity) const;

private:
    std::string name_;
    Money pricePerDay_;
    int stock_;
    int reserved_ = 0;
};

}  // namespace rental

#endif  // RENTAL_ITEMS_H
