#ifndef RENTAL_SERVICE_H
#define RENTAL_SERVICE_H

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Booking.h"
#include "Contract.h"
#include "Customer.h"
#include "Dates.h"
#include "Feedback.h"
#include "Finance.h"
#include "Handover.h"
#include "Inventory.h"
#include "Maintenance.h"
#include "Pricing.h"

namespace rental {

/// Состояние предмета при возврате, сообщаемое сотрудником.
struct ReturnCondition {
    int wearAdded = 0;
    bool damaged = false;
    std::string notes;
    Money damageCost;
};

/// Сервис проката: связывает клиентов, склад, брони, договоры и платежи в единые сценарии.
class RentalService {
public:
    /// Создаёт сервис с тарифом «Стандартный» и НДС 20%; `today` — начальная дата часов.
    explicit RentalService(const Date& today);

    CustomerRegistry& customers() { return customers_; }
    Inventory& inventory() { return inventory_; }
    BookingCalendar& calendar() { return calendar_; }
    ContractRegistry& contracts() { return contracts_; }
    Ledger& ledger() { return ledger_; }
    MaintenanceLog& maintenance() { return maintenance_; }
    NotificationCenter& notifications() { return notifications_; }
    ReviewBoard& reviews() { return reviews_; }
    Clock& clock() { return clock_; }
    const Tariff& tariff() const { return tariff_; }
    const TaxCalculator& tax() const { return tax_; }

    /// Заменяет действующий тариф.
    void setTariff(const Tariff& tariff);
    /// Добавляет промокод. @throws InvalidPromoCodeException если такой код уже есть.
    void addPromoCode(const PromoCode& promo);

    /// Рассчитывает стоимость аренды с учётом тарифа, скидки лояльности и промокода.
    Money quote(int customerId, int itemId, const Period& period, const std::string& promoCode = "") const;
    /// Создаёт бронь. @throws BookingConflictException если предмет занят.
    std::shared_ptr<Booking> bookItem(int customerId, int itemId, const Period& period);
    /// Отменяет бронь.
    void cancelBooking(int bookingId);
    /// Оформляет аренду по брони: берёт оплату и залог, выдаёт предмет.
    std::shared_ptr<RentalContract> startRental(int bookingId, const std::shared_ptr<PaymentMethod>& method,
                                                const std::string& promoCode = "");
    /// Принимает предмет: штрафы, залог, обслуживание, уведомление клиенту.
    std::shared_ptr<ReturnReport> returnItem(int contractId, const ReturnCondition& condition);
    /// Продлевает аренду и списывает доплату.
    void extendRental(int contractId, int days);
    /// Страхует договор. @throws InvalidStateException если страховка уже оформлена.
    InsurancePolicy insureContract(int contractId);
    /// Отправляет предмет на обслуживание.
    MaintenanceTask& sendToMaintenance(int itemId, const std::string& description, const Money& estimate);
    /// Завершает обслуживание и возвращает предмет в прокат.
    void finishMaintenance(int taskId, const Money& actualCost);
    /// Оставляет отзыв. @throws InvalidReviewException если клиент не арендовал этот предмет.
    void leaveReview(int customerId, int itemId, int rating, const std::string& text);
    /// Переводит часы вперёд, аннулирует просроченные брони и уведомляет о просрочках.
    void advanceDays(int days);
    /// Просроченные на сегодня договоры.
    std::vector<std::shared_ptr<RentalContract>> overdueContracts() const;

private:
    void validateRequest(const Customer& customer, const RentalItem& item, const Period& period) const;
    Money applyDiscounts(const Money& price, const Customer& customer, const std::string& promoCode) const;
    const PromoCode& validPromo(const std::string& code) const;
    void requireStartable(const Booking& booking) const;
    void collectPayment(RentalContract& contract, const Money& price, const std::shared_ptr<PaymentMethod>& method);
    void completeStart(RentalContract& contract, Booking& booking, const Money& price,
                       const std::shared_ptr<PaymentMethod>& method, const std::string& promoCode);
    void settleReturn(RentalContract& contract, ReturnReport& report, const ReturnCondition& condition);
    Money settleDamage(RentalContract& contract, ReturnReport& report, const ReturnCondition& condition);
    void chargeExtra(const RentalContract& contract, const Money& amount);
    void recordDepositPayment(const RentalContract& contract);
    void scheduleRepair(const RentalItem& item, const ReturnCondition& condition);
    void takePayment(int contractId, const Money& amount, const std::shared_ptr<PaymentMethod>& method);

    Clock clock_;
    CustomerRegistry customers_;
    Inventory inventory_;
    BookingCalendar calendar_;
    ContractRegistry contracts_;
    Ledger ledger_;
    MaintenanceLog maintenance_;
    NotificationCenter notifications_;
    ReviewBoard reviews_;
    Tariff tariff_;
    TaxCalculator tax_;
    std::map<std::string, PromoCode> promoCodes_;
    std::map<int, std::shared_ptr<PaymentMethod>> contractMethods_;
    std::map<int, InsurancePolicy> policies_;
    int nextPolicyId_ = 1;
    int nextClaimId_ = 1;
};

}  // namespace rental

#endif  // RENTAL_SERVICE_H
