#ifndef RENTAL_DATES_H
#define RENTAL_DATES_H

#include <string>

namespace rental {

/// Календарная дата григорианского календаря (годы 1970–2200).
class Date {
public:
    /// @throws InvalidPeriodException если дата не существует.
    Date(int year, int month, int day);

    /// Разбирает дату вида `YYYY-MM-DD`. @throws InvalidPeriodException при ошибке формата.
    static Date parse(const std::string& text);

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }

    /// Проверяет, является ли год високосным.
    static bool isLeapYear(int year);
    /// Число дней в месяце указанного года.
    static int daysInMonth(int year, int month);
    /// Номер дня, считая от 1970-01-01 (нулевой день).
    long long toDayNumber() const;
    /// Дата по номеру дня от 1970-01-01.
    static Date fromDayNumber(long long dayNumber);

    /// Дата, сдвинутая на указанное число дней (может быть отрицательным).
    Date addDays(int days) const;
    /// Число дней от этой даты до другой (отрицательное, если другая раньше).
    long long daysUntil(const Date& other) const;
    /// День недели: 0 — понедельник, 6 — воскресенье.
    int dayOfWeek() const;
    /// Суббота или воскресенье.
    bool isWeekend() const;
    /// Текстовая запись `YYYY-MM-DD`.
    std::string toString() const;

private:
    int year_;
    int month_;
    int day_;
};

inline bool operator==(const Date& lhs, const Date& rhs) { return lhs.toDayNumber() == rhs.toDayNumber(); }
inline bool operator!=(const Date& lhs, const Date& rhs) { return !(lhs == rhs); }
inline bool operator<(const Date& lhs, const Date& rhs) { return lhs.toDayNumber() < rhs.toDayNumber(); }
inline bool operator<=(const Date& lhs, const Date& rhs) { return !(rhs < lhs); }
inline bool operator>(const Date& lhs, const Date& rhs) { return rhs < lhs; }
inline bool operator>=(const Date& lhs, const Date& rhs) { return !(lhs < rhs); }

/// Период аренды: полуинтервал [start, end), всегда не короче одного дня.
class Period {
public:
    /// @throws InvalidPeriodException если end не позже start.
    Period(const Date& start, const Date& end);

    const Date& start() const { return start_; }
    const Date& end() const { return end_; }

    /// Длительность в днях.
    int lengthInDays() const;
    /// Пересекаются ли два периода.
    bool overlaps(const Period& other) const;
    /// Входит ли дата в период.
    bool contains(const Date& date) const;
    /// Период, продлённый на указанное число дней.
    Period extendedBy(int days) const;
    /// Период, сдвинутый на указанное число дней.
    Period shiftedBy(int days) const;
    /// Закончился ли период к указанной дате.
    bool isBefore(const Date& date) const;

private:
    Date start_;
    Date end_;
};

/// Системные часы проката: текущая дата, которой можно управлять (удобно для демонстрации и тестов).
class Clock {
public:
    explicit Clock(const Date& today) : today_(today) {}

    const Date& today() const { return today_; }
    /// Устанавливает текущую дату.
    void setToday(const Date& today);
    /// Переводит часы вперёд. @throws InvalidPeriodException при отрицательном числе дней.
    void advanceDays(int days);

private:
    Date today_;
};

}  // namespace rental

#endif  // RENTAL_DATES_H
