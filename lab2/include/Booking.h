#ifndef RENTAL_BOOKING_H
#define RENTAL_BOOKING_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "Customer.h"
#include "Dates.h"
#include "Items.h"

namespace rental {

/// Состояние бронирования.
enum class BookingStatus { Pending, Confirmed, Cancelled, Expired, Completed };

/// Название статуса бронирования для вывода.
std::string toString(BookingStatus status);

/// Бронирование предмета клиентом на период.
class Booking {
public:
    Booking(int id, std::shared_ptr<Customer> customer, std::shared_ptr<RentalItem> item, const Period& period,
            const Date& createdOn);

    int id() const { return id_; }
    const std::shared_ptr<Customer>& customer() const { return customer_; }
    const std::shared_ptr<RentalItem>& item() const { return item_; }
    const Period& period() const { return period_; }
    BookingStatus status() const { return status_; }
    const Date& createdOn() const { return createdOn_; }

    /// Подтверждает бронь. @throws InvalidStateException если она не в ожидании.
    void confirm();
    /// Отменяет бронь. @throws InvalidStateException если она уже завершена.
    void cancel();
    /// Завершает бронь после начала аренды. @throws InvalidStateException если она не подтверждена.
    void complete();
    /// Аннулирует неподтверждённую бронь по истечении срока удержания. Возвращает true, если бронь аннулирована.
    bool expireIfStale(const Date& today);
    /// Удерживает ли бронь предмет (в ожидании или подтверждена).
    bool isActive() const;
    /// Пересекается ли активная бронь с указанным периодом.
    bool conflictsWith(const Period& other) const;

private:
    int id_;
    std::shared_ptr<Customer> customer_;
    std::shared_ptr<RentalItem> item_;
    Period period_;
    BookingStatus status_ = BookingStatus::Pending;
    Date createdOn_;
};

/// Календарь бронирований.
class BookingCalendar {
public:
    /// Создаёт бронь. @throws BookingConflictException если предмет занят в этот период.
    std::shared_ptr<Booking> book(const std::shared_ptr<Customer>& customer, const std::shared_ptr<RentalItem>& item,
                                  const Period& period, const Date& today);
    /// @throws BookingNotFoundException если брони нет.
    std::shared_ptr<Booking> find(int id) const;
    /// Свободен ли предмет в указанный период.
    bool isFree(int itemId, const Period& period) const;
    /// Брони предмета.
    std::vector<std::shared_ptr<Booking>> bookingsForItem(int itemId) const;
    /// Брони клиента.
    std::vector<std::shared_ptr<Booking>> bookingsForCustomer(int customerId) const;
    /// Отменяет бронь по номеру.
    void cancel(int id);
    /// Аннулирует просроченные неподтверждённые брони, возвращает их число.
    std::size_t expireStale(const Date& today);
    /// Число активных броней.
    std::size_t activeCount() const;

private:
    std::vector<std::shared_ptr<Booking>> bookings_;
    int nextId_ = 1;
};

}  // namespace rental

#endif  // RENTAL_BOOKING_H
