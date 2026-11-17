#ifndef CLI_CLI_H
#define CLI_CLI_H

#include <iosfwd>

namespace cli {

/**
 * @brief Запускает интерактивное консольное меню для работы с множествами A и B.
 *
 * Меню построчное: каждая команда и каждое значение вводятся отдельной строкой.
 * Потоки передаются снаружи, поэтому меню можно проверять в тестах.
 *
 * @param in  поток ввода.
 * @param out поток вывода.
 * @return код завершения программы (0 — успешно).
 */
int runMenu(std::istream& in, std::ostream& out);

}  // namespace cli

#endif  // CLI_CLI_H
