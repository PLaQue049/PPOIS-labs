#include "Inventory.h"

#include "Exceptions.h"

namespace rental {
namespace {

constexpr const char* DUPLICATE_ITEM_MESSAGE = "Предмет с таким номером уже есть: ";
constexpr const char* ITEM_NOT_FOUND_MESSAGE = "Предмет не найден: ";
constexpr const char* RENTED_REMOVE_MESSAGE = "Нельзя удалить предмет, который в аренде";
constexpr const char* DUPLICATE_ACCESSORY_MESSAGE = "Аксессуар уже есть: ";
constexpr const char* ACCESSORY_NOT_FOUND_MESSAGE = "Аксессуар не найден: ";

}  // namespace

void Inventory::add(std::shared_ptr<RentalItem> item) {
    const int id = item->id();
    if (items_.count(id) != 0) {
        throw InvalidItemDataException(DUPLICATE_ITEM_MESSAGE + std::to_string(id));
    }
    items_[id] = std::move(item);
}

std::shared_ptr<RentalItem> Inventory::find(int id) const {
    const auto found = items_.find(id);
    if (found == items_.end()) {
        throw ItemNotFoundException(ITEM_NOT_FOUND_MESSAGE + std::to_string(id));
    }
    return found->second;
}

void Inventory::remove(int id) {
    const auto item = find(id);
    if (item->status() == ItemStatus::Rented) {
        throw InvalidStateException(RENTED_REMOVE_MESSAGE);
    }
    items_.erase(id);
}

std::vector<std::shared_ptr<RentalItem>> Inventory::availableItems() const {
    std::vector<std::shared_ptr<RentalItem>> result;
    for (const auto& entry : items_) {
        if (entry.second->isAvailable()) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::size_t Inventory::countByStatus(ItemStatus status) const {
    std::size_t count = 0;
    for (const auto& entry : items_) {
        count += entry.second->status() == status ? 1 : 0;
    }
    return count;
}

std::vector<std::shared_ptr<RentalItem>> Inventory::findByName(const std::string& part) const {
    std::vector<std::shared_ptr<RentalItem>> result;
    for (const auto& entry : items_) {
        if (entry.second->name().find(part) != std::string::npos) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<RentalItem>> Inventory::findByCategory(const std::string& categoryName) const {
    std::vector<std::shared_ptr<RentalItem>> result;
    for (const auto& entry : items_) {
        if (entry.second->category().name() == categoryName) {
            result.push_back(entry.second);
        }
    }
    return result;
}

std::vector<std::shared_ptr<RentalItem>> Inventory::all() const {
    std::vector<std::shared_ptr<RentalItem>> result;
    for (const auto& entry : items_) {
        result.push_back(entry.second);
    }
    return result;
}

std::size_t Inventory::size() const {
    return items_.size();
}

int Inventory::nextFreeId() const {
    return items_.empty() ? 1 : items_.rbegin()->first + 1;
}

Money Inventory::totalDailyRate() const {
    Money total;
    for (const auto& item : availableItems()) {
        total = total + item->dailyRate();
    }
    return total;
}

void Inventory::addAccessory(const Accessory& accessory) {
    if (accessories_.count(accessory.name()) != 0) {
        throw InvalidItemDataException(DUPLICATE_ACCESSORY_MESSAGE + accessory.name());
    }
    accessories_.emplace(accessory.name(), accessory);
}

Accessory& Inventory::accessory(const std::string& name) {
    const auto found = accessories_.find(name);
    if (found == accessories_.end()) {
        throw ItemNotFoundException(ACCESSORY_NOT_FOUND_MESSAGE + name);
    }
    return found->second;
}

}  // namespace rental
