#ifndef CLI_CLI_H
#define CLI_CLI_H

#include <iosfwd>

namespace cli {

/**
 * @brief Запускает интерактивное консольное меню для работы с BigInt.
 *
 * Потоки передаются снаружи, поэтому меню можно проверять в тестах,
 * подставляя std::istringstream / std::ostringstream.
 *
 * @param in  поток ввода (команды и числа).
 * @param out поток вывода (меню и результаты).
 * @return код завершения программы (0 — успешно).
 */
int runMenu(std::istream& in, std::ostream& out);

}  // namespace cli

#endif  // CLI_CLI_H
