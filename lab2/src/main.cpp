#include <ctime>
#include <iostream>

#include "Cli.h"
#include "Dates.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

constexpr int TM_YEAR_OFFSET = 1900;
constexpr int TM_MONTH_OFFSET = 1;

rental::Date currentDate() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    return rental::Date(local->tm_year + TM_YEAR_OFFSET, local->tm_mon + TM_MONTH_OFFSET, local->tm_mday);
}

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    return cli::runMenu(std::cin, std::cout, currentDate());
}
