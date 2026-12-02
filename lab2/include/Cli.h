#ifndef CLI_CLI_H
#define CLI_CLI_H

#include <iosfwd>

#include "Dates.h"

namespace cli {

/**
 * @brief Запускает интерактивное консольное меню проката.
 *
 * Меню построчное: каждая команда и каждое значение вводятся отдельной строкой.
 * Потоки передаются снаружи, поэтому меню можно проверять в тестах.
 *
 * @param in    поток ввода.
 * @param out   поток вывода.
 * @param today начальная дата часов проката.
 * @return код завершения программы (0 — успешно).
 */
int runMenu(std::istream& in, std::ostream& out, const rental::Date& today);

}  // namespace cli

#endif  // CLI_CLI_H
