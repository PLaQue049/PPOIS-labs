#include "Cli.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <exception>
#include <istream>
#include <memory>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>

#include "Reports.h"
#include "Service.h"

namespace cli {
namespace {

using namespace rental;  // NOLINT: меню целиком работает с классами проката

constexpr int EXIT_CHOICE = 0;
constexpr int SUCCESS_CODE = 0;
constexpr int CARD_PAYMENT_CHOICE = 2;
constexpr int BICYCLE_CHOICE = 1;
constexpr int CAR_CHOICE = 2;
constexpr int TOOL_CHOICE = 3;
constexpr int SCOOTER_CHOICE = 4;
constexpr int BICYCLE_DEPOSIT_PERCENT = 50;
constexpr int CAR_DEPOSIT_PERCENT = 100;
constexpr int TOOL_DEPOSIT_PERCENT = 80;
constexpr int SCOOTER_DEPOSIT_PERCENT = 60;
constexpr int DEMO_LICENSE_DAYS = 365;
constexpr int DEMO_PROMO_DAYS = 30;
constexpr int DEMO_DISCOUNT_PERCENT = 10;
constexpr int DEMO_PROMO_LIMIT = 100;

constexpr const char* MENU_HEADER = "\n=== Прокат ===";
constexpr const char* CHOICE_PROMPT = "Выберите пункт: ";
constexpr const char* UNKNOWN_CHOICE_MESSAGE = "Нет такого пункта меню";
constexpr const char* ERROR_PREFIX = "Ошибка: ";
constexpr const char* INPUT_ENDED_MESSAGE = "Ввод завершён";
constexpr const char* NUMBER_EXPECTED_MESSAGE = "Ожидалось целое число";
constexpr const char* BAD_CHOICE_MESSAGE = "Нужно выбрать один из предложенных вариантов";

const std::array<std::string, 4> YES_ANSWERS = {"д", "да", "y", "yes"};

struct Context {
    RentalService service;
    std::istream& in;
    std::ostream& out;
};

std::string readText(Context& context, const char* prompt) {
    context.out << prompt;
    std::string line;
    if (!std::getline(context.in, line)) {
        throw std::runtime_error(INPUT_ENDED_MESSAGE);
    }
    return line;
}

int readInt(Context& context, const char* prompt) {
    const std::string text = readText(context, prompt);
    int value = 0;
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc() || result.ptr != end) {
        throw std::runtime_error(NUMBER_EXPECTED_MESSAGE);
    }
    return value;
}

Date readDate(Context& context, const char* prompt) {
    return Date::parse(readText(context, prompt));
}

Money readMoney(Context& context, const char* prompt) {
    return Money::fromUnits(readInt(context, prompt));
}

bool readYesNo(Context& context, const char* prompt) {
    const std::string text = readText(context, prompt);
    return std::find(YES_ANSWERS.begin(), YES_ANSWERS.end(), text) != YES_ANSWERS.end();
}

Period readPeriod(Context& context) {
    const Date start = readDate(context, "Дата начала (ГГГГ-ММ-ДД): ");
    const int days = readInt(context, "Число суток: ");
    return Period(start, start.addDays(days));
}

std::shared_ptr<PaymentMethod> readPaymentMethod(Context& context) {
    if (readInt(context, "Оплата: 1 — наличные, 2 — карта: ") != CARD_PAYMENT_CHOICE) {
        return std::make_shared<CashMethod>();
    }
    const std::string number = readText(context, "Номер карты (16 цифр): ");
    const std::string holder = readText(context, "Владелец: ");
    const Money balance = readMoney(context, "Баланс карты, руб.: ");
    return std::make_shared<CardMethod>(number, holder, balance);
}

void createDemoCustomers(RentalService& service) {
    const Address address("Москва", "Тверская", "1", "125009");
    const auto ivan = service.customers().registerCustomer("Иван Петров", Date(1990, 5, 17),
                                                           ContactInfo("+7 900 123-45-67", "ivan@example.com"), address);
    service.customers().registerCustomer("Анна Смирнова", Date(1995, 3, 2),
                                         ContactInfo("+7 911 765-43-21", "anna@example.com"), address);
    const Date today = service.clock().today();
    ivan->attachLicense(DriverLicense("77 12 345678", Date(2015, 1, 1), today.addDays(DEMO_LICENSE_DAYS), "B"));
}

void createDemoItems(RentalService& service) {
    const Category bicycles("Велосипеды", "", BICYCLE_DEPOSIT_PERCENT);
    const Category cars("Автомобили", "B", CAR_DEPOSIT_PERCENT);
    service.inventory().add(std::make_shared<Bicycle>(1, "Trek FX 3", bicycles, Money::fromUnits(500), 54, false));
    service.inventory().add(std::make_shared<Car>(2, "Kia Rio", cars, Money::fromUnits(3000), "А123ВС77", 5, 42000));
}

void handleDemoData(Context& context) {
    createDemoCustomers(context.service);
    createDemoItems(context.service);
    const Date today = context.service.clock().today();
    const Period validity(today, today.addDays(DEMO_PROMO_DAYS));
    context.service.addPromoCode(PromoCode("WELCOME10", DEMO_DISCOUNT_PERCENT, validity, DEMO_PROMO_LIMIT));
    context.out << "Созданы 2 клиента (у Ивана есть права B), велосипед №1, автомобиль №2 и промокод WELCOME10\n";
}

void handleRegisterCustomer(Context& context) {
    const std::string name = readText(context, "Имя: ");
    const Date birthDate = readDate(context, "Дата рождения (ГГГГ-ММ-ДД): ");
    const std::string phone = readText(context, "Телефон: ");
    const std::string email = readText(context, "Email: ");
    const std::string city = readText(context, "Город: ");
    const std::string street = readText(context, "Улица: ");
    const std::string house = readText(context, "Дом: ");
    const std::string postalCode = readText(context, "Индекс (6 цифр): ");
    const auto customer = context.service.customers().registerCustomer(name, birthDate, ContactInfo(phone, email),
                                                                       Address(city, street, house, postalCode));
    context.out << "Клиент зарегистрирован, номер " << customer->id() << '\n';
}

void handleAttachLicense(Context& context) {
    const auto customer = context.service.customers().find(readInt(context, "Номер клиента: "));
    const std::string number = readText(context, "Номер удостоверения: ");
    const std::string categories = readText(context, "Категории (например B): ");
    const Date issued = readDate(context, "Дата выдачи (ГГГГ-ММ-ДД): ");
    const Date expires = readDate(context, "Действует до (ГГГГ-ММ-ДД): ");
    customer->attachLicense(DriverLicense(number, issued, expires, categories));
    context.out << "Удостоверение прикреплено\n";
}

void handleListCustomers(Context& context) {
    for (const auto& customer : context.service.customers().all()) {
        context.out << customer->id() << ". " << customer->name() << ", " << customer->contact().maskedPhone() << ", "
                    << toString(customer->loyalty().tier()) << (customer->isBlocked() ? ", ЗАБЛОКИРОВАН" : "") << '\n';
    }
}

std::shared_ptr<RentalItem> makeBicycle(Context& context, int id, const std::string& name, const Money& rate) {
    const int frame = readInt(context, "Размер рамы, см: ");
    const bool electric = readYesNo(context, "Электро? (д/н): ");
    const Category category("Велосипеды", "", BICYCLE_DEPOSIT_PERCENT);
    return std::make_shared<Bicycle>(id, name, category, rate, frame, electric);
}

std::shared_ptr<RentalItem> makeCar(Context& context, int id, const std::string& name, const Money& rate) {
    const std::string plate = readText(context, "Гос. номер: ");
    const int seats = readInt(context, "Число мест: ");
    const int mileage = readInt(context, "Пробег, км: ");
    const Category category("Автомобили", "B", CAR_DEPOSIT_PERCENT);
    return std::make_shared<Car>(id, name, category, rate, plate, seats, mileage);
}

std::shared_ptr<RentalItem> makeTool(Context& context, int id, const std::string& name, const Money& rate) {
    const int watts = readInt(context, "Мощность, Вт: ");
    const bool training = readYesNo(context, "Нужен инструктаж? (д/н): ");
    const Category category("Инструмент", "", TOOL_DEPOSIT_PERCENT);
    return std::make_shared<Tool>(id, name, category, rate, watts, training);
}

std::shared_ptr<RentalItem> makeScooter(Context& context, int id, const std::string& name, const Money& rate) {
    const int speed = readInt(context, "Макс. скорость, км/ч: ");
    const Category category("Самокаты", "", SCOOTER_DEPOSIT_PERCENT);
    return std::make_shared<Scooter>(id, name, category, rate, speed);
}

using ItemFactory = std::shared_ptr<RentalItem> (*)(Context&, int, const std::string&, const Money&);

struct ItemType {
    int choice;
    ItemFactory factory;
};

const std::array<ItemType, 4> ITEM_TYPES = {{
    {BICYCLE_CHOICE, makeBicycle},
    {CAR_CHOICE, makeCar},
    {TOOL_CHOICE, makeTool},
    {SCOOTER_CHOICE, makeScooter},
}};

std::shared_ptr<RentalItem> readItem(Context& context, int id, int type) {
    const auto found = std::find_if(ITEM_TYPES.begin(), ITEM_TYPES.end(),
                                    [type](const ItemType& candidate) { return candidate.choice == type; });
    if (found == ITEM_TYPES.end()) {
        throw std::runtime_error(BAD_CHOICE_MESSAGE);
    }
    const std::string name = readText(context, "Название: ");
    const Money rate = readMoney(context, "Тариф за сутки, руб.: ");
    return found->factory(context, id, name, rate);
}

void handleAddItem(Context& context) {
    const int type = readInt(context, "Тип: 1 — велосипед, 2 — автомобиль, 3 — инструмент, 4 — самокат: ");
    const int id = context.service.inventory().nextFreeId();
    context.service.inventory().add(readItem(context, id, type));
    context.out << "Предмет добавлен, номер " << id << '\n';
}

void handleListItems(Context& context) {
    for (const auto& item : context.service.inventory().all()) {
        context.out << item->id() << ". " << item->describe() << " — " << item->dailyRate().toString() << "/сут., "
                    << toString(item->status()) << '\n';
    }
}

void handleQuote(Context& context) {
    const int customerId = readInt(context, "Номер клиента: ");
    const int itemId = readInt(context, "Номер предмета: ");
    const Period period = readPeriod(context);
    const std::string promo = readText(context, "Промокод (можно пусто): ");
    const Money price = context.service.quote(customerId, itemId, period, promo);
    context.out << "Стоимость аренды: " << price.toString() << '\n';
}

void handleBook(Context& context) {
    const int customerId = readInt(context, "Номер клиента: ");
    const int itemId = readInt(context, "Номер предмета: ");
    const Period period = readPeriod(context);
    const auto booking = context.service.bookItem(customerId, itemId, period);
    context.out << "Бронь создана, номер " << booking->id() << '\n';
}

void handleStartRental(Context& context) {
    const int bookingId = readInt(context, "Номер брони: ");
    const std::string promo = readText(context, "Промокод (можно пусто): ");
    const auto method = readPaymentMethod(context);
    const auto contract = context.service.startRental(bookingId, method, promo);
    context.out << "Договор №" << contract->id() << " оформлен, стоимость " << contract->totalPrice().toString()
                << ", залог " << contract->deposit().amount().toString() << '\n';
}

void handleReturn(Context& context) {
    const int contractId = readInt(context, "Номер договора: ");
    ReturnCondition condition;
    condition.wearAdded = readInt(context, "Добавился износ, %: ");
    condition.damaged = readYesNo(context, "Есть повреждения? (д/н): ");
    if (condition.damaged) {
        condition.damageCost = readMoney(context, "Стоимость ущерба, руб.: ");
    }
    condition.notes = readText(context, "Заметки: ");
    const auto report = context.service.returnItem(contractId, condition);
    context.out << report->report().summary() << ", просрочка " << report->lateDays() << " дн., штрафы "
                << report->totalPenalties().toString() << '\n';
}

void handleExtend(Context& context) {
    const int contractId = readInt(context, "Номер договора: ");
    const int days = readInt(context, "На сколько суток продлить: ");
    context.service.extendRental(contractId, days);
    context.out << "Аренда продлена\n";
}

void handleListContracts(Context& context) {
    for (const auto& contract : context.service.contracts().all()) {
        context.out << "№" << contract->id() << " " << contract->customer()->name() << " — " << contract->item()->name()
                    << ", " << contract->period().start().toString() << ".." << contract->period().end().toString()
                    << ", " << toString(contract->status()) << '\n';
    }
}

void handleOverdue(Context& context) {
    const ReportGenerator reports(context.service.contracts(), context.service.ledger(), context.service.inventory());
    const auto lines = reports.overdueReport(context.service.clock().today());
    context.out << (lines.empty() ? "Просроченных договоров нет\n" : "");
    for (const std::string& line : lines) {
        context.out << line << '\n';
    }
}

void handleAdvance(Context& context) {
    context.service.advanceDays(readInt(context, "На сколько суток вперёд: "));
    context.out << "Сегодня: " << context.service.clock().today().toString() << '\n';
}

void handleReview(Context& context) {
    const int customerId = readInt(context, "Номер клиента: ");
    const int itemId = readInt(context, "Номер предмета: ");
    const int rating = readInt(context, "Оценка (1-5): ");
    const std::string text = readText(context, "Текст отзыва: ");
    context.service.leaveReview(customerId, itemId, rating, text);
    context.out << "Спасибо за отзыв\n";
}

void handleReport(Context& context) {
    const ReportGenerator reports(context.service.contracts(), context.service.ledger(), context.service.inventory());
    context.out << reports.summary(readPeriod(context)) << '\n';
}

void handleMaintenance(Context& context) {
    const int itemId = readInt(context, "Номер предмета: ");
    const std::string description = readText(context, "Что нужно сделать: ");
    const Money estimate = readMoney(context, "Оценка стоимости, руб.: ");
    const MaintenanceTask& task = context.service.sendToMaintenance(itemId, description, estimate);
    context.out << "Задача обслуживания №" << task.id() << " создана\n";
}

using Handler = void (*)(Context&);

struct MenuItem {
    int choice;
    const char* title;
    Handler handler;
};

const std::array<MenuItem, 17> MENU_ITEMS = {{
    {1, "Загрузить демо-данные", handleDemoData},
    {2, "Зарегистрировать клиента", handleRegisterCustomer},
    {3, "Прикрепить водительское удостоверение", handleAttachLicense},
    {4, "Список клиентов", handleListCustomers},
    {5, "Добавить предмет в прокат", handleAddItem},
    {6, "Список предметов", handleListItems},
    {7, "Рассчитать стоимость аренды", handleQuote},
    {8, "Забронировать предмет", handleBook},
    {9, "Оформить аренду по брони", handleStartRental},
    {10, "Принять предмет из аренды", handleReturn},
    {11, "Продлить аренду", handleExtend},
    {12, "Список договоров", handleListContracts},
    {13, "Просроченные договоры", handleOverdue},
    {14, "Перевести время вперёд", handleAdvance},
    {15, "Оставить отзыв", handleReview},
    {16, "Отчёт за период", handleReport},
    {17, "Отправить предмет на обслуживание", handleMaintenance},
}};

void printMenu(std::ostream& out) {
    out << MENU_HEADER << '\n';
    for (const MenuItem& item : MENU_ITEMS) {
        out << item.choice << ". " << item.title << '\n';
    }
    out << EXIT_CHOICE << ". Выход\n" << CHOICE_PROMPT;
}

std::optional<int> parseChoice(const std::string& line) {
    int value = 0;
    const char* end = line.data() + line.size();
    const auto result = std::from_chars(line.data(), end, value);
    if (line.empty() || result.ec != std::errc() || result.ptr != end) {
        return std::nullopt;
    }
    return value;
}

const MenuItem* findItem(int choice) {
    const auto found = std::find_if(MENU_ITEMS.begin(), MENU_ITEMS.end(),
                                    [choice](const MenuItem& item) { return item.choice == choice; });
    return found == MENU_ITEMS.end() ? nullptr : &*found;
}

void executeChoice(std::optional<int> choice, Context& context) {
    const MenuItem* item = choice.has_value() ? findItem(*choice) : nullptr;
    if (item == nullptr) {
        context.out << UNKNOWN_CHOICE_MESSAGE << '\n';
        return;
    }
    try {
        item->handler(context);
    } catch (const std::exception& error) {
        context.out << ERROR_PREFIX << error.what() << '\n';
    }
}

}  // namespace

int runMenu(std::istream& in, std::ostream& out, const rental::Date& today) {
    Context context{RentalService(today), in, out};
    std::string line;
    while (true) {
        printMenu(out);
        if (!std::getline(in, line)) {
            break;
        }
        const std::optional<int> choice = parseChoice(line);
        if (choice == EXIT_CHOICE) {
            break;
        }
        executeChoice(choice, context);
    }
    return SUCCESS_CODE;
}

}  // namespace cli
