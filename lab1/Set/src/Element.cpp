#include "sets/Element.h"

#include <algorithm>
#include <ostream>
#include <stdexcept>

#include "sets/Parser.h"
#include "sets/Set.h"
#include "sets/Syntax.h"

namespace sets {
namespace {

constexpr const char* INVALID_ATOM_MESSAGE = "Недопустимый атом: нужна непустая строка без пробелов и символов { } ,";
constexpr const char* NOT_A_SET_MESSAGE = "Элемент является атомом, а не множеством";
constexpr const char* NOT_AN_ATOM_MESSAGE = "Элемент является множеством, а не атомом";

std::string validatedAtom(const std::string& atom) {
    const bool isValid = !atom.empty() && std::all_of(atom.begin(), atom.end(), syntax::isAtomCharacter);
    if (!isValid) {
        throw std::invalid_argument(INVALID_ATOM_MESSAGE);
    }
    return atom;
}

}  // namespace

Element::Element(const char* atom) : atom_(validatedAtom(atom)) {}

Element::Element(const std::string& atom) : atom_(validatedAtom(atom)) {}

Element::Element(Set set) : set_(std::make_unique<Set>(std::move(set))) {}

Element::Element(const Element& other)
    : atom_(other.atom_), set_(other.set_ ? std::make_unique<Set>(*other.set_) : nullptr) {}

Element::Element(Element&& other) noexcept = default;

Element& Element::operator=(const Element& other) {
    if (this != &other) {
        Element copy(other);
        atom_.swap(copy.atom_);
        set_.swap(copy.set_);
    }
    return *this;
}

Element& Element::operator=(Element&& other) noexcept = default;

Element::~Element() = default;

Element Element::parse(const std::string& text) {
    return detail::parseElementText(text);
}

bool Element::isSet() const {
    return set_ != nullptr;
}

const std::string& Element::atom() const {
    if (isSet()) {
        throw std::logic_error(NOT_AN_ATOM_MESSAGE);
    }
    return atom_;
}

const Set& Element::asSet() const {
    if (!isSet()) {
        throw std::logic_error(NOT_A_SET_MESSAGE);
    }
    return *set_;
}

std::string Element::toString() const {
    return isSet() ? set_->toString() : atom_;
}

bool operator==(const Element& lhs, const Element& rhs) {
    if (lhs.isSet() != rhs.isSet()) {
        return false;
    }
    return lhs.isSet() ? lhs.asSet() == rhs.asSet() : lhs.atom() == rhs.atom();
}

bool operator!=(const Element& lhs, const Element& rhs) {
    return !(lhs == rhs);
}

std::ostream& operator<<(std::ostream& out, const Element& element) {
    return out << element.toString();
}

}  // namespace sets
