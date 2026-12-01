#ifndef RENTAL_DOCUMENTS_H
#define RENTAL_DOCUMENTS_H

#include <string>

#include "Dates.h"

namespace rental {

/// Документ, удостоверяющий личность клиента.
class IdentityDocument {
public:
    /// @throws InvalidDocumentException если номер пуст или срок действия не позже даты выдачи.
    IdentityDocument(std::string number, const Date& issueDate, const Date& expiryDate);
    virtual ~IdentityDocument() = default;

    const std::string& number() const { return number_; }
    const Date& issueDate() const { return issueDate_; }
    const Date& expiryDate() const { return expiryDate_; }

    /// Название вида документа.
    virtual std::string kind() const;
    /// Действителен ли документ на указанную дату.
    bool isValidOn(const Date& date) const;
    /// Истёк ли срок действия к указанной дате.
    bool isExpiredOn(const Date& date) const;
    /// Сколько дней осталось до окончания срока (отрицательное, если уже истёк).
    long long daysUntilExpiry(const Date& date) const;
    /// Продлевает документ. @throws InvalidDocumentException если новая дата не позже текущей.
    void renew(const Date& newExpiryDate);

private:
    std::string number_;
    Date issueDate_;
    Date expiryDate_;
};

/// Водительское удостоверение с категориями.
class DriverLicense : public IdentityDocument {
public:
    /// @throws InvalidDocumentException если категории не указаны.
    DriverLicense(std::string number, const Date& issueDate, const Date& expiryDate, std::string categories);

    const std::string& categories() const { return categories_; }

    std::string kind() const override;
    /// Разрешает ли удостоверение указанную категорию (например, "B").
    bool allowsCategory(const std::string& category) const;
    /// Нужно ли скоро продлевать удостоверение.
    bool needsRenewalSoon(const Date& date, int warningDays) const;

private:
    std::string categories_;
};

}  // namespace rental

#endif  // RENTAL_DOCUMENTS_H
