#include "Documents.h"

#include "Exceptions.h"

namespace rental {
namespace {

constexpr const char* EMPTY_NUMBER_MESSAGE = "Номер документа не может быть пустым";
constexpr const char* BAD_EXPIRY_MESSAGE = "Срок действия должен быть позже даты выдачи";
constexpr const char* BAD_RENEWAL_MESSAGE = "Новый срок должен быть позже текущего";
constexpr const char* NO_CATEGORIES_MESSAGE = "Не указаны категории удостоверения";
constexpr const char* DOCUMENT_KIND = "Документ";
constexpr const char* LICENSE_KIND = "Водительское удостоверение";

}  // namespace

IdentityDocument::IdentityDocument(std::string number, const Date& issueDate, const Date& expiryDate)
    : number_(std::move(number)), issueDate_(issueDate), expiryDate_(expiryDate) {
    if (number_.empty()) {
        throw InvalidDocumentException(EMPTY_NUMBER_MESSAGE);
    }
    if (expiryDate_ <= issueDate_) {
        throw InvalidDocumentException(BAD_EXPIRY_MESSAGE);
    }
}

std::string IdentityDocument::kind() const {
    return DOCUMENT_KIND;
}

bool IdentityDocument::isValidOn(const Date& date) const {
    return date >= issueDate_ && date < expiryDate_;
}

bool IdentityDocument::isExpiredOn(const Date& date) const {
    return date >= expiryDate_;
}

long long IdentityDocument::daysUntilExpiry(const Date& date) const {
    return date.daysUntil(expiryDate_);
}

void IdentityDocument::renew(const Date& newExpiryDate) {
    if (newExpiryDate <= expiryDate_) {
        throw InvalidDocumentException(BAD_RENEWAL_MESSAGE);
    }
    expiryDate_ = newExpiryDate;
}

DriverLicense::DriverLicense(std::string number, const Date& issueDate, const Date& expiryDate, std::string categories)
    : IdentityDocument(std::move(number), issueDate, expiryDate), categories_(std::move(categories)) {
    if (categories_.empty()) {
        throw InvalidDocumentException(NO_CATEGORIES_MESSAGE);
    }
}

std::string DriverLicense::kind() const {
    return LICENSE_KIND;
}

bool DriverLicense::allowsCategory(const std::string& category) const {
    return !category.empty() && categories_.find(category) != std::string::npos;
}

bool DriverLicense::needsRenewalSoon(const Date& date, int warningDays) const {
    return daysUntilExpiry(date) <= warningDays;
}

}  // namespace rental
