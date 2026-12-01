# Лабораторная работа №2. Крупный ООП-проект — «Прокат»

Объектная модель сервиса проката (велосипеды, автомобили, инструменты, самокаты, аксессуары) на C++17:
клиенты и их документы, склад, тарифы и промокоды, бронирование, договоры аренды, платежи и залог,
штрафы за просрочку, повреждения и страховка, обслуживание техники, персонал, отзывы, уведомления и отчёты.

## Подробное описание классов

### Время (`Dates.h`)

**Date** — Календарная дата григорианского календаря (годы 1970–2200).

- Поля: `year_`, `month_`, `day_`
- Методы: `addDays`, `dayOfWeek`, `daysInMonth`, `daysUntil`, `fromDayNumber`, `isLeapYear`, `isWeekend`, `parse`, `toDayNumber`, `toString`
- Ассоциации: —

**Period** — Период аренды: полуинтервал [start, end), всегда не короче одного дня.

- Поля: `start_`, `end_`
- Методы: `contains`, `extendedBy`, `isBefore`, `lengthInDays`, `overlaps`, `shiftedBy`
- Ассоциации: Date

**Clock** — Системные часы проката: текущая дата, которой можно управлять (удобно для демонстрации и тестов).

- Поля: `today_`
- Методы: `advanceDays`, `setToday`
- Ассоциации: Date

### Деньги (`Money.h`)

**Money** — Денежная сумма в копейках (единая валюта — рубли).

- Поля: `cents_`
- Методы: `fromUnits`, `isNegative`, `isZero`, `negated`, `operator*`, `operator+`, `operator-`, `percent`, `toString`
- Ассоциации: —

### Контакты (`Contacts.h`)

**Address** — Почтовый адрес.

- Поля: `city_`, `street_`, `house_`, `postalCode_`
- Методы: `fullAddress`, `isSameCity`, `isSameStreet`
- Ассоциации: —

**ContactInfo** — Контактные данные: телефон и электронная почта.

- Поля: `phone_`, `email_`
- Методы: `changeEmail`, `changePhone`, `emailDomain`, `maskedPhone`
- Ассоциации: —

### Документы (`Documents.h`)

**IdentityDocument** — Документ, удостоверяющий личность клиента.

- Поля: `number_`, `issueDate_`, `expiryDate_`
- Методы: `daysUntilExpiry`, `isExpiredOn`, `isValidOn`, `kind`, `renew`
- Ассоциации: Date

**DriverLicense** : IdentityDocument — Водительское удостоверение с категориями.

- Поля: `categories_`
- Методы: `allowsCategory`, `kind`, `needsRenewalSoon`
- Ассоциации: Date, IdentityDocument

### Клиенты (`Customer.h`)

**LoyaltyCard** — Карта лояльности: баллы и накопленные траты.

- Поля: `points_`, `totalSpent_`
- Методы: `discountPercent`, `recordPurchase`, `spendPoints`, `tier`
- Ассоциации: Money

**Customer** — Клиент проката.

- Поля: `id_`, `name_`, `birthDate_`, `contact_`, `address_`, `status_`, `blockReason_`, `license_`, `loyalty_`
- Методы: `ageOn`, `attachLicense`, `block`, `canRent`, `hasValidLicenseFor`, `isAdult`, `isBlocked`, `requireCanRent`, `unblock`
- Ассоциации: Address, ContactInfo, Date, DriverLicense, LoyaltyCard

**CustomerRegistry** — Реестр клиентов.

- Поля: `customers_`, `nextId_`
- Методы: `all`, `blockedCustomers`, `count`, `find`, `findByName`, `registerCustomer`, `remove`
- Ассоциации: Address, ContactInfo, Customer, Date

### Предметы проката (`Items.h`)

**Category** — Категория предметов: требования к правам и размер залога.

- Поля: `name_`, `requiredLicense_`, `depositPercent_`
- Методы: `depositFor`, `needsLicense`
- Ассоциации: Money

**RentalItem** — Предмет проката (абстрактный базовый класс).

- Поля: `id_`, `name_`, `category_`, `dailyRate_`, `status_`, `wearLevel_`
- Методы: `addWear`, `completeMaintenance`, `describe`, `isAvailable`, `lateFeePerDay`, `markRented`, `markReturned`, `maxRentalDays`, `releaseReservation`, `requiredDeposit`, `reserve`, `retire`, `sendToMaintenance`
- Ассоциации: Category, Money

**Bicycle** : RentalItem — Велосипед.

- Поля: `frameSizeCm_`, `electric_`
- Методы: `describe`, `lateFeePerDay`
- Ассоциации: Money, RentalItem

**Car** : RentalItem — Автомобиль.

- Поля: `plate_`, `seats_`, `mileageKm_`, `lastServiceKm_`
- Методы: `addMileage`, `describe`, `kmSinceService`, `lateFeePerDay`, `maxRentalDays`, `needsService`, `registerService`
- Ассоциации: Money, RentalItem

**Tool** : RentalItem — Электроинструмент.

- Поля: `powerWatts_`, `needsTraining_`
- Методы: `describe`, `isHeavyDuty`, `lateFeePerDay`, `maxRentalDays`, `trainingFee`
- Ассоциации: Money, RentalItem

**Scooter** : RentalItem — Электросамокат.

- Поля: `maxSpeedKmh_`, `batteryPercent_`
- Методы: `charge`, `describe`, `drain`, `isRideable`, `maxRentalDays`
- Ассоциации: RentalItem

**Accessory** — Аксессуар (шлем, детское кресло и т. п.), выдаваемый вместе с предметом.

- Поля: `name_`, `pricePerDay_`, `stock_`, `reserved_`
- Методы: `available`, `costFor`, `release`, `reserve`
- Ассоциации: Money

### Склад (`Inventory.h`)

**Inventory** — Склад: предметы проката и аксессуары.

- Поля: `items_`, `accessories_`
- Методы: `accessory`, `add`, `addAccessory`, `all`, `availableItems`, `countByStatus`, `find`, `findByCategory`, `findByName`, `nextFreeId`, `remove`, `size`, `totalDailyRate`
- Ассоциации: Accessory, Money, RentalItem

### Тарифы и цены (`Pricing.h`)

**PricingPolicy** — Стратегия расчёта стоимости аренды (абстрактный класс).

- Поля: —
- Методы: `name`, `price`
- Ассоциации: Money, Period

**FlatPricing** : PricingPolicy — Простой расчёт: тариф, умноженный на число суток.

- Поля: —
- Методы: `name`, `price`
- Ассоциации: Money, Period, PricingPolicy

**DiscountPricing** : PricingPolicy — Скидки за длительную аренду.

- Поля: `weeklyDiscountPercent_`, `monthlyDiscountPercent_`
- Методы: `discountForDays`, `name`, `price`
- Ассоциации: Money, Period, PricingPolicy

**SeasonalPricing** : PricingPolicy — Сезонная наценка на дни внутри высокого сезона.

- Поля: `season_`, `surchargePercent_`
- Методы: `name`, `price`, `seasonalDays`
- Ассоциации: Money, Period, PricingPolicy

**Tariff** — Тариф: стратегия расчёта и минимальный срок аренды.

- Поля: `name_`, `policy_`, `minDays_`
- Методы: `policyName`, `quote`
- Ассоциации: Money, Period, PricingPolicy

**PromoCode** — Промокод со скидкой.

- Поля: `code_`, `discountPercent_`, `validPeriod_`, `usageLimit_`, `usedCount_`
- Методы: `apply`, `isValidOn`, `registerUse`, `remainingUses`
- Ассоциации: Date, Money, Period

**TaxCalculator** — Расчёт НДС.

- Поля: `vatPercent_`
- Методы: `includedTax`, `taxFor`, `withTax`
- Ассоциации: Money

### Бронирование (`Booking.h`)

**Booking** — Бронирование предмета клиентом на период.

- Поля: `id_`, `customer_`, `item_`, `period_`, `status_`, `createdOn_`
- Методы: `cancel`, `complete`, `confirm`, `conflictsWith`, `expireIfStale`, `isActive`
- Ассоциации: Customer, Date, Period, RentalItem

**BookingCalendar** — Календарь бронирований.

- Поля: `bookings_`, `nextId_`
- Методы: `activeCount`, `book`, `bookingsForCustomer`, `bookingsForItem`, `cancel`, `expireStale`, `find`, `isFree`
- Ассоциации: Booking, Customer, Date, Period, RentalItem

### Финансы (`Finance.h`)

**PaymentMethod** — Способ оплаты (абстрактный класс).

- Поля: —
- Методы: `charge`, `label`, `refund`
- Ассоциации: Money

**CashMethod** : PaymentMethod — Оплата наличными.

- Поля: `collected_`
- Методы: `charge`, `label`, `refund`
- Ассоциации: Money, PaymentMethod

**CardMethod** : PaymentMethod — Оплата банковской картой.

- Поля: `number_`, `holder_`, `balance_`
- Методы: `charge`, `label`, `maskedNumber`, `refund`, `topUp`
- Ассоциации: Money, PaymentMethod

**Payment** — Платёж по договору.

- Поля: `id_`, `contractId_`, `amount_`, `method_`, `status_`, `paidOn_`
- Методы: `isSettled`, `process`, `refund`, `settleFromDeposit`
- Ассоциации: Date, Money, PaymentMethod

**Deposit** — Залог за предмет проката.

- Поля: `amount_`, `withheld_`, `status_`
- Методы: `hold`, `isHeld`, `refundable`, `release`, `withhold`
- Ассоциации: Money

**Penalty** — Штраф по договору.

- Поля: `contractId_`, `reason_`, `amount_`, `waived_`
- Методы: `effectiveAmount`, `forLateReturn`, `waive`
- Ассоциации: Money

**InvoiceLine** — Строка счёта.

- Поля: `description_`, `amount_`
- Методы: `isDiscount`
- Ассоциации: Money

**Invoice** — Счёт по договору аренды.

- Поля: `id_`, `contractId_`, `issuedOn_`, `lines_`, `paid_`
- Методы: `addLine`, `addTax`, `applyDiscount`, `lineCount`, `markPaid`, `total`
- Ассоциации: Date, InvoiceLine, Money, TaxCalculator

**Ledger** — Журнал платежей.

- Поля: `payments_`, `nextPaymentId_`
- Методы: `count`, `incomeOn`, `nextPaymentId`, `paymentsOf`, `record`, `refundedTotal`, `totalIncome`
- Ассоциации: Money, Payment, Period