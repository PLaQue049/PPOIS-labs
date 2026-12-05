#ifndef RENTAL_PRICING_H
#define RENTAL_PRICING_H

#include <memory>
#include <string>

#include "Dates.h"
#include "Money.h"

namespace rental {

/// Стратегия расчёта стоимости аренды (абстрактный класс).
class PricingPolicy {
public:
    virtual ~PricingPolicy() = default;

    /// Стоимость аренды по суточному тарифу за указанный период.
    virtual Money price(const Money& dailyRate, const Period& period) const = 0;
    /// Название стратегии.
    virtual std::string name() const = 0;
};

/// Простой расчёт: тариф, умноженный на число суток.
class FlatPricing : public PricingPolicy {
public:
    Money price(const Money& dailyRate, const Period& period) const override;
    std::string name() const override;
};

/// Скидки за длительную аренду.
class DiscountPricing : public PricingPolicy {
public:
    /// @throws InvalidPeriodException если проценты вне диапазона 0–100.
    DiscountPricing(int weeklyDiscountPercent, int monthlyDiscountPercent);

    int weeklyDiscountPercent() const { return weeklyDiscountPercent_; }
    int monthlyDiscountPercent() const { return monthlyDiscountPercent_; }

    Money price(const Money& dailyRate, const Period& period) const override;
    std::string name() const override;
    /// Скидка в процентах для указанной длительности аренды.
    int discountForDays(int days) const;

private:
    int weeklyDiscountPercent_;
    int monthlyDiscountPercent_;
};

/// Сезонная наценка на дни внутри высокого сезона.
class SeasonalPricing : public PricingPolicy {
public:
    /// @throws InvalidPeriodException при отрицательной наценке.
    SeasonalPricing(const Period& season, int surchargePercent);

    const Period& season() const { return season_; }
    int surchargePercent() const { return surchargePercent_; }

    Money price(const Money& dailyRate, const Period& period) const override;
    std::string name() const override;
    /// Сколько дней периода попадает в сезон.
    int seasonalDays(const Period& period) const;

private:
    Period season_;
    int surchargePercent_;
};

/// Тариф: стратегия расчёта и минимальный срок аренды.
class Tariff {
public:
    /// @throws InvalidPeriodException если минимальный срок меньше одних суток.
    Tariff(std::string name, std::shared_ptr<PricingPolicy> policy, int minDays);

    const std::string& name() const { return name_; }
    int minDays() const { return minDays_; }

    /// Рассчитывает стоимость. @throws InvalidPeriodException если период короче минимального срока.
    Money quote(const Money& dailyRate, const Period& period) const;
    /// Название применяемой стратегии.
    std::string policyName() const;

private:
    std::string name_;
    std::shared_ptr<PricingPolicy> policy_;
    int minDays_;
};

/// Промокод со скидкой.
class PromoCode {
public:
    /// @throws InvalidPromoCodeException если код пуст, скидка вне диапазона 1–100 или лимит не положителен.
    PromoCode(std::string code, int discountPercent, const Period& validPeriod, int usageLimit);

    const std::string& code() const { return code_; }
    int discountPercent() const { return discountPercent_; }
    const Period& validPeriod() const { return validPeriod_; }
    int usageLimit() const { return usageLimit_; }
    int usedCount() const { return usedCount_; }

    /// Действует ли промокод на указанную дату и не исчерпан ли лимит.
    bool isValidOn(const Date& date) const;
    /// Сколько использований осталось.
    int remainingUses() const;
    /// Применяет скидку к сумме.
    Money apply(const Money& amount) const;
    /// Фиксирует использование. @throws InvalidPromoCodeException если промокод недействителен.
    void registerUse(const Date& date);

private:
    std::string code_;
    int discountPercent_;
    Period validPeriod_;
    int usageLimit_;
    int usedCount_ = 0;
};

/// Расчёт НДС.
class TaxCalculator {
public:
    /// @throws InvalidPeriodException если ставка вне диапазона 0–100.
    explicit TaxCalculator(int vatPercent);

    int vatPercent() const { return vatPercent_; }

    /// Налог, начисляемый сверх суммы.
    Money taxFor(const Money& net) const;
    /// Сумма вместе с налогом.
    Money withTax(const Money& net) const;
    /// Налог, уже включённый в сумму.
    Money includedTax(const Money& gross) const;

private:
    int vatPercent_;
};

}  // namespace rental

#endif  // RENTAL_PRICING_H
