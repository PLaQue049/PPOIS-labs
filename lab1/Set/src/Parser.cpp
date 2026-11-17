#include "sets/Parser.h"

#include <stdexcept>

#include "sets/Syntax.h"

namespace sets::detail {
namespace {

constexpr std::size_t MAX_NESTING_DEPTH = 256;

constexpr const char* TOO_DEEP_MESSAGE = "Слишком глубокая вложенность множеств";
constexpr const char* EXPECTED_ELEMENT_MESSAGE = "Ожидался элемент (атом или множество)";
constexpr const char* TRAILING_TEXT_MESSAGE = "Лишние символы после конца записи";
constexpr const char* POSITION_LABEL = " (позиция ";

/// Рекурсивный разбор по грамматике:
///   set     := '{' [ element { ',' element } ] '}'
///   element := set | atom
class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    Set parseWholeSet() {
        Set result = parseSet(0);
        expectEnd();
        return result;
    }

    Element parseWholeElement() {
        Element result = parseElement(0);
        expectEnd();
        return result;
    }

private:
    [[noreturn]] void fail(const std::string& reason) const {
        throw std::invalid_argument(reason + POSITION_LABEL + std::to_string(position_) + ")");
    }

    void skipWhitespace() {
        while (position_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[position_])) != 0) {
            ++position_;
        }
    }

    bool peekIs(char symbol) const {
        return position_ < text_.size() && text_[position_] == symbol;
    }

    bool consumeIf(char symbol) {
        skipWhitespace();
        if (!peekIs(symbol)) {
            return false;
        }
        ++position_;
        return true;
    }

    void expect(char symbol) {
        if (!consumeIf(symbol)) {
            fail(std::string("Ожидался символ '") + symbol + "'");
        }
    }

    void expectEnd() {
        skipWhitespace();
        if (position_ != text_.size()) {
            fail(TRAILING_TEXT_MESSAGE);
        }
    }

    std::string parseAtom() {
        const std::size_t start = position_;
        while (position_ < text_.size() && syntax::isAtomCharacter(text_[position_])) {
            ++position_;
        }
        if (position_ == start) {
            fail(EXPECTED_ELEMENT_MESSAGE);
        }
        return text_.substr(start, position_ - start);
    }

    Element parseElement(std::size_t depth) {
        skipWhitespace();
        if (peekIs(syntax::OPEN_BRACE)) {
            return Element(parseSet(depth + 1));
        }
        return Element(parseAtom());
    }

    void parseElementList(Set& target, std::size_t depth) {
        do {
            target.add(parseElement(depth));
        } while (consumeIf(syntax::SEPARATOR));
    }

    Set parseSet(std::size_t depth) {
        if (depth > MAX_NESTING_DEPTH) {
            fail(TOO_DEEP_MESSAGE);
        }
        expect(syntax::OPEN_BRACE);
        Set result;
        if (!consumeIf(syntax::CLOSE_BRACE)) {
            parseElementList(result, depth);
            expect(syntax::CLOSE_BRACE);
        }
        return result;
    }

    const std::string& text_;
    std::size_t position_ = 0;
};

}  // namespace

Set parseSetText(const std::string& text) {
    Parser parser(text);
    return parser.parseWholeSet();
}

Element parseElementText(const std::string& text) {
    Parser parser(text);
    return parser.parseWholeElement();
}

}  // namespace sets::detail
