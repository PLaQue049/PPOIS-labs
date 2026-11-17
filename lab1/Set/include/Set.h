#ifndef SETS_SET_H
#define SETS_SET_H

#include <cstddef>
#include <initializer_list>
#include <iosfwd>
#include <string>
#include <vector>

#include "sets/Element.h"

namespace sets {

/**
 * @brief Неориентированное канторовское множество: элементы не повторяются и не упорядочены.
 *
 * Элементом множества может быть атом или другое множество (произвольной вложенности).
 * Порядок хранения (порядок добавления) нигде не влияет на равенство и операции,
 * он лишь делает текстовый вывод предсказуемым.
 *
 * Внимание: копировать множество нужно круглыми скобками `Set copy(original)`.
 * Запись `Set copy{original}` создаст множество, содержащее original как элемент.
 */
class Set {
public:
    /// Создаёт пустое множество.
    Set() = default;

    /// Создаёт множество из списка элементов (повторы отбрасываются).
    Set(std::initializer_list<Element> elements);

    /// Конструктор копирования (глубокая копия, включая вложенные множества).
    Set(const Set& other) = default;
    /// Конструктор перемещения.
    Set(Set&& other) noexcept = default;
    /// Присваивание копированием.
    Set& operator=(const Set& other) = default;
    /// Присваивание перемещением.
    Set& operator=(Set&& other) noexcept = default;
    /// Деструктор.
    ~Set() = default;

    /**
     * @brief Строит множество из строки вида `{a, b, c, {a, b}, {}, {a, {c}}}`.
     *
     * Пробелы между элементами игнорируются, повторяющиеся элементы сливаются.
     * @throws std::invalid_argument при ошибке формата или слишком глубокой вложенности.
     */
    static Set parse(const std::string& text);

    /// Проверяет, что множество пусто.
    bool isEmpty() const;

    /// Возвращает мощность множества (число элементов верхнего уровня).
    std::size_t cardinality() const;

    /**
     * @brief Добавляет элемент.
     * @return true, если элемент добавлен; false, если он уже был в множестве.
     */
    bool add(const Element& element);

    /**
     * @brief Удаляет элемент.
     * @return true, если элемент был найден и удалён.
     */
    bool remove(const Element& element);

    /// Проверяет принадлежность элемента множеству.
    bool contains(const Element& element) const;

    /// Проверка принадлежности через `set[element]`, то же, что contains().
    bool operator[](const Element& element) const;

    /// Объединение: добавляет все элементы other.
    Set& operator+=(const Set& other);
    /// Пересечение: оставляет только элементы, входящие и в other.
    Set& operator*=(const Set& other);
    /// Разность: убирает элементы, входящие в other.
    Set& operator-=(const Set& other);

    /**
     * @brief Булеан — множество всех подмножеств.
     * @throws std::length_error если мощность множества больше допустимой (2^n растёт слишком быстро).
     */
    Set powerSet() const;

    /// Текстовая запись вида `{a, b, {c}}`.
    std::string toString() const;

    /// Итератор на первый элемент (только чтение).
    std::vector<Element>::const_iterator begin() const;
    /// Итератор за последним элементом (только чтение).
    std::vector<Element>::const_iterator end() const;

private:
    std::vector<Element> selectBy(const Set& other, bool wantContained) const;
    Set subsetByMask(std::size_t mask) const;

    std::vector<Element> elements_;
};

/// @name Бинарные операции над множествами
/// @{
inline Set operator+(Set lhs, const Set& rhs) { return lhs += rhs; }
inline Set operator*(Set lhs, const Set& rhs) { return lhs *= rhs; }
inline Set operator-(Set lhs, const Set& rhs) { return lhs -= rhs; }
/// @}

/// Равенство множеств: одинаковый состав, порядок не важен.
bool operator==(const Set& lhs, const Set& rhs);
/// Неравенство множеств.
bool operator!=(const Set& lhs, const Set& rhs);

/// Записывает множество в поток.
std::ostream& operator<<(std::ostream& out, const Set& set);

/// Читает множество из потока (текст в фигурных скобках, может содержать пробелы); при ошибке ставит failbit.
std::istream& operator>>(std::istream& in, Set& set);

}  // namespace sets

#endif  // SETS_SET_H
