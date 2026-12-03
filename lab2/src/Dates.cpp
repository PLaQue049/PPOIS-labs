#include "Dates.h"

#include <cstdio>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int EPOCH_YEAR = 1970;
constexpr int MAX_YEAR = 2200;
constexpr int MONTHS_IN_YEAR = 12;
constexpr int DAYS_IN_WEEK = 7;
constexpr int EPOCH_WEEKDAY = 3;  // 1970-01-01 — четверг, понедельник = 0
constexpr int SATURDAY = 5;
constexpr int FEBRUARY = 2;
constexpr int LEAP_YEAR_STEP = 4;
constexpr int CENTURY = 100;
constexpr int LEAP_CENTURY_STEP = 400;
constexpr int DAYS_IN_YEAR = 365;
constexpr int DAYS_IN_LEAP_YEAR = 366;
constexpr int DAYS_IN_MONTH[MONTHS_IN_YEAR] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

constexpr std::size_t DATE_TEXT_LENGTH = 10;
constexpr std::size_t YEAR_DIGITS = 4;
constexpr std::size_t MONTH_POSITION = 5;
constexpr std::size_t DAY_POSITION = 8;
constexpr std::size_t MONTH_DIGITS = 2;
constexpr char DATE_SEPARATOR = '-';
constexpr int DECIMAL_BASE = 10;
constexpr std::size_t DATE_BUFFER_SIZE = 16;

constexpr const char* INVALID_DATE_MESSAGE = "Некорректная дата";
constexpr const char* INVALID_FORMAT_MESSAGE = "Дата должна иметь формат ГГГГ-ММ-ДД";
constexpr const char* INVALID_PERIOD_MESSAGE = "Дата окончания должна быть позже даты начала";
constexpr const char* NEGATIVE_ADVANCE_MESSAGE = "Часы нельзя вернуть назад";

int daysInYear(int year) {
    return Date::isLeapYear(year) ? DAYS_IN_LEAP_YEAR : DAYS_IN_YEAR;
}

int parseDigits(const std::string& text, std::size_t from, std::size_t count) {
    int value = 0;
    for (std::size_t i = from; i < from + count; ++i) {
        if (text[i] < '0' || text[i] > '9') {
            throw InvalidPeriodException(INVALID_FORMAT_MESSAGE);
        }
        value = value * DECIMAL_BASE + (text[i] - '0');
    }
    return value;
}

}  // namespace

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    const bool yearValid = year >= EPOCH_YEAR && year <= MAX_YEAR;
    const bool monthValid = month >= 1 && month <= MONTHS_IN_YEAR;
    if (!yearValid || !monthValid || day < 1 || day > daysInMonth(year, month)) {
        throw InvalidPeriodException(INVALID_DATE_MESSAGE);
    }
}

Date Date::parse(const std::string& text) {
    const bool separatorsValid = text.size() == DATE_TEXT_LENGTH && text[YEAR_DIGITS] == DATE_SEPARATOR &&
                                 text[DAY_POSITION - 1] == DATE_SEPARATOR;
    if (!separatorsValid) {
        throw InvalidPeriodException(INVALID_FORMAT_MESSAGE);
    }
    const int parsedYear = parseDigits(text, 0, YEAR_DIGITS);
    const int parsedMonth = parseDigits(text, MONTH_POSITION, MONTH_DIGITS);
    const int parsedDay = parseDigits(text, DAY_POSITION, MONTH_DIGITS);
    return Date(parsedYear, parsedMonth, parsedDay);
}

bool Date::isLeapYear(int year) {
    const bool divisibleByFour = year % LEAP_YEAR_STEP == 0;
    return (divisibleByFour && year % CENTURY != 0) || year % LEAP_CENTURY_STEP == 0;
}

int Date::daysInMonth(int year, int month) {
    if (month == FEBRUARY && isLeapYear(year)) {
        return DAYS_IN_MONTH[FEBRUARY - 1] + 1;
    }
    return DAYS_IN_MONTH[month - 1];
}

long long Date::toDayNumber() const {
    long long total = 0;
    for (int passedYear = EPOCH_YEAR; passedYear < year_; ++passedYear) {
        total += daysInYear(passedYear);
    }
    for (int passedMonth = 1; passedMonth < month_; ++passedMonth) {
        total += daysInMonth(year_, passedMonth);
    }
    return total + day_ - 1;
}

Date Date::fromDayNumber(long long dayNumber) {
    if (dayNumber < 0) {
        throw InvalidPeriodException(INVALID_DATE_MESSAGE);
    }
    int resultYear = EPOCH_YEAR;
    while (dayNumber >= daysInYear(resultYear)) {
        dayNumber -= daysInYear(resultYear);
        ++resultYear;
    }
    int resultMonth = 1;
    while (dayNumber >= daysInMonth(resultYear, resultMonth)) {
        dayNumber -= daysInMonth(resultYear, resultMonth);
        ++resultMonth;
    }
    return Date(resultYear, resultMonth, static_cast<int>(dayNumber) + 1);
}

Date Date::addDays(int days) const {
    return fromDayNumber(toDayNumber() + days);
}

long long Date::daysUntil(const Date& other) const {
    return other.toDayNumber() - toDayNumber();
}

int Date::dayOfWeek() const {
    return static_cast<int>((toDayNumber() + EPOCH_WEEKDAY) % DAYS_IN_WEEK);
}

bool Date::isWeekend() const {
    return dayOfWeek() >= SATURDAY;
}

std::string Date::toString() const {
    char buffer[DATE_BUFFER_SIZE];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year_, month_, day_);
    return buffer;
}

Period::Period(const Date& start, const Date& end) : start_(start), end_(end) {
    if (end <= start) {
        throw InvalidPeriodException(INVALID_PERIOD_MESSAGE);
    }
}

int Period::lengthInDays() const {
    return static_cast<int>(start_.daysUntil(end_));
}

bool Period::overlaps(const Period& other) const {
    return start_ < other.end_ && other.start_ < end_;
}

bool Period::contains(const Date& date) const {
    return date >= start_ && date < end_;
}

Period Period::extendedBy(int days) const {
    return Period(start_, end_.addDays(days));
}

Period Period::shiftedBy(int days) const {
    return Period(start_.addDays(days), end_.addDays(days));
}

bool Period::isBefore(const Date& date) const {
    return end_ <= date;
}

void Clock::setToday(const Date& today) {
    today_ = today;
}

void Clock::advanceDays(int days) {
    if (days < 0) {
        throw InvalidPeriodException(NEGATIVE_ADVANCE_MESSAGE);
    }
    today_ = today_.addDays(days);
}

}  // namespace rental
