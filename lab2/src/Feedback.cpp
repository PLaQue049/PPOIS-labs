#include "Feedback.h"

#include <algorithm>
#include <iterator>
#include <map>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int MIN_RATING = 1;
constexpr int MAX_RATING = 5;
constexpr int POSITIVE_RATING = 4;
constexpr int NEGATIVE_RATING = 2;
constexpr const char* ELLIPSIS = "...";
constexpr std::size_t ELLIPSIS_LENGTH = 3;

constexpr unsigned char UTF8_CONTINUATION_MASK = 0xC0;
constexpr unsigned char UTF8_CONTINUATION_TAG = 0x80;

constexpr const char* BAD_RATING_MESSAGE = "Оценка должна быть от 1 до 5";
constexpr const char* OVERDUE_TEXT = "Срок аренды по договору истёк, верните предмет. Договор №";

bool isContinuationByte(char byte) {
    return (static_cast<unsigned char>(byte) & UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION_TAG;
}

/// Число символов UTF-8 в строке (а не байтов).
std::size_t characterCount(const std::string& text) {
    return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char byte) { return !isContinuationByte(byte); }));
}

/// Сколько байтов занимают первые `characters` символов UTF-8.
std::size_t bytesForCharacters(const std::string& text, std::size_t characters) {
    std::size_t seen = 0;
    for (std::size_t index = 0; index < text.size(); ++index) {
        seen += isContinuationByte(text[index]) ? 0 : 1;
        if (seen > characters) {
            return index;
        }
    }
    return text.size();
}

}  // namespace

Review::Review(int customerId, int itemId, int rating, std::string text, const Date& writtenOn)
    : customerId_(customerId), itemId_(itemId), rating_(rating), text_(std::move(text)), writtenOn_(writtenOn) {
    if (rating_ < MIN_RATING || rating_ > MAX_RATING) {
        throw InvalidReviewException(BAD_RATING_MESSAGE);
    }
}

bool Review::isPositive() const {
    return rating_ >= POSITIVE_RATING;
}

bool Review::isNegative() const {
    return rating_ <= NEGATIVE_RATING;
}

std::string Review::shortText(std::size_t maxLength) const {
    if (characterCount(text_) <= maxLength || maxLength < ELLIPSIS_LENGTH) {
        return text_;
    }
    return text_.substr(0, bytesForCharacters(text_, maxLength - ELLIPSIS_LENGTH)) + ELLIPSIS;
}

void ReviewBoard::add(const Review& review) {
    reviews_.push_back(review);
}

double ReviewBoard::averageRating(int itemId) const {
    const std::vector<Review> own = reviewsFor(itemId);
    if (own.empty()) {
        return 0.0;
    }
    double sum = 0.0;
    for (const Review& review : own) {
        sum += review.rating();
    }
    return sum / static_cast<double>(own.size());
}

std::vector<Review> ReviewBoard::reviewsFor(int itemId) const {
    std::vector<Review> result;
    std::copy_if(reviews_.begin(), reviews_.end(), std::back_inserter(result),
                 [itemId](const Review& review) { return review.itemId() == itemId; });
    return result;
}

double ReviewBoard::positiveShare(int itemId) const {
    const std::vector<Review> own = reviewsFor(itemId);
    if (own.empty()) {
        return 0.0;
    }
    const auto positives = std::count_if(own.begin(), own.end(), [](const Review& review) { return review.isPositive(); });
    return static_cast<double>(positives) / static_cast<double>(own.size());
}

std::vector<int> ReviewBoard::topRated(std::size_t limit) const {
    std::map<int, double> averages;
    for (const Review& review : reviews_) {
        averages[review.itemId()] = averageRating(review.itemId());
    }
    std::vector<std::pair<int, double>> ranked(averages.begin(), averages.end());
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto& lhs, const auto& rhs) { return lhs.second > rhs.second; });
    std::vector<int> result;
    for (std::size_t index = 0; index < ranked.size() && index < limit; ++index) {
        result.push_back(ranked[index].first);
    }
    return result;
}

std::size_t ReviewBoard::count() const {
    return reviews_.size();
}

Notification::Notification(int recipientId, std::string text, const Date& createdOn)
    : recipientId_(recipientId), text_(std::move(text)), createdOn_(createdOn) {}

void Notification::markRead() {
    read_ = true;
}

bool Notification::isOlderThan(const Date& today, int days) const {
    return createdOn_.addDays(days) < today;
}

void NotificationCenter::send(int recipientId, const std::string& text, const Date& today) {
    notifications_.emplace_back(recipientId, text, today);
}

std::vector<const Notification*> NotificationCenter::unreadFor(int recipientId) const {
    std::vector<const Notification*> result;
    for (const Notification& notification : notifications_) {
        if (notification.recipientId() == recipientId && !notification.isRead()) {
            result.push_back(&notification);
        }
    }
    return result;
}

void NotificationCenter::markAllRead(int recipientId) {
    for (Notification& notification : notifications_) {
        if (notification.recipientId() == recipientId) {
            notification.markRead();
        }
    }
}

void NotificationCenter::notifyOverdue(const RentalContract& contract, const Date& today) {
    send(contract.customer()->id(), OVERDUE_TEXT + std::to_string(contract.id()), today);
}

std::size_t NotificationCenter::purgeOlderThan(const Date& today, int days) {
    const std::size_t before = notifications_.size();
    notifications_.erase(std::remove_if(notifications_.begin(), notifications_.end(),
                                        [&](const Notification& notification) { return notification.isOlderThan(today, days); }),
                         notifications_.end());
    return before - notifications_.size();
}

std::size_t NotificationCenter::count() const {
    return notifications_.size();
}

}  // namespace rental
