#include "Cli.h"

#include <algorithm>
#include <array>
#include <exception>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>

#include "BigInt.h"

namespace cli {
namespace {

using bigint::BigInt;

constexpr int EXIT_CHOICE = 0;
constexpr int SUCCESS_CODE = 0;
constexpr long long MAX_FACTORIAL_ARGUMENT = 3000;

constexpr const char* MENU_HEADER = "\n=== Длинное целое со знаком ===";
constexpr const char* CHOICE_PROMPT = "Выберите пункт: ";
constexpr const char* UNKNOWN_CHOICE_MESSAGE = "Нет такого пункта меню";
constexpr const char* ERROR_PREFIX = "Ошибка: ";
constexpr const char* NUMBER_READ_MESSAGE = "Не удалось прочитать число";
constexpr const char* FACTORIAL_RANGE_MESSAGE = "Аргумент факториала должен быть от 0 до 3000";
constexpr const char* YES = "да";
constexpr const char* NO = "нет";

struct Operands {
    BigInt left;
    BigInt right;
};

BigInt readBigInt(std::istream& in, std::ostream& out, const char* prompt) {
    out << prompt;
    BigInt value;
    if (!(in >> value)) {
        throw std::runtime_error(NUMBER_READ_MESSAGE);
    }
    return value;
}

long long readLongLong(std::istream& in, std::ostream& out, const char* prompt) {
    out << prompt;
    long long value = 0;
    if (!(in >> value)) {
        throw std::runtime_error(NUMBER_READ_MESSAGE);
    }
    return value;
}

Operands readOperands(std::istream& in, std::ostream& out) {
    Operands operands;
    operands.left = readBigInt(in, out, "Первое число: ");
    operands.right = readBigInt(in, out, "Второе число: ");
    return operands;
}

const char* yesNo(bool condition) {
    return condition ? YES : NO;
}

void handleAdd(std::istream& in, std::ostream& out) {
    const Operands operands = readOperands(in, out);
    out << operands.left << " + " << operands.right << " = " << operands.left + operands.right << '\n';
}

void handleSubtract(std::istream& in, std::ostream& out) {
    const Operands operands = readOperands(in, out);
    out << operands.left << " - " << operands.right << " = " << operands.left - operands.right << '\n';
}

void handleMultiply(std::istream& in, std::ostream& out) {
    const Operands operands = readOperands(in, out);
    out << operands.left << " * " << operands.right << " = " << operands.left * operands.right << '\n';
}

void handleDivide(std::istream& in, std::ostream& out) {
    const Operands operands = readOperands(in, out);
    const auto quotientAndRemainder = operands.left.divMod(operands.right);
    out << "Частное: " << quotientAndRemainder.first << '\n';
    out << "Остаток: " << quotientAndRemainder.second << '\n';
}

void handleCompare(std::istream& in, std::ostream& out) {
    const Operands operands = readOperands(in, out);
    out << "a == b: " << yesNo(operands.left == operands.right) << '\n';
    out << "a != b: " << yesNo(operands.left != operands.right) << '\n';
    out << "a <  b: " << yesNo(operands.left < operands.right) << '\n';
    out << "a <= b: " << yesNo(operands.left <= operands.right) << '\n';
    out << "a >  b: " << yesNo(operands.left > operands.right) << '\n';
    out << "a >= b: " << yesNo(operands.left >= operands.right) << '\n';
}

void handleIncrementDecrement(std::istream& in, std::ostream& out) {
    const BigInt original = readBigInt(in, out, "Число: ");
    BigInt value = original;

    out << "++x = " << ++value << '\n';
    value = original;

    const BigInt previousInc = value++;
    out << "x++ = " << previousInc << ", после: " << value << '\n';

    value = original;
    out << "--x = " << --value << '\n';
    value = original;

    const BigInt previousDec = value--;
    out << "x-- = " << previousDec << ", после: " << value << '\n';
}

void handleConvert(std::istream& in, std::ostream& out) {
    const BigInt value = readBigInt(in, out, "Число: ");
    const auto converted = static_cast<long long>(value);
    out << "Значение типа long long: " << converted << '\n';
}

void handleMixedOperations(std::istream& in, std::ostream& out) {
    const BigInt value = readBigInt(in, out, "Длинное число: ");
    const long long number = readLongLong(in, out, "Обычное целое: ");
    out << value << " + " << number << " = " << value + number << '\n';
    out << value << " - " << number << " = " << value - number << '\n';
    out << value << " * " << number << " = " << value * number << '\n';
    out << value << " / " << number << " = " << value / number << '\n';
    out << value << " > " << number << ": " << yesNo(value > number) << '\n';
}

void handleFactorial(std::istream& in, std::ostream& out) {
    const long long argument = readLongLong(in, out, "n = ");
    if (argument < 0 || argument > MAX_FACTORIAL_ARGUMENT) {
        throw std::out_of_range(FACTORIAL_RANGE_MESSAGE);
    }
    BigInt factorial(1);
    for (long long factor = 2; factor <= argument; ++factor) {
        factorial *= factor;
    }
    out << argument << "! = " << factorial << '\n';
}

using Handler = void (*)(std::istream&, std::ostream&);

struct MenuItem {
    int choice;
    const char* title;
    Handler handler;
};

const std::array<MenuItem, 9> MENU_ITEMS = {{
    {1, "Сложение", handleAdd},
    {2, "Вычитание", handleSubtract},
    {3, "Умножение", handleMultiply},
    {4, "Деление с остатком", handleDivide},
    {5, "Сравнение двух чисел", handleCompare},
    {6, "Инкремент и декремент", handleIncrementDecrement},
    {7, "Приведение к long long", handleConvert},
    {8, "Операции с обычным целым", handleMixedOperations},
    {9, "Факториал (демонстрация больших чисел)", handleFactorial},
}};

void printMenu(std::ostream& out) {
    out << MENU_HEADER << '\n';
    for (const MenuItem& item : MENU_ITEMS) {
        out << item.choice << ". " << item.title << '\n';
    }
    out << EXIT_CHOICE << ". Выход\n" << CHOICE_PROMPT;
}

const MenuItem* findItem(int choice) {
    const auto found = std::find_if(MENU_ITEMS.begin(), MENU_ITEMS.end(),
                                    [choice](const MenuItem& item) { return item.choice == choice; });
    return found == MENU_ITEMS.end() ? nullptr : &*found;
}

void discardLine(std::istream& in) {
    in.clear();
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void executeChoice(int choice, std::istream& in, std::ostream& out) {
    const MenuItem* item = findItem(choice);
    if (item == nullptr) {
        out << UNKNOWN_CHOICE_MESSAGE << '\n';
        return;
    }
    try {
        item->handler(in, out);
    } catch (const std::exception& error) {
        out << ERROR_PREFIX << error.what() << '\n';
        discardLine(in);
    }
}

}  // namespace

int runMenu(std::istream& in, std::ostream& out) {
    int choice = 0;
    while (true) {
        printMenu(out);
        if (!(in >> choice)) {
            if (in.eof()) {
                break;
            }
            discardLine(in);
            out << UNKNOWN_CHOICE_MESSAGE << '\n';
            continue;
        }
        if (choice == EXIT_CHOICE) {
            break;
        }
        executeChoice(choice, in, out);
    }
    return SUCCESS_CODE;
}

}  // namespace cli
