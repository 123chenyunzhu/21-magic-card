#ifndef CARD_H
#define CARD_H

#include <string>

// 牌面显示模式：数字牌 / 标准扑克牌
enum CardFaceMode {
    FACE_NUMBER = 0,
    FACE_POKER  = 1
};

// 花色编号：0=黑桃 1=红桃 2=梅花 3=方块
enum SuitType {
    SUIT_SPADE   = 0,
    SUIT_HEART   = 1,
    SUIT_CLUB    = 2,
    SUIT_DIAMOND = 3
};

// Card：表示一张牌。number_ 是唯一编号，保证任意两张牌可比较、可去重。
class Card {
private:
    int number_;        // 唯一编号（数字模式下的牌面值 1~N）
    int suit_;          // 花色 0~3
    int rank_;          // 点数 1~13（A~K）
    CardFaceMode mode_; // 显示模式

public:
    Card();
    Card(int number, int suit, int rank, CardFaceMode mode = FACE_NUMBER);
    Card(const Card& other);
    Card& operator=(const Card& other);
    ~Card();

    int number() const { return number_; }
    int suit() const { return suit_; }
    int rank() const { return rank_; }
    CardFaceMode mode() const { return mode_; }
    void setMode(CardFaceMode mode) { mode_ = mode; }

    // 按当前模式返回牌面文字
    std::string toString() const;

    // 按唯一编号比较（阶段二会进一步扩展运算符语义）
    bool operator==(const Card& other) const;
    bool operator!=(const Card& other) const;

    static const char* suitName(int suit);
    static const char* rankName(int rank);
};

#endif // CARD_H
