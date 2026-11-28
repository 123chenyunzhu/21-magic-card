#ifndef CONSOLEUTIL_H
#define CONSOLEUTIL_H

#include <string>

// 控制台美化工具：花色颜色、逐张动画、延时
class ConsoleUtil {
public:
    // 依据花色编号输出牌面：0黑桃/2梅花=白色，1红桃/3方块=红色
    // enabled=false 时退化为普通输出
    static void printCard(const std::string& text, int suit, bool enabled);

    // 逐张打印一串牌，每张之间延时（毫秒）。enabled=false 时一次打印全部
    static void printDealLine(const std::string& cardsText, bool animate, int delayMs);

    // 显示一张牌的文字（带颜色），用于动画中的单张
    static void printCardAnimated(const std::string& text, int suit,
                                  bool enabled, bool animate, int delayMs);

    // 延时指定毫秒
    static void sleepMs(int ms);

    // 音效：以频率(Hz)/时长(ms)发声，enabled=false 时静音
    static void beep(int freqHz, int durationMs, bool enabled);

    // 场景音效：发牌、收牌、成功揭晓、失败揭晓
    static void soundDeal(bool enabled);
    static void soundCollect(bool enabled);
    static void soundSuccess(bool enabled);
    static void soundFail(bool enabled);

    // 醒目提示（青色加亮）
    static void printHighlight(const std::string& text, bool enabled);

    // 阶段提示动画：输出文字后逐点打印省略号，animate=false 时直接换行
    static void printProgress(const std::string& text, bool animate,
                              int cycles = 3, int delayMs = 220);

    // 去掉一行输入首尾的空白与残留回车（管道/脚本喂入时行尾可能是 \r）
    static std::string trimLine(const std::string& text);
};

#endif // CONSOLEUTIL_H
