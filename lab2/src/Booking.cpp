#include "Booking.h"

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int HOLD_DAYS = 3;  // сколько дней удерживается неподтверждённая бронь

constexpr const char* NOT_PENDING_MESSAGE = "Подтвердить можно только бронь в ожидании";
constexpr const char* ALREADY_FINISHED_MESSAGE = "Бронь уже завершена или отменена";
constexpr const char* NOT_CONFIRMED_MESSAGE = "Завершить можно только подтверждённую бронь";
constexpr const char* CONFLICT_MESSAGE = "Предмет уже забронирован на этот период: ";
constexpr const char* NOT_FOUND_MESSAGE = "Бронь не найдена: ";

}  // namespace

std::string toString(BookingStatus status) {
    switch (status) {
        case BookingStatus::Pending:
            return "Ожидает подтверждения";
        case BookingStatus::Confirmed:
            return "Подтверждена";
        case BookingStatus::Cancelled:
            return "Отменена";
        case BookingStatus::Expired:
            return "Истекла";
        default:
            return "Завершена";
    }
}

Booking::Booking(int id, std::shared_ptr<Customer> customer, std::shared_ptr<RentalItem> item, const Period& period,
                 const Date& createdOn)
    : id_(id), customer_(std::move(customer)), item_(std::move(item)), period_(period), createdOn_(createdOn) {}

void Booking::confirm() {
    if (status_ != BookingStatus::Pending) {
        throw InvalidStateException(NOT_PENDING_MESSAGE);
    }
    status_ = BookingStatus::Confirmed;
}

void Booking::cancel() {
    if (!isActive()) {
        throw InvalidStateException(ALREADY_FINISHED_MESSAGE);
    }
    status_ = BookingStatus::Cancelled;
}

void Booking::complete() {
    if (status_ != BookingStatus::Confirmed) {
        throw InvalidStateException(NOT_CONFIRMED_MESSAGE);
    }
    status_ = BookingStatus::Completed;
}

bool Booking::expireIfStale(const Date& today) {
    const bool stale = status_ == BookingStatus::Pending && createdOn_.addDays(HOLD_DAYS) < today;
    if (stale) {
        status_ = BookingStatus::Expired;
    }
    return stale;
}

bool Booking::isActive() const {
    return status_ == BookingStatus::Pending || status_ == BookingStatus::Confirmed;
}

bool Booking::conflictsWith(const Period& other) const {
    return isActive() && period_.overlaps(other);
}

std::shared_ptr<Booking> BookingCalendar::book(const std::shared_ptr<Customer>& customer,
                                               const std::shared_ptr<RentalItem>& item, const Period& period,
                                               const Date& today) {
    if (!isFree(item->id(), period)) {
        throw BookingConflictException(CONFLICT_MESSAGE + item->name());
    }
    auto booking = std::make_shared<Booking>(nextId_, customer, item, period, today);
    bookings_.push_back(booking);
    ++nextId_;
    return booking;
}

std::shared_ptr<Booking> BookingCalendar::find(int id) const {
    for (const auto& booking : bookings_) {
        if (booking->id() == id) {
            return booking;
        }
    }
    throw BookingNotFoundException(NOT_FOUND_MESSAGE + std::to_string(id));
}

bool BookingCalendar::isFree(int itemId, const Period& period) const {
    for (const auto& booking : bookingsForItem(itemId)) {
        if (booking->conflictsWith(period)) {
            return false;
        }
    }
    return true;
}

std::vector<std::shared_ptr<Booking>> BookingCalendar::bookingsForItem(int itemId) const {
    std::vector<std::shared_ptr<Booking>> result;
    for (const auto& booking : bookings_) {
        if (booking->item()->id() == itemId) {
            result.push_back(booking);
        }
    }
    return result;
}

std::vector<std::shared_ptr<Booking>> BookingCalendar::bookingsForCustomer(int customerId) const {
    std::vector<std::shared_ptr<Booking>> result;
    for (const auto& booking : bookings_) {
        if (booking->customer()->id() == customerId) {
            result.push_back(booking);
        }
    }
    return result;
}

void BookingCalendar::cancel(int id) {
    find(id)->cancel();
}

std::size_t BookingCalendar::expireStale(const Date& today) {
    std::size_t expired = 0;
    for (const auto& booking : bookings_) {
        expired += booking->expireIfStale(today) ? 1 : 0;
    }
    return expired;
}

std::size_t BookingCalendar::activeCount() const {
    std::size_t count = 0;
    for (const auto& booking : bookings_) {
        count += booking->isActive() ? 1 : 0;
    }
    return count;
}

}  // namespace rental
