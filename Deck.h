#ifndef DECK_H
#define DECK_H

#include "Card.h"
#include "Prompt.h"
#include <iosfwd>

// Deck：使用 Card** 动态数组管理一叠牌，自行实现深拷贝与释放。
class Deck {
private:
    Card** cards_;      // 动态指针数组，每个元素指向一个独立的 Card 对象
    int capacity_;      // 当前容量
    int count_;         // 当前牌数
    Answer lastAnswer_; // >> 读到的答案：列号 / 暂停 / 输入结束

    void copyFrom(const Deck& other);  // 深拷贝（异常安全）
    void release();                    // 释放所有动态资源

public:
    Deck();
    explicit Deck(int capacity);
    Deck(const Deck& other);
    Deck& operator=(const Deck& other);
    ~Deck();

    int size() const { return count_; }
    // >> 的完整答案：调用方据此区分"选了第几列"与"暂停 / 输入结束"
    Answer lastAnswer() const { return lastAnswer_; }
    // 兼容接口：0 表示没拿到列号（暂停或输入结束），供课程要求的 >> 演示使用
    int lastChoice() const { return lastAnswer_.hasValue() ? lastAnswer_.first : 0; }

    Card& at(int index);
    const Card& at(int index) const;

    // 初始化：数字牌 1~n（随机洗牌且唯一）
    void initNumbers(int n, CardFaceMode mode = FACE_NUMBER);
    // 初始化：标准扑克牌中随机抽取 n 张（不重复，n<=52）
    void initPoker(int n);

    void append(const Card& card);          // 追加一张（复制语义）
    void insertAt(int index, const Card& card);  // 在指定位置插入
    Card removeAt(int index);               // 移除并返回该牌的副本
    void clear();                           // 清空牌堆

    // 按行发牌到三列：第 i 张发往第 i%3 列
    void dealIntoColumns(Deck columns[3]) const;
    // 收牌：依次叠放 left、middle、right（观众选择列必须置于 middle）
    void collectColumns(const Deck& left, const Deck& middle, const Deck& right);

    // 运算符重载：合并两叠 / 复制 n 份
    Deck operator+(const Deck& other) const;
    Deck operator*(int times) const;
    Deck& operator+=(const Deck& other);

    // 输出整叠牌
    friend std::ostream& operator<<(std::ostream& os, const Deck& deck);
    // 读入观众选择的列号（1/2/3），非法输入循环提示直到合法
    friend std::istream& operator>>(std::istream& is, Deck& deck);
};

#endif // DECK_H
