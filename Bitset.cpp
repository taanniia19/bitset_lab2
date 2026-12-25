#include "Bitset.h"
#include <stdexcept> // std::invalid_argument, std::out_of_range

namespace {
    constexpr size_t BITS_PER_WORD = 64;
}

// ==================== Реализация посредника BitProxy ====================

Bitset::BitProxy::BitProxy(Bitset& set, size_t index)
    : set_(set), index_(index) {}

Bitset::BitProxy& Bitset::BitProxy::operator=(bool value) {
    set_.set_bit(index_, value);
    return *this;
}

Bitset::BitProxy& Bitset::BitProxy::operator=(const BitProxy& other) {
    // Превращаем other в bool через operator bool() и записываем
    return *this = static_cast<bool>(other);
}

Bitset::BitProxy::operator bool() const {
    return set_.get_bit(index_);
}

// ==================== Конструктор и Правило трёх ====================

Bitset::Bitset(size_t range_size)
    : words_(nullptr), range_size_(range_size), word_count_(0), tail_mask_(0) {
    if (range_size == 0) {
        throw std::invalid_argument("Размер множества должен быть больше 0");
    }

    word_count_ = (range_size_ + BITS_PER_WORD - 1) / BITS_PER_WORD;
    // Выделяем массив в куче и зануляем его скобками ()
    words_ = new uint64_t[word_count_]();

    // Вычисляем маску последнего слова один раз (защита от хвостовых битов)
    size_t extra_bits = range_size_ % BITS_PER_WORD;
    if (extra_bits == 0) {
        tail_mask_ = ~0ULL;
    } else {
        tail_mask_ = (1ULL << extra_bits) - 1;
    }
}

// 1. Деструктор: освобождает память при уничтожении объекта (идея RAII)
Bitset::~Bitset() {
    delete[] words_;
}

// 2. Копирующий конструктор: создаёт независимую глубокую копию
Bitset::Bitset(const Bitset& other)
    : words_(new uint64_t[other.word_count_]),
      range_size_(other.range_size_),
      word_count_(other.word_count_),
      tail_mask_(other.tail_mask_) {
    for (size_t i = 0; i < word_count_; ++i) {
        words_[i] = other.words_[i];
    }
}

// 3. Оператор присваивания
Bitset& Bitset::operator=(const Bitset& other) {
    // Защита от самоприсваивания (a = a)
    if (this == &other) {
        return *this;
    }

    // Сначала выделяем новую память (если не хватит — старый объект не испортится)
    uint64_t* new_words = new uint64_t[other.word_count_];
    for (size_t i = 0; i < other.word_count_; ++i) {
        new_words[i] = other.words_[i];
    }

    // Освобождаем старую память и обновляем поля
    delete[] words_;
    words_ = new_words;
    range_size_ = other.range_size_;
    word_count_ = other.word_count_;
    tail_mask_ = other.tail_mask_;

    return *this;
}

// ==================== Внутренние методы ====================

void Bitset::check_range(size_t index) const {
    if (index >= range_size_) {
        throw std::out_of_range("Индекс выходит за границы множества");
    }
}

void Bitset::check_same_size(const Bitset& other) const {
    if (range_size_ != other.range_size_) {
        throw std::invalid_argument("Размеры множеств не совпадают");
    }
}

bool Bitset::get_bit(size_t index) const {
    check_range(index);
    size_t word_idx = index / BITS_PER_WORD;
    size_t bit_idx = index % BITS_PER_WORD;
    return ((words_[word_idx] >> bit_idx) & 1ULL) == 1;
}

void Bitset::set_bit(size_t index, bool value) {
    check_range(index);
    size_t word_idx = index / BITS_PER_WORD;
    size_t bit_idx = index % BITS_PER_WORD;
    if (value) {
        words_[word_idx] |= (1ULL << bit_idx);
    } else {
        words_[word_idx] &= ~(1ULL << bit_idx);
    }
}

// ==================== Операторы индексирования ====================

bool Bitset::operator[](size_t index) const {
    return get_bit(index); // Для const-множества возвращаем сразу bool
}

Bitset::BitProxy Bitset::operator[](size_t index) {
    check_range(index);
    return BitProxy(*this, index); // Для обычного — возвращаем посредника
}

// ==================== Побитовые операторы ====================

Bitset& Bitset::operator|=(const Bitset& other) {
    check_same_size(other);
    for (size_t i = 0; i < word_count_; ++i) {
        words_[i] |= other.words_[i];
    }
    return *this;
}

Bitset& Bitset::operator&=(const Bitset& other) {
    check_same_size(other);
    for (size_t i = 0; i < word_count_; ++i) {
        words_[i] &= other.words_[i];
    }
    return *this;
}

Bitset& Bitset::operator^=(const Bitset& other) {
    check_same_size(other);
    for (size_t i = 0; i < word_count_; ++i) {
        words_[i] ^= other.words_[i];
    }
    return *this;
}

Bitset Bitset::operator~() const {
    Bitset result(*this); // Создаём копию текущего множества
    for (size_t i = 0; i < result.word_count_; ++i) {
        result.words_[i] = ~result.words_[i];
    }
    // Обязательно обнуляем лишние старшие биты последнего слова
    result.words_[result.word_count_ - 1] &= result.tail_mask_;
    return result;
}

// Внешние бинарные операторы, выраженные через |=, &=, ^=
// Левый аргумент lhs передаётся по значению (автоматически делается копия)
Bitset operator|(Bitset lhs, const Bitset& rhs) {
    lhs |= rhs;
    return lhs;
}

Bitset operator&(Bitset lhs, const Bitset& rhs) {
    lhs &= rhs;
    return lhs;
}

Bitset operator^(Bitset lhs, const Bitset& rhs) {
    lhs ^= rhs;
    return lhs;
}

// ==================== Информация и поиск битов ====================

size_t Bitset::size() const {
    return range_size_;
}

size_t Bitset::count() const {
    size_t total = 0;
    for (size_t i = 0; i < word_count_; ++i) {
        uint64_t w = words_[i];
        // Пропускаем пустые слова целиком
        if (w == 0) {
            continue;
        }
        for (size_t bit = 0; bit < BITS_PER_WORD; ++bit) {
            if (((w >> bit) & 1ULL) == 1) {
                ++total;
            }
        }
    }
    return total;
}

bool Bitset::empty() const {
    for (size_t i = 0; i < word_count_; ++i) {
        if (words_[i] != 0) {
            return false;
        }
    }
    return true;
}

bool Bitset::full() const {
    // Проверяем все слова, кроме последнего: в них должны стоять все единицы
    for (size_t i = 0; i + 1 < word_count_; ++i) {
        if (words_[i] != ~0ULL) {
            return false;
        }
    }
    // В последнем слове должны стоять все единицы в пределах tail_mask_
    return words_[word_count_ - 1] == tail_mask_;
}

std::optional<size_t> Bitset::find_first() const {
    for (size_t w_idx = 0; w_idx < word_count_; ++w_idx) {
        // Пропускаем нулевые слова целиком одной проверкой!
        if (words_[w_idx] == 0) {
            continue;
        }
        for (size_t bit = 0; bit < BITS_PER_WORD; ++bit) {
            if (((words_[w_idx] >> bit) & 1ULL) == 1) {
                return w_idx * BITS_PER_WORD + bit;
            }
        }
    }
    return std::nullopt; // Множество пустое
}

std::optional<size_t> Bitset::find_next(size_t pos) const {
    size_t next_pos = pos + 1;
    if (next_pos >= range_size_) {
        return std::nullopt;
    }

    size_t start_word = next_pos / BITS_PER_WORD;
    size_t start_bit = next_pos % BITS_PER_WORD;

    // 1. Сначала досматриваем остаток текущего слова (сдвигаем вправо на start_bit)
    uint64_t first_word_tail = words_[start_word] >> start_bit;
    if (first_word_tail != 0) {
        for (size_t offset = 0; start_bit + offset < BITS_PER_WORD; ++offset) {
            if (((first_word_tail >> offset) & 1ULL) == 1) {
                return start_word * BITS_PER_WORD + start_bit + offset;
            }
        }
    }

    // 2. Дальше идём по следующим словам, пропуская пустые (== 0) целиком
    for (size_t w_idx = start_word + 1; w_idx < word_count_; ++w_idx) {
        if (words_[w_idx] == 0) {
            continue;
        }
        for (size_t bit = 0; bit < BITS_PER_WORD; ++bit) {
            if (((words_[w_idx] >> bit) & 1ULL) == 1) {
                return w_idx * BITS_PER_WORD + bit;
            }
        }
    }

    return std::nullopt; // Больше установленных битов нет
}
