# Лабораторная работа №2. Крупный ООП-проект — «Прокат»

Объектная модель сервиса проката (велосипеды, автомобили, инструменты, самокаты, аксессуары) на C++17:
клиенты и их документы, склад, тарифы и промокоды, бронирование, договоры аренды, платежи и залог,
штрафы за просрочку, повреждения и страховка, обслуживание техники, персонал, отзывы, уведомления и отчёты.

Сценарий работы (класс `RentalService`): регистрация клиента → бронь → оформление договора с оплатой и залогом →
выдача предмета → возврат (штрафы, повреждения, возврат залога, ремонт) → отзыв и отчёты.

## Итоговая статистика

| Показатель | Требование | Факт |
|---|---|---|
| Классы | не менее 50 | 57 |
| Поля | не менее 150 | 194 |
| Поведения | не менее 100 | 282 |
| Ассоциации | не менее 30 | 162 |
| Собственные исключения | не менее 12 | 18 |

## Таблица классов

Формат: `Класс | Поля | Методы | Ассоциации`.

| Класс | Модуль | Поля | Методы | Ассоциации (связанные классы) |
|---|---|---|---|---|
| Booking | Booking.h | 6 | 6 | Customer, Date, Period, RentalItem |
| BookingCalendar | Booking.h | 2 | 8 | Booking, Customer, Date, Period, RentalItem |
| Address | Contacts.h | 4 | 3 | — |
| ContactInfo | Contacts.h | 2 | 4 | — |
| RentalContract | Contract.h | 8 | 9 | Customer, Date, Deposit, Money, Period, RentalItem |
| ContractRegistry | Contract.h | 2 | 7 | Customer, Date, Deposit, Money, Period, RentalContract, RentalItem |
| LoyaltyCard | Customer.h | 2 | 4 | Money |
| Customer | Customer.h | 9 | 9 | Address, ContactInfo, Date, DriverLicense, LoyaltyCard |
| CustomerRegistry | Customer.h | 2 | 7 | Address, ContactInfo, Customer, Date |
| Date | Dates.h | 3 | 10 | — |
| Period | Dates.h | 2 | 6 | Date |
| Clock | Dates.h | 1 | 2 | Date |
| IdentityDocument | Documents.h | 3 | 5 | Date |
| DriverLicense | Documents.h | 1 | 3 | Date, IdentityDocument |
| Review | Feedback.h | 5 | 3 | Date |
| ReviewBoard | Feedback.h | 1 | 6 | Review |
| Notification | Feedback.h | 4 | 2 | Date |
| NotificationCenter | Feedback.h | 1 | 6 | Date, Notification, RentalContract |
| PaymentMethod | Finance.h | 0 | 3 | Money |
| CashMethod | Finance.h | 1 | 3 | Money, PaymentMethod |
| CardMethod | Finance.h | 3 | 5 | Money, PaymentMethod |
| Payment | Finance.h | 6 | 4 | Date, Money, PaymentMethod |
| Deposit | Finance.h | 3 | 5 | Money |
| Penalty | Finance.h | 4 | 3 | Money |
| InvoiceLine | Finance.h | 2 | 1 | Money |
| Invoice | Finance.h | 5 | 6 | Date, InvoiceLine, Money, TaxCalculator |
| Ledger | Finance.h | 2 | 7 | Money, Payment, Period |
| HandoverAct | Handover.h | 5 | 2 | ConditionReport, Date, Employee, RentalContract |
| ReturnReport | Handover.h | 4 | 5 | ConditionReport, Date, Money, Penalty, RentalContract |
| Inventory | Inventory.h | 2 | 13 | Accessory, Money, RentalItem |
| Category | Items.h | 3 | 2 | Money |
| RentalItem | Items.h | 6 | 13 | Category, Money |
| Bicycle | Items.h | 2 | 2 | Money, RentalItem |
| Car | Items.h | 4 | 7 | Money, RentalItem |
| Tool | Items.h | 2 | 5 | Money, RentalItem |
| Scooter | Items.h | 2 | 5 | RentalItem |
| Accessory | Items.h | 4 | 4 | Money |
| ConditionReport | Maintenance.h | 5 | 3 | Date |
| MaintenanceTask | Maintenance.h | 6 | 5 | Date, Money |
| MaintenanceLog | Maintenance.h | 2 | 7 | Date, MaintenanceTask, Money |
| InsurancePolicy | Maintenance.h | 5 | 4 | Date, Money, Period |
| DamageClaim | Maintenance.h | 5 | 4 | ConditionReport, Date, Deposit, InsurancePolicy, Money |
| Money | Money.h | 1 | 9 | — |
| PricingPolicy | Pricing.h | 0 | 2 | Money, Period |
| FlatPricing | Pricing.h | 0 | 2 | Money, Period, PricingPolicy |
| DiscountPricing | Pricing.h | 2 | 3 | Money, Period, PricingPolicy |
| SeasonalPricing | Pricing.h | 2 | 3 | Money, Period, PricingPolicy |
| Tariff | Pricing.h | 3 | 2 | Money, Period, PricingPolicy |
| PromoCode | Pricing.h | 5 | 4 | Date, Money, Period |
| TaxCalculator | Pricing.h | 1 | 3 | Money |
| ReportGenerator | Reports.h | 3 | 6 | ContractRegistry, Date, Inventory, Ledger, Money, Period, RentalItem |
| ReturnCondition | Service.h | 4 | 0 | Money |
| RentalService | Service.h | 16 | 14 | Booking, BookingCalendar, Clock, ContractRegistry, CustomerRegistry, InsurancePolicy, Inventory, Ledger, MaintenanceLog, MaintenanceTask, Money, NotificationCenter, PaymentMethod, Period, PromoCode, RentalContract, ReturnCondition, ReturnReport, ReviewBoard, Tariff, TaxCalculator |
| Employee | Staff.h | 6 | 4 | Date, Money |
| Manager | Staff.h | 2 | 3 | Customer, Date, Employee, RentalItem |
| Technician | Staff.h | 2 | 3 | ConditionReport, Date, Employee, MaintenanceTask, Money, RentalItem |
| RentalPoint | Staff.h | 6 | 6 | Address, Employee, Inventory, Manager, Money |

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

### Договоры аренды (`Contract.h`)

**RentalContract** — Договор аренды.

- Поля: `id_`, `customer_`, `item_`, `period_`, `totalPrice_`, `deposit_`, `status_`, `returnedOn_`
- Методы: `activate`, `cancel`, `close`, `extend`, `isActive`, `isOverdueOn`, `overdueDays`, `plannedDays`, `remainingDays`
- Ассоциации: Customer, Date, Deposit, Money, Period, RentalItem

**ContractRegistry** — Реестр договоров.

- Поля: `contracts_`, `nextId_`
- Методы: `activeCount`, `activeOf`, `all`, `byItem`, `find`, `open`, `overdueOn`
- Ассоциации: Customer, Date, Deposit, Money, Period, RentalContract, RentalItem

### Обслуживание и страхование (`Maintenance.h`)

**ConditionReport** — Отчёт о состоянии предмета после осмотра.

- Поля: `itemId_`, `inspectedOn_`, `wearLevel_`, `notes_`, `damaged_`
- Методы: `requiresRepair`, `summary`, `wearIncreaseFrom`
- Ассоциации: Date

**MaintenanceTask** — Задача обслуживания или ремонта предмета.

- Поля: `id_`, `itemId_`, `description_`, `cost_`, `dueOn_`, `status_`
- Методы: `complete`, `isDone`, `isOverdueOn`, `postpone`, `start`
- Ассоциации: Date, Money

**MaintenanceLog** — Журнал обслуживания.

- Поля: `tasks_`, `nextId_`
- Методы: `completeTask`, `overdueTasks`, `pendingCount`, `schedule`, `task`, `tasksForItem`, `totalCost`
- Ассоциации: Date, MaintenanceTask, Money

**InsurancePolicy** — Страховой полис на аренду.

- Поля: `id_`, `contractId_`, `coveragePercent_`, `premium_`, `validPeriod_`
- Методы: `coveredAmount`, `isActiveOn`, `premiumFor`, `uncoveredAmount`
- Ассоциации: Date, Money, Period

**DamageClaim** — Заявка на возмещение ущерба.

- Поля: `id_`, `contractId_`, `report_`, `estimatedCost_`, `status_`
- Методы: `approve`, `assess`, `reject`, `settle`
- Ассоциации: ConditionReport, Date, Deposit, InsurancePolicy, Money

### Персонал и пункт проката (`Staff.h`)

**Employee** — Сотрудник проката.

- Поля: `id_`, `name_`, `position_`, `monthlySalary_`, `hiredOn_`, `active_`
- Методы: `annualSalary`, `dismiss`, `raiseSalary`, `yearsOfService`
- Ассоциации: Date, Money

**Manager** : Employee — Менеджер: утверждает скидки и аренду.

- Поля: `discountLimitPercent_`, `approvedCount_`
- Методы: `approveDiscount`, `approveRental`, `canApproveDiscount`
- Ассоциации: Customer, Date, Employee, RentalItem

**Technician** : Employee — Техник: осматривает и обслуживает предметы.

- Поля: `specialization_`, `inspectionsDone_`
- Методы: `canService`, `inspect`, `performMaintenance`
- Ассоциации: ConditionReport, Date, Employee, MaintenanceTask, Money, RentalItem

**RentalPoint** — Пункт проката: адрес, склад и сотрудники.

- Поля: `name_`, `address_`, `inventory_`, `employees_`, `openingHour_`, `closingHour_`
- Методы: `dismiss`, `findManager`, `hire`, `isOpenAt`, `monthlyPayroll`, `staffCount`
- Ассоциации: Address, Employee, Inventory, Manager, Money

### Акты выдачи и возврата (`Handover.h`)

**HandoverAct** — Акт выдачи предмета клиенту.

- Поля: `contract_`, `employee_`, `report_`, `date_`, `signed_`
- Методы: `hasDamage`, `sign`
- Ассоциации: ConditionReport, Date, Employee, RentalContract

**ReturnReport** — Отчёт о возврате предмета: просрочка, состояние, штрафы.

- Поля: `contract_`, `returnedOn_`, `report_`, `penalties_`
- Методы: `addPenalty`, `hasDamage`, `isLate`, `lateDays`, `totalPenalties`
- Ассоциации: ConditionReport, Date, Money, Penalty, RentalContract

### Отзывы и уведомления (`Feedback.h`)

**Review** — Отзыв клиента о предмете.

- Поля: `customerId_`, `itemId_`, `rating_`, `text_`, `writtenOn_`
- Методы: `isNegative`, `isPositive`, `shortText`
- Ассоциации: Date

**ReviewBoard** — Доска отзывов.

- Поля: `reviews_`
- Методы: `add`, `averageRating`, `count`, `positiveShare`, `reviewsFor`, `topRated`
- Ассоциации: Review

**Notification** — Уведомление клиенту.

- Поля: `recipientId_`, `text_`, `createdOn_`, `read_`
- Методы: `isOlderThan`, `markRead`
- Ассоциации: Date

**NotificationCenter** — Центр уведомлений.

- Поля: `notifications_`
- Методы: `count`, `markAllRead`, `notifyOverdue`, `purgeOlderThan`, `send`, `unreadFor`
- Ассоциации: Date, Notification, RentalContract

### Отчёты (`Reports.h`)

**ReportGenerator** — Формирует отчёты по прокату. Хранит ссылки на реестры, которые должны жить дольше генератора.

- Поля: `contracts_`, `ledger_`, `inventory_`
- Методы: `averageContractPrice`, `mostRentedItem`, `overdueReport`, `revenue`, `summary`, `utilization`
- Ассоциации: ContractRegistry, Date, Inventory, Ledger, Money, Period, RentalItem

### Сервис (фасад) (`Service.h`)

**ReturnCondition** — Состояние предмета при возврате, сообщаемое сотрудником.

- Поля: `wearAdded`, `damaged`, `notes`, `damageCost`
- Методы: —
- Ассоциации: Money

**RentalService** — Сервис проката: связывает клиентов, склад, брони, договоры и платежи в единые сценарии.

- Поля: `clock_`, `customers_`, `inventory_`, `calendar_`, `contracts_`, `ledger_`, `maintenance_`, `notifications_`, `reviews_`, `tariff_`, `tax_`, `promoCodes_`, `contractMethods_`, `policies_`, `nextPolicyId_`, `nextClaimId_`
- Методы: `addPromoCode`, `advanceDays`, `bookItem`, `cancelBooking`, `extendRental`, `finishMaintenance`, `insureContract`, `leaveReview`, `overdueContracts`, `quote`, `returnItem`, `sendToMaintenance`, `setTariff`, `startRental`
- Ассоциации: Booking, BookingCalendar, Clock, ContractRegistry, CustomerRegistry, InsurancePolicy, Inventory, Ledger, MaintenanceLog, MaintenanceTask, Money, NotificationCenter, PaymentMethod, Period, PromoCode, RentalContract, ReturnCondition, ReturnReport, ReviewBoard, Tariff, TaxCalculator

## Исключения

Все исключения наследуются от `RentalException` (она, в свою очередь, от `std::runtime_error`).

- **BookingConflictException** — Бронирование пересекается с уже существующим.
- **BookingNotFoundException** — Бронирование не найдено.
- **ContractNotFoundException** — Договор аренды не найден.
- **CustomerBlockedException** — Клиент заблокирован или не имеет права арендовать.
- **CustomerNotFoundException** — Клиент не найден в реестре.
- **DepositException** — Ошибка операции с залогом.
- **InsufficientFundsException** — Недостаточно средств для оплаты.
- **InvalidCustomerDataException** — Некорректные данные клиента, адреса или контактов.
- **InvalidDocumentException** — Некорректный или просроченный документ.
- **InvalidItemDataException** — Некорректные данные предмета проката.
- **InvalidPeriodException** — Некорректная дата или период аренды.
- **InvalidPromoCodeException** — Промокод недействителен или исчерпан.
- **InvalidReviewException** — Некорректный отзыв.
- **InvalidStateException** — Недопустимый переход между состояниями объекта.
- **ItemNotAvailableException** — Предмет сейчас недоступен для аренды.
- **ItemNotFoundException** — Предмет проката не найден.
- **PaymentException** — Ошибка проведения платежа.
- **RentalException** — Базовое исключение предметной области «Прокат».

