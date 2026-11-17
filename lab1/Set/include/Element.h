#ifndef SETS_ELEMENT_H
#define SETS_ELEMENT_H

#include <iosfwd>
#include <memory>
#include <string>

namespace sets {

class Set;

/**
 * @brief Элемент множества: либо атом (строка), либо вложенное множество.
 *
 * Класс владеет вложенным множеством через std::unique_ptr, поэтому конструктор
 * копирования и присваивание копированием реализованы явно и делают
 * глубокую копию (правило пяти).
 */
class Element {
public:
    /**
     * @brief Создаёт атом.
     * @throws std::invalid_argument если строка пуста или содержит пробелы, `{`, `}`, `,`.
     */
    // cppcheck-suppress noExplicitConstructor
    Element(const char* atom);

    /// @copydoc Element(const char*)
    // cppcheck-suppress noExplicitConstructor
    Element(const std::string& atom);

    /// Создаёт элемент-множество (множество переносится внутрь элемента).
    // cppcheck-suppress noExplicitConstructor
    Element(Set set);

    /// Конструктор копирования (глубокая копия вложенного множества).
    Element(const Element& other);
    /// Конструктор перемещения.
    Element(Element&& other) noexcept;
    /// Присваивание копированием.
    Element& operator=(const Element& other);
    /// Присваивание перемещением.
    Element& operator=(Element&& other) noexcept;
    /// Деструктор.
    ~Element();

    /**
     * @brief Разбирает элемент из строки: атом `a` или множество `{a, {b}}`.
     * @throws std::invalid_argument при ошибке разбора.
     */
    static Element parse(const std::string& text);

    /// Проверяет, что элемент является множеством.
    bool isSet() const;

    /**
     * @brief Возвращает атом.
     * @throws std::logic_error если элемент является множеством.
     */
    const std::string& atom() const;

    /**
     * @brief Возвращает вложенное множество.
     * @throws std::logic_error если элемент является атомом.
     */
    const Set& asSet() const;

    /// Текстовая запись элемента.
    std::string toString() const;

private:
    std::string atom_;
    std::unique_ptr<Set> set_;
};

/// Равенство элементов: атомы — по строке, множества — по составу (без учёта порядка).
bool operator==(const Element& lhs, const Element& rhs);
/// Неравенство элементов.
bool operator!=(const Element& lhs, const Element& rhs);
/// Запись элемента в поток.
std::ostream& operator<<(std::ostream& out, const Element& element);

}  // namespace sets

#endif  // SETS_ELEMENT_H
