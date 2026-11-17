#ifndef SETS_SYNTAX_H
#define SETS_SYNTAX_H

#include <cctype>

namespace sets::syntax {

constexpr char OPEN_BRACE = '{';
constexpr char CLOSE_BRACE = '}';
constexpr char SEPARATOR = ',';

/// Атом — строка из символов, которые не являются пробелами и служебными знаками `{`, `}`, `,`.
inline bool isAtomCharacter(char symbol) {
    const bool isSpace = std::isspace(static_cast<unsigned char>(symbol)) != 0;
    return !isSpace && symbol != OPEN_BRACE && symbol != CLOSE_BRACE && symbol != SEPARATOR;
}

}  // namespace sets::syntax

#endif  // SETS_SYNTAX_H
