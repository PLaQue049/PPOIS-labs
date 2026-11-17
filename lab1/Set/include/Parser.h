#ifndef SETS_PARSER_H
#define SETS_PARSER_H

#include <string>

#include "sets/Set.h"

namespace sets::detail {

/// Разбирает строку `{...}` в множество. @throws std::invalid_argument при ошибке.
Set parseSetText(const std::string& text);

/// Разбирает строку с атомом или множеством в элемент. @throws std::invalid_argument при ошибке.
Element parseElementText(const std::string& text);

}  // namespace sets::detail

#endif  // SETS_PARSER_H
