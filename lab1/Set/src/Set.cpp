#include "sets/Set.h"

#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>
#include <stdexcept>

#include "sets/Parser.h"
#include "sets/Syntax.h"

namespace sets {
namespace {

constexpr std::size_t MAX_POWER_SET_CARDINALITY = 16;
constexpr const char* ELEMENT_SEPARATOR_TEXT = ", ";
constexpr const char* POWER_SET_TOO_LARGE_MESSAGE = "Булеан слишком велик: допустимо не более 16 элементов";

/// Читает из потока текст одного множества, пока не закроется первая фигурная скобка.
bool readBracedText(std::istream& in, std::string& text) {
    char symbol = 0;
    if (!(in >> symbol) || symbol != syntax::OPEN_BRACE) {
        return false;
    }
    int depth = 0;
    do {
        text += symbol;
        depth += symbol == syntax::OPEN_BRACE ? 1 : 0;
        depth -= symbol == syntax::CLOSE_BRACE ? 1 : 0;
        if (depth == 0) {
            return true;
        }
    } while (in.get(symbol));
    return false;
}

}  // namespace

Set::Set(std::initializer_list<Element> elements) {
    for (const Element& element : elements) {
        add(element);
    }
}

Set Set::parse(const std::string& text) {
    return detail::parseSetText(text);
}

bool Set::isEmpty() const {
    return elements_.empty();
}

std::size_t Set::cardinality() const {
    return elements_.size();
}

bool Set::contains(const Element& element) const {
    return std::find(elements_.begin(), elements_.end(), element) != elements_.end();
}

bool Set::operator[](const Element& element) const {
    return contains(element);
}

bool Set::add(const Element& element) {
    if (contains(element)) {
        return false;
    }
    elements_.push_back(element);
    return true;
}

bool Set::remove(const Element& element) {
    const auto found = std::find(elements_.begin(), elements_.end(), element);
    if (found == elements_.end()) {
        return false;
    }
    elements_.erase(found);
    return true;
}

std::vector<Element> Set::selectBy(const Set& other, bool wantContained) const {
    std::vector<Element> selected;
    const auto isWanted = [&other, wantContained](const Element& element) {
        return other.contains(element) == wantContained;
    };
    std::copy_if(elements_.begin(), elements_.end(), std::back_inserter(selected), isWanted);
    return selected;
}

Set& Set::operator+=(const Set& other) {
    for (const Element& element : other.elements_) {
        add(element);
    }
    return *this;
}

Set& Set::operator*=(const Set& other) {
    elements_ = selectBy(other, true);
    return *this;
}

Set& Set::operator-=(const Set& other) {
    elements_ = selectBy(other, false);
    return *this;
}

Set Set::subsetByMask(std::size_t mask) const {
    Set subset;
    for (std::size_t index = 0; index < elements_.size(); ++index) {
        if (((mask >> index) & 1U) != 0) {
            subset.elements_.push_back(elements_[index]);
        }
    }
    return subset;
}

Set Set::powerSet() const {
    if (elements_.size() > MAX_POWER_SET_CARDINALITY) {
        throw std::length_error(POWER_SET_TOO_LARGE_MESSAGE);
    }
    Set result;
    const std::size_t subsetCount = std::size_t{1} << elements_.size();
    for (std::size_t mask = 0; mask < subsetCount; ++mask) {
        result.elements_.push_back(Element(subsetByMask(mask)));
    }
    return result;
}

std::string Set::toString() const {
    std::string text(1, syntax::OPEN_BRACE);
    for (std::size_t index = 0; index < elements_.size(); ++index) {
        if (index > 0) {
            text += ELEMENT_SEPARATOR_TEXT;
        }
        text += elements_[index].toString();
    }
    text += syntax::CLOSE_BRACE;
    return text;
}

std::vector<Element>::const_iterator Set::begin() const {
    return elements_.begin();
}

std::vector<Element>::const_iterator Set::end() const {
    return elements_.end();
}

bool operator==(const Set& lhs, const Set& rhs) {
    if (lhs.cardinality() != rhs.cardinality()) {
        return false;
    }
    return std::all_of(lhs.begin(), lhs.end(), [&rhs](const Element& element) { return rhs.contains(element); });
}

bool operator!=(const Set& lhs, const Set& rhs) {
    return !(lhs == rhs);
}

std::ostream& operator<<(std::ostream& out, const Set& set) {
    return out << set.toString();
}

std::istream& operator>>(std::istream& in, Set& set) {
    std::string text;
    if (!readBracedText(in, text)) {
        in.setstate(std::ios::failbit);
        return in;
    }
    try {
        set = Set::parse(text);
    } catch (const std::invalid_argument&) {
        in.setstate(std::ios::failbit);
    }
    return in;
}

}  // namespace sets
