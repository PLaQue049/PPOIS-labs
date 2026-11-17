#include "cli/Cli.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <exception>
#include <istream>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>

#include "sets/Set.h"

namespace cli {
namespace {

using sets::Element;
using sets::Set;

constexpr int EXIT_CHOICE = 0;
constexpr int SUCCESS_CODE = 0;

constexpr const char* MENU_HEADER = "\n=== Канторовские множества ===";
constexpr const char* CHOICE_PROMPT = "Выберите пункт: ";
constexpr const char* SET_PROMPT_HINT = "Введите множество, например {a, b, {c}}: ";
constexpr const char* ELEMENT_PROMPT_HINT = "Введите элемент (атом a или множество {a, b}): ";
constexpr const char* UNKNOWN_CHOICE_MESSAGE = "Нет такого пункта меню";
constexpr const char* ERROR_PREFIX = "Ошибка: ";
constexpr const char* INPUT_ENDED_MESSAGE = "Ввод завершён";
constexpr const char* YES = "да";
constexpr const char* NO = "нет";

/// Рабочее состояние сессии: два множества, над которыми выполняются операции.
struct Session {
    Set first;
    Set second;
};

std::string readLine(std::istream& in, std::ostream& out, const char* prompt) {
    out << prompt;
    std::string line;
    if (!std::getline(in, line)) {
        throw std::runtime_error(INPUT_ENDED_MESSAGE);
    }
    return line;
}

const char* yesNo(bool condition) {
    return condition ? YES : NO;
}

// Все обработчики меню имеют единую сигнатуру (она нужна для таблицы MENU_ITEMS),
// поэтому часть из них принимает Session по неконстантной ссылке, не изменяя её.
// cppcheck-suppress-begin constParameterReference
void handleSetFirst(Session& session, std::istream& in, std::ostream& out) {
    session.first = Set::parse(readLine(in, out, SET_PROMPT_HINT));
    out << "A = " << session.first << '\n';
}

void handleSetSecond(Session& session, std::istream& in, std::ostream& out) {
    session.second = Set::parse(readLine(in, out, SET_PROMPT_HINT));
    out << "B = " << session.second << '\n';
}

void handleShow(Session& session, std::istream&, std::ostream& out) {
    out << "A = " << session.first << '\n';
    out << "B = " << session.second << '\n';
}

void handleAdd(Session& session, std::istream& in, std::ostream& out) {
    const Element element = Element::parse(readLine(in, out, ELEMENT_PROMPT_HINT));
    const bool added = session.first.add(element);
    out << (added ? "Элемент добавлен в A" : "Такой элемент уже есть в A") << '\n';
}

void handleRemove(Session& session, std::istream& in, std::ostream& out) {
    const Element element = Element::parse(readLine(in, out, ELEMENT_PROMPT_HINT));
    const bool removed = session.first.remove(element);
    out << (removed ? "Элемент удалён из A" : "В A нет такого элемента") << '\n';
}

void handleContains(Session& session, std::istream& in, std::ostream& out) {
    const Element element = Element::parse(readLine(in, out, ELEMENT_PROMPT_HINT));
    out << element << " принадлежит A: " << yesNo(session.first[element]) << '\n';
}

void handleCardinality(Session& session, std::istream&, std::ostream& out) {
    out << "Мощность A: " << session.first.cardinality() << '\n';
    out << "A пусто: " << yesNo(session.first.isEmpty()) << '\n';
}

void handleUnion(Session& session, std::istream&, std::ostream& out) {
    out << "A + B = " << session.first + session.second << '\n';
}

void handleIntersection(Session& session, std::istream&, std::ostream& out) {
    out << "A * B = " << session.first * session.second << '\n';
}

void handleDifference(Session& session, std::istream&, std::ostream& out) {
    out << "A - B = " << session.first - session.second << '\n';
}

void handlePowerSet(Session& session, std::istream&, std::ostream& out) {
    const Set powerSet = session.first.powerSet();
    out << "Булеан A (" << powerSet.cardinality() << " подмножеств): " << powerSet << '\n';
}

void handleEquality(Session& session, std::istream&, std::ostream& out) {
    out << "A == B: " << yesNo(session.first == session.second) << '\n';
}

// cppcheck-suppress-end constParameterReference

using Handler = void (*)(Session&, std::istream&, std::ostream&);

struct MenuItem {
    int choice;
    const char* title;
    Handler handler;
};

const std::array<MenuItem, 12> MENU_ITEMS = {{
    {1, "Задать множество A", handleSetFirst},
    {2, "Задать множество B", handleSetSecond},
    {3, "Показать A и B", handleShow},
    {4, "Добавить элемент в A", handleAdd},
    {5, "Удалить элемент из A", handleRemove},
    {6, "Проверить принадлежность элемента множеству A", handleContains},
    {7, "Мощность и проверка на пустоту A", handleCardinality},
    {8, "Объединение A + B", handleUnion},
    {9, "Пересечение A * B", handleIntersection},
    {10, "Разность A - B", handleDifference},
    {11, "Булеан множества A", handlePowerSet},
    {12, "Сравнить A и B на равенство", handleEquality},
}};

void printMenu(std::ostream& out) {
    out << MENU_HEADER << '\n';
    for (const MenuItem& item : MENU_ITEMS) {
        out << item.choice << ". " << item.title << '\n';
    }
    out << EXIT_CHOICE << ". Выход\n" << CHOICE_PROMPT;
}

std::optional<int> parseChoice(const std::string& line) {
    const auto isNotSpace = [](char symbol) { return std::isspace(static_cast<unsigned char>(symbol)) == 0; };
    const auto first = std::find_if(line.begin(), line.end(), isNotSpace);
    const auto last = std::find_if(line.rbegin(), line.rend(), isNotSpace).base();
    if (first >= last) {
        return std::nullopt;
    }
    int value = 0;
    const auto [stop, error] = std::from_chars(&*first, &*first + (last - first), value);
    if (error != std::errc() || stop != &*first + (last - first)) {
        return std::nullopt;
    }
    return value;
}

const MenuItem* findItem(int choice) {
    const auto found = std::find_if(MENU_ITEMS.begin(), MENU_ITEMS.end(),
                                    [choice](const MenuItem& item) { return item.choice == choice; });
    return found == MENU_ITEMS.end() ? nullptr : &*found;
}

void executeChoice(std::optional<int> choice, Session& session, std::istream& in, std::ostream& out) {
    const MenuItem* item = choice.has_value() ? findItem(*choice) : nullptr;
    if (item == nullptr) {
        out << UNKNOWN_CHOICE_MESSAGE << '\n';
        return;
    }
    try {
        item->handler(session, in, out);
    } catch (const std::exception& error) {
        out << ERROR_PREFIX << error.what() << '\n';
    }
}

}  // namespace

int runMenu(std::istream& in, std::ostream& out) {
    Session session;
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
        executeChoice(choice, session, in, out);
    }
    return SUCCESS_CODE;
}

}  // namespace cli
