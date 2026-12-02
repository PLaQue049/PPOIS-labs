#ifndef RENTAL_EXCEPTIONS_H
#define RENTAL_EXCEPTIONS_H

#include <stdexcept>
#include <string>

namespace rental {

/// Базовое исключение предметной области «Прокат».
class RentalException : public std::runtime_error {
public:
    explicit RentalException(const std::string& message) : std::runtime_error(message) {}
};

/// Некорректные данные клиента, адреса или контактов.
class InvalidCustomerDataException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Клиент не найден в реестре.
class CustomerNotFoundException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Клиент заблокирован или не имеет права арендовать.
class CustomerBlockedException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Некорректные данные предмета проката.
class InvalidItemDataException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Предмет проката не найден.
class ItemNotFoundException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Предмет сейчас недоступен для аренды.
class ItemNotAvailableException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Некорректная дата или период аренды.
class InvalidPeriodException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Бронирование пересекается с уже существующим.
class BookingConflictException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Бронирование не найдено.
class BookingNotFoundException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Договор аренды не найден.
class ContractNotFoundException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Недостаточно средств для оплаты.
class InsufficientFundsException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Ошибка проведения платежа.
class PaymentException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Некорректный или просроченный документ.
class InvalidDocumentException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Ошибка операции с залогом.
class DepositException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Недопустимый переход между состояниями объекта.
class InvalidStateException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Промокод недействителен или исчерпан.
class InvalidPromoCodeException : public RentalException {
public:
    using RentalException::RentalException;
};

/// Некорректный отзыв.
class InvalidReviewException : public RentalException {
public:
    using RentalException::RentalException;
};

}  // namespace rental

#endif  // RENTAL_EXCEPTIONS_H
