#include "Deck.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <new>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// 全进程只播种一次的随机引擎。
// 旧实现每次初始化都 srand(time(NULL))，同一秒内连续洗牌会得到完全相同的牌序。
std::mt19937& randomEngine() {
    static std::mt19937 engine(
        (static_cast<unsigned int>(std::random_device()()) ^
         static_cast<unsigned int>(std::time(NULL))));
    return engine;
}

// Fisher-Yates 洗牌，使用 mt19937 而非 rand()
void shuffleVector(std::vector<int>& ids) {
    std::mt19937& engine = randomEngine();
    for (size_t i = ids.size(); i > 1; --i) {
        std::uniform_int_distribution<size_t> dist(0, i - 1);
        std::swap(ids[i - 1], ids[dist(engine)]);
    }
}

}  // namespace

Deck::Deck() : cards_(NULL), capacity_(0), count_(0), lastChoice_(0) {}

Deck::Deck(int capacity) : cards_(NULL), capacity_(0), count_(0), lastChoice_(0) {
    if (capacity > 0) {
        cards_ = new Card*[capacity];   // 可能抛 std::bad_alloc
        capacity_ = capacity;
    }
}

Deck::Deck(const Deck& other)
    : cards_(NULL), capacity_(0), count_(0), lastChoice_(other.lastChoice_) {
    copyFrom(other);
}

Deck& Deck::operator=(const Deck& other) {
    if (this != &other) {
        release();
        lastChoice_ = other.lastChoice_;
        copyFrom(other);
    }
    return *this;
}

Deck::~Deck() {
    release();
}

void Deck::release() {
    if (cards_ != NULL) {
        for (int i = 0; i < count_; ++i) {
            delete cards_[i];
            cards_[i] = NULL;
        }
        delete[] cards_;
        cards_ = NULL;
    }
    capacity_ = 0;
    count_ = 0;
}

void Deck::copyFrom(const Deck& other) {
    if (other.count_ == 0) return;

    Card** tmp = new Card*[other.count_];
    int copied = 0;
    try {
        for (; copied < other.count_; ++copied) {
            tmp[copied] = new Card(*other.cards_[copied]);
        }
    } catch (...) {
        for (int i = 0; i < copied; ++i) delete tmp[i];
        delete[] tmp;
        throw;
    }

    cards_ = tmp;
    capacity_ = other.count_;
    count_ = other.count_;
}

Card& Deck::at(int index) {
    if (index < 0 || index >= count_) {
        throw std::out_of_range("Deck::at: 索引越界");
    }
    return *cards_[index];
}

const Card& Deck::at(int index) const {
    if (index < 0 || index >= count_) {
        throw std::out_of_range("Deck::at: 索引越界");
    }
    return *cards_[index];
}

void Deck::append(const Card& card) {
    if (count_ >= capacity_) {
        int newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        Card** tmp = new Card*[newCap];       // 可能抛 std::bad_alloc
        for (int i = 0; i < count_; ++i) {
            tmp[i] = cards_[i];
        }
        delete[] cards_;
        cards_ = tmp;
        capacity_ = newCap;
    }
    cards_[count_] = new Card(card);          // 可能抛 std::bad_alloc
    ++count_;
}

void Deck::insertAt(int index, const Card& card) {
    if (index < 0 || index > count_) {
        throw std::out_of_range("Deck::insertAt: 索引越界");
    }
    if (count_ >= capacity_) {
        int newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        Card** tmp = new Card*[newCap];
        for (int i = 0; i < count_; ++i) tmp[i] = cards_[i];
        delete[] cards_;
        cards_ = tmp;
        capacity_ = newCap;
    }
    // 先分配新牌再移动指针：若 new 抛 bad_alloc，牌堆必须保持原样，
    // 否则移位后的数组会出现两个相同指针，析构时二次 delete
    Card* fresh = new Card(card);
    for (int i = count_; i > index; --i) {
        cards_[i] = cards_[i - 1];
    }
    cards_[index] = fresh;
    ++count_;
}

Card Deck::removeAt(int index) {
    if (index < 0 || index >= count_) {
        throw std::out_of_range("Deck::removeAt: 索引越界");
    }
    Card result(*cards_[index]);
    delete cards_[index];
    for (int i = index; i < count_ - 1; ++i) {
        cards_[i] = cards_[i + 1];
    }
    cards_[count_ - 1] = NULL;
    --count_;
    return result;
}

void Deck::clear() {
    release();
}

Deck Deck::operator+(const Deck& other) const {
    Deck result(*this);
    for (int i = 0; i < other.count_; ++i) {
        result.append(other.at(i));
    }
    return result;
}

Deck& Deck::operator+=(const Deck& other) {
    if (this != &other) {
        for (int i = 0; i < other.count_; ++i) {
            append(other.at(i));
        }
    }
    return *this;
}

Deck Deck::operator*(int times) const {
    Deck result;
    if (times <= 0) return result;
    for (int t = 0; t < times; ++t) {
        for (int i = 0; i < count_; ++i) {
            result.append(at(i));
        }
    }
    return result;
}

void Deck::initNumbers(int n, CardFaceMode mode) {
    clear();
    if (n <= 0) return;

    std::vector<int> nums(n);
    for (int i = 0; i < n; ++i) nums[i] = i + 1;

    shuffleVector(nums);

    for (int i = 0; i < n; ++i) {
        // 数字牌也给每张分配真实花色，花色颜色功能才有可见效果（红/白交替）
        append(Card(nums[i], (nums[i] - 1) % 4, (nums[i] - 1) % 13 + 1, mode));
    }
}

void Deck::initPoker(int n) {
    clear();
    const int TOTAL = 52;
    int limit = (n > TOTAL) ? TOTAL : n;
    if (limit <= 0) return;

    std::vector<int> ids(TOTAL);
    for (int i = 0; i < TOTAL; ++i) ids[i] = i;

    shuffleVector(ids);

    for (int i = 0; i < limit; ++i) {
        int suit = ids[i] / 13;
        int rank = ids[i] % 13 + 1;
        // number_ 用 1..limit 保证唯一，显示时按花色+点数
        append(Card(i + 1, suit, rank, FACE_POKER));
    }
}

void Deck::dealIntoColumns(Deck columns[3]) const {
    for (int c = 0; c < 3; ++c) columns[c].clear();
    // 按行发牌：位置 i 的牌进入第 i%3 列，成为该列的第 i/3 张
    for (int i = 0; i < count_; ++i) {
        columns[i % 3].append(*cards_[i]);
    }
}

void Deck::collectColumns(const Deck& left, const Deck& middle, const Deck& right) {
    clear();
    for (int i = 0; i < left.size(); ++i)   append(left.at(i));
    for (int i = 0; i < middle.size(); ++i) append(middle.at(i));
    for (int i = 0; i < right.size(); ++i)  append(right.at(i));
}

std::ostream& operator<<(std::ostream& os, const Deck& deck) {
    for (int i = 0; i < deck.count_; ++i) {
        if (i > 0) os << "  ";
        os << deck.cards_[i]->toString();
    }
    return os;
}

std::istream& operator>>(std::istream& is, Deck& deck) {
    // 逐次读取一个记号：1/2/3 为合法列号，P 表示暂停（lastChoice_=0），
    // 其余输入循环提示，直到读到合法值或输入流结束。
    std::string token;
    while (true) {
        if (!(is >> token)) {
            is.clear();
            deck.lastChoice_ = 0;      // 输入结束按暂停处理，避免死循环
            return is;
        }
        if (token == "P" || token == "p") {
            deck.lastChoice_ = 0;
            return is;
        }
        if (token.size() == 1 && token[0] >= '1' && token[0] <= '3') {
            deck.lastChoice_ = token[0] - '0';
            return is;
        }
        std::cout << "  [提示] 只能输入 1、2、3，或输入 P 暂停，请重新输入: ";
    }
}
