#ifndef RENTAL_INVENTORY_H
#define RENTAL_INVENTORY_H

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Items.h"

namespace rental {

/// Склад: предметы проката и аксессуары.
class Inventory {
public:
    /// Добавляет предмет. @throws InvalidItemDataException если номер уже занят.
    void add(std::shared_ptr<RentalItem> item);
    /// @throws ItemNotFoundException если предмета нет.
    std::shared_ptr<RentalItem> find(int id) const;
    /// Удаляет предмет. @throws InvalidStateException если предмет в аренде.
    void remove(int id);
    /// Свободные предметы.
    std::vector<std::shared_ptr<RentalItem>> availableItems() const;
    /// Число предметов в указанном состоянии.
    std::size_t countByStatus(ItemStatus status) const;
    /// Предметы, в названии которых есть подстрока.
    std::vector<std::shared_ptr<RentalItem>> findByName(const std::string& part) const;
    /// Предметы указанной категории.
    std::vector<std::shared_ptr<RentalItem>> findByCategory(const std::string& categoryName) const;
    /// Все предметы по возрастанию номера.
    std::vector<std::shared_ptr<RentalItem>> all() const;
    /// Число предметов.
    std::size_t size() const;
    /// Первый свободный номер для нового предмета.
    int nextFreeId() const;
    /// Суммарный суточный тариф всех свободных предметов.
    Money totalDailyRate() const;
    /// Добавляет аксессуар. @throws InvalidItemDataException если такой уже есть.
    void addAccessory(const Accessory& accessory);
    /// @throws ItemNotFoundException если аксессуара нет.
    Accessory& accessory(const std::string& name);

private:
    std::map<int, std::shared_ptr<RentalItem>> items_;
    std::map<std::string, Accessory> accessories_;
};

}  // namespace rental

#endif  // RENTAL_INVENTORY_H
