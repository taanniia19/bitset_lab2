#include "Bitset.h"
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

// Печать множества с использованием быстрого обхода find_first / find_next
void print_bitset(const char* name, const Bitset& s) {
    std::cout << name << " (элементов: " << s.count() << "): { ";
    for (auto pos = s.find_first(); pos.has_value(); pos = s.find_next(*pos)) {
        std::cout << *pos << " ";
    }
    std::cout << "}\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001); // Чтобы в Windows корректно выводился русский текст
#endif

    // Размер 70 не кратен 64 (2 слова, 6 рабочих бит во втором слове)
    Bitset a(70);
    Bitset b(70);

    // 1. Пустое множество
    std::cout << "1. Пустое множество A: empty=" << std::boolalpha << a.empty()
              << ", count=" << a.count() << "\n";

    // 2. Присваивание через оператор индексирования (работает BitProxy) и границы
    a[0] = true;
    a[15] = true;
    a[69] = true; // Последний допустимый индекс
    print_bitset("2. A после a[0]=true, a[15]=true, a[69]=true", a);

    // Проверка константного оператора[]
    const Bitset& const_ref = a;
    std::cout << "   Чтение через const Bitset: const_ref[15] = " << const_ref[15]
              << ", const_ref[10] = " << const_ref[10] << "\n";

    // 3. Единственный элемент и повторное удаление
    Bitset single(10);
    single[4] = true;
    print_bitset("3. Единственный элемент", single);
    single[4] = false;
    single[4] = false; // Повторное снятие бита
    print_bitset("   После повторного удаления", single);

    // 4. Независимость копий (Правило трёх)
    Bitset copy_a = a; // Вызов копирующего конструктора
    copy_a[0] = false; // Меняем копию — оригинал a не должен измениться!
    std::cout << "4. Проверка глубокой копии: a[0]=" << a[0]
              << ", copy_a[0]=" << copy_a[0] << "\n";

    // 5. Цепочка побитовых операций над множествами
    b[15] = true;
    b[20] = true;
    b[69] = true;

    Bitset res = (a | b) ^ (a & b); // Симметрическая разность через цепочку операторов
    print_bitset("5. Цепочка (a | b) ^ (a & b)", res);

    // Дополнение и проверка full()
    Bitset inv_a = ~a;
    std::cout << "   Дополнение ~a: count=" << inv_a.count() << " (ожидалось 67)\n";

    Bitset all_ones = a | ~a;
    std::cout << "   a | ~a: full=" << all_ones.full()
              << ", count=" << all_ones.count() << " (ожидалось 70)\n";

    // 6. Обработка ошибок (выход за границу и несовпадение размеров)
    std::cout << "6. Проверка исключений:\n";
    try {
        a[70] = true; // Выход за границу
    } catch (const std::out_of_range& e) {
        std::cout << "   Поймана ошибка границы: " << e.what() << "\n";
    }

    try {
        Bitset other_size(10);
        Bitset bad = a | other_size; // Разные размеры
    } catch (const std::invalid_argument& e) {
        std::cout << "   Поймана ошибка размера: " << e.what() << "\n";
    }

    return 0; // Здесь автоматически сработают деструкторы всех множеств (RAII)
}
