#ifndef RENTAL_FEEDBACK_H
#define RENTAL_FEEDBACK_H

#include <cstddef>
#include <string>
#include <vector>

#include "Contract.h"
#include "Dates.h"

namespace rental {

/// Отзыв клиента о предмете.
class Review {
public:
    /// @throws InvalidReviewException если оценка вне диапазона 1–5.
    Review(int customerId, int itemId, int rating, std::string text, const Date& writtenOn);

    int customerId() const { return customerId_; }
    int itemId() const { return itemId_; }
    int rating() const { return rating_; }
    const std::string& text() const { return text_; }
    const Date& writtenOn() const { return writtenOn_; }

    /// Положительный ли отзыв (оценка 4 и выше).
    bool isPositive() const;
    /// Отрицательный ли отзыв (оценка 2 и ниже).
    bool isNegative() const;
    /// Текст, обрезанный до указанного числа символов (не байтов) с многоточием.
    std::string shortText(std::size_t maxLength) const;

private:
    int customerId_;
    int itemId_;
    int rating_;
    std::string text_;
    Date writtenOn_;
};

/// Доска отзывов.
class ReviewBoard {
public:
    /// Добавляет отзыв.
    void add(const Review& review);
    /// Средняя оценка предмета (ноль, если отзывов нет).
    double averageRating(int itemId) const;
    /// Отзывы о предмете.
    std::vector<Review> reviewsFor(int itemId) const;
    /// Доля положительных отзывов о предмете от 0 до 1.
    double positiveShare(int itemId) const;
    /// Номера предметов с наивысшей средней оценкой, не более limit.
    std::vector<int> topRated(std::size_t limit) const;
    /// Число отзывов.
    std::size_t count() const;

private:
    std::vector<Review> reviews_;
};

/// Уведомление клиенту.
class Notification {
public:
    Notification(int recipientId, std::string text, const Date& createdOn);

    int recipientId() const { return recipientId_; }
    const std::string& text() const { return text_; }
    const Date& createdOn() const { return createdOn_; }
    bool isRead() const { return read_; }

    /// Помечает уведомление прочитанным.
    void markRead();
    /// Старше ли уведомление указанного числа дней.
    bool isOlderThan(const Date& today, int days) const;

private:
    int recipientId_;
    std::string text_;
    Date createdOn_;
    bool read_ = false;
};

/// Центр уведомлений.
class NotificationCenter {
public:
    /// Отправляет уведомление клиенту.
    void send(int recipientId, const std::string& text, const Date& today);
    /// Непрочитанные уведомления клиента.
    std::vector<const Notification*> unreadFor(int recipientId) const;
    /// Помечает все уведомления клиента прочитанными.
    void markAllRead(int recipientId);
    /// Уведомляет клиента о просрочке договора.
    void notifyOverdue(const RentalContract& contract, const Date& today);
    /// Удаляет уведомления старше указанного числа дней, возвращает число удалённых.
    std::size_t purgeOlderThan(const Date& today, int days);
    /// Число уведомлений.
    std::size_t count() const;

private:
    std::vector<Notification> notifications_;
};

}  // namespace rental

#endif  // RENTAL_FEEDBACK_H
