#include "Pricing.h"

#include <algorithm>

#include "Exceptions.h"

namespace rental {
namespace {

constexpr int PERCENT_MAX = 100;
constexpr int WEEK_DAYS = 7;
constexpr int MONTH_DAYS = 30;

constexpr const char* BAD_PERCENT_MESSAGE = "Процент должен быть от 0 до 100";
constexpr const char* BAD_SURCHARGE_MESSAGE = "Наценка не может быть отрицательной";
constexpr const char* BAD_MIN_DAYS_MESSAGE = "Минимальный срок аренды — не менее суток";
constexpr const char* TOO_SHORT_MESSAGE = "Срок аренды короче минимального по тарифу";
constexpr const char* BAD_PROMO_MESSAGE = "Некорректные параметры промокода";
constexpr const char* PROMO_INVALID_MESSAGE = "Промокод недействителен или исчерпан";
constexpr const char* FLAT_NAME = "Стандартный";
constexpr const char* DISCOUNT_NAME = "Скидки за длительную аренду";
constexpr const char* SEASONAL_NAME = "Сезонный";

void requirePercent(int value) {
    if (value < 0 || value > PERCENT_MAX) {
        throw InvalidPeriodException(BAD_PERCENT_MESSAGE);
    }
}

}  // namespace

Money FlatPricing::price(const Money& dailyRate, const Period& period) const {
    return dailyRate * period.lengthInDays();
}

std::string FlatPricing::name() const {
    return FLAT_NAME;
}

DiscountPricing::DiscountPricing(int weeklyDiscountPercent, int monthlyDiscountPercent)
    : weeklyDiscountPercent_(weeklyDiscountPercent), monthlyDiscountPercent_(monthlyDiscountPercent) {
    requirePercent(weeklyDiscountPercent_);
    requirePercent(monthlyDiscountPercent_);
}

Money DiscountPricing::price(const Money& dailyRate, const Period& period) const {
    const Money full = dailyRate * period.lengthInDays();
    const int discount = discountForDays(period.lengthInDays());
    return full - full.percent(discount);
}

std::string DiscountPricing::name() const {
    return DISCOUNT_NAME;
}

int DiscountPricing::discountForDays(int days) const {
    if (days >= MONTH_DAYS) {
        return monthlyDiscountPercent_;
    }
    return days >= WEEK_DAYS ? weeklyDiscountPercent_ : 0;
}

SeasonalPricing::SeasonalPricing(const Period& season, int surchargePercent)
    : season_(season), surchargePercent_(surchargePercent) {
    if (surchargePercent_ < 0) {
        throw InvalidPeriodException(BAD_SURCHARGE_MESSAGE);
    }
}

Money SeasonalPricing::price(const Money& dailyRate, const Period& period) const {
    const Money base = dailyRate * period.lengthInDays();
    const Money surcharge = (dailyRate * seasonalDays(period)).percent(surchargePercent_);
    return base + surcharge;
}

std::string SeasonalPricing::name() const {
    return SEASONAL_NAME;
}

int SeasonalPricing::seasonalDays(const Period& period) const {
    int count = 0;
    for (int offset = 0; offset < period.lengthInDays(); ++offset) {
        const Date day = period.start().addDays(offset);
        count += season_.contains(day) ? 1 : 0;
    }
    return count;
}

Tariff::Tariff(std::string name, std::shared_ptr<PricingPolicy> policy, int minDays)
    : name_(std::move(name)), policy_(std::move(policy)), minDays_(minDays) {
    if (minDays_ < 1) {
        throw InvalidPeriodException(BAD_MIN_DAYS_MESSAGE);
    }
}

Money Tariff::quote(const Money& dailyRate, const Period& period) const {
    if (period.lengthInDays() < minDays_) {
        throw InvalidPeriodException(TOO_SHORT_MESSAGE);
    }
    return policy_->price(dailyRate, period);
}

std::string Tariff::policyName() const {
    return policy_->name();
}

PromoCode::PromoCode(std::string code, int discountPercent, const Period& validPeriod, int usageLimit)
    : code_(std::move(code)),
      discountPercent_(discountPercent),
      validPeriod_(validPeriod),
      usageLimit_(usageLimit) {
    const bool percentValid = discountPercent_ >= 1 && discountPercent_ <= PERCENT_MAX;
    if (code_.empty() || !percentValid || usageLimit_ <= 0) {
        throw InvalidPromoCodeException(BAD_PROMO_MESSAGE);
    }
}

bool PromoCode::isValidOn(const Date& date) const {
    return validPeriod_.contains(date) && usedCount_ < usageLimit_;
}

int PromoCode::remainingUses() const {
    return usageLimit_ - usedCount_;
}

Money PromoCode::apply(const Money& amount) const {
    return amount - amount.percent(discountPercent_);
}

void PromoCode::registerUse(const Date& date) {
    if (!isValidOn(date)) {
        throw InvalidPromoCodeException(PROMO_INVALID_MESSAGE);
    }
    ++usedCount_;
}

TaxCalculator::TaxCalculator(int vatPercent) : vatPercent_(vatPercent) {
    requirePercent(vatPercent_);
}

Money TaxCalculator::taxFor(const Money& net) const {
    return net.percent(vatPercent_);
}

Money TaxCalculator::withTax(const Money& net) const {
    return net + taxFor(net);
}

Money TaxCalculator::includedTax(const Money& gross) const {
    const Money net = Money(gross.cents() * PERCENT_MAX / (PERCENT_MAX + vatPercent_));
    return gross - net;
}

}  // namespace rental
