#ifndef PROMPT_H
#define PROMPT_H

#include <iosfwd>
#include <string>

// 一次提问的答案：只有三种结局。
// 以前"观众按了 P"被编码成 0 / false / -1 三种返回值，而且"输入结束"被当成暂停，
// 调用方必须逐处记住约定。现在统一在这里区分：拿到值 / 暂停 / 输入结束。
struct Answer {
    enum Outcome { VALUE, PAUSE, END };

    Outcome outcome;
    int first;    // 第一个数值（列号 / 行号 / 回车=0）
    int second;   // 第二个数值（行号）

    Answer() : outcome(END), first(0), second(0) {}

    bool hasValue() const { return outcome == VALUE; }
    bool stopped() const { return outcome != VALUE; }  // 暂停或输入结束

    static Answer value(int v, int w = 0);
    static Answer pause();
    static Answer end();
};

// 交互提问的唯一入口：P/p 暂停、空行继续、流结束可区分、非法输入循环提示。
class Prompt {
public:
    // 读一个整数（minValue~maxValue）
    static Answer askInt(std::istream& in, std::ostream& out,
                         const std::string& prefix, int minValue, int maxValue);

    // 读"列号 行号"：列固定 1~3，行 1~rows
    static Answer askPair(std::istream& in, std::ostream& out,
                          const std::string& prefix, int rows,
                          const std::string& retryHint);

    // 回车继续 / P 暂停
    static Answer waitEnter(std::istream& in, std::ostream& out,
                            const std::string& prefix);

    // y/n：回车或 n 视为否，输入结束也视为否
    static bool askYesNo(std::istream& in, std::ostream& out,
                         const std::string& prefix);
};

#endif // PROMPT_H
