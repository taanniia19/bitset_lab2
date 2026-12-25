#ifndef BITSET_H
#define BITSET_H

#include <cstddef>   // size_t
#include <cstdint>   // uint64_t
#include <optional>  // std::optional (Лекция 4: честное "число или ничего")

class Bitset {
public:
    // Вложенный класс-посредник для записи: set[i] = true;
    class BitProxy {
    public:
        BitProxy(Bitset& set, size_t index);

        // Запись бита: set[i] = true или set[i] = false
        BitProxy& operator=(bool value);
        // Поддержка присваивания одного элемента другому: set[i] = set[j]
        BitProxy& operator=(const BitProxy& other);

        // Чтение бита: if (set[i]) или bool x = set[i]
        operator bool() const;

    private:
        Bitset& set_;   // Ссылка на само множество
        size_t index_;  // Номер бита
    };

    // Конструктор (приводит объект в корректное состояние — инвариант)
    explicit Bitset(size_t range_size);

    // Правило трёх (Лекция 3: управление сырой памятью)
    ~Bitset();                                  // 1. Деструктор
    Bitset(const Bitset& other);                // 2. Копирующий конструктор
    Bitset& operator=(const Bitset& other);     // 3. Оператор присваивания

    // Операторы индексирования (константный и неконстантный)
    bool operator[](size_t index) const;        // Чтение: возвращает значение
    BitProxy operator[](size_t index);          // Запись/чтение: возвращает посредника

    // Составные побитовые операторы (меняют текущий объект)
    Bitset& operator|=(const Bitset& other);    // Объединение
    Bitset& operator&=(const Bitset& other);    // Пересечение
    Bitset& operator^=(const Bitset& other);    // Исключающее ИЛИ (симметрическая разность)

    // Оператор дополнения (возвращает новое множество)
    Bitset operator~() const;

    // Константные методы информации (не меняют объект)
    size_t size() const;        // Размер диапазона
    size_t count() const;       // Количество установленных битов
    bool empty() const;         // Проверка на пустоту
    bool full() const;          // Проверка на полноту (все биты = 1)

    // Поиск установленных битов (пропускает нулевые слова целиком)
    std::optional<size_t> find_first() const;
    std::optional<size_t> find_next(size_t pos) const;

private:
    uint64_t* words_;       // Сырой динамический массив слов в куче
    size_t range_size_;     // Размер диапазона (числа от 0 до range_size_ - 1)
    size_t word_count_;     // Количество 64-битных слов
    uint64_t tail_mask_;    // Маска для обнуления лишних хвостовых бит

    // Внутренние вспомогательные методы (скрыты в private)
    bool get_bit(size_t index) const;
    void set_bit(size_t index, bool value);
    void check_range(size_t index) const;
    void check_same_size(const Bitset& other) const;
};

// Обычные побитовые операторы (выражены через |=, &=, ^=)
Bitset operator|(Bitset lhs, const Bitset& rhs);
Bitset operator&(Bitset lhs, const Bitset& rhs);
Bitset operator^(Bitset lhs, const Bitset& rhs);

#endif // BITSET_H
