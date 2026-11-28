#include "ConsoleUtil.h"

#include <chrono>
#include <iostream>
#include <sstream>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#pragma comment(lib, "user32.lib")   // MessageBeep 兜底提示音
#endif

namespace {

bool isRedSuit(int suit) {
    return suit == 1 || suit == 3;  // 红桃、方块
}

#ifdef _WIN32
WORD colorAttr(int suit) {
    // 亮白 = FOREGROUND_INTENSITY|R|G|B；亮红 = FOREGROUND_INTENSITY|R
    if (isRedSuit(suit)) {
        return FOREGROUND_RED | FOREGROUND_INTENSITY;
    }
    return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE |
           FOREGROUND_INTENSITY;
}
#endif

void setSuitColor(int suit, bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE) SetConsoleTextAttribute(h, colorAttr(suit));
#else
    std::cout << (isRedSuit(suit) ? "\033[91m" : "\033[97m");
#endif
}

void resetColor(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE) {
        SetConsoleTextAttribute(h,
            FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    }
#else
    std::cout << "\033[0m";
#endif
}

}  // namespace

void ConsoleUtil::sleepMs(int ms) {
    if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void ConsoleUtil::beep(int freqHz, int durationMs, bool enabled) {
    if (!enabled || durationMs <= 0) return;
#ifdef _WIN32
    // Beep 走系统默认输出设备，频率 37~32767Hz，失败时退回系统提示音
    if (freqHz < 37) freqHz = 37;
    if (freqHz > 32767) freqHz = 32767;
    if (!Beep(static_cast<DWORD>(freqHz), static_cast<DWORD>(durationMs))) {
        MessageBeep(MB_OK);
    }
#else
    std::cout << "\a";
    std::cout.flush();
#endif
}

void ConsoleUtil::soundDeal(bool enabled) {
    beep(1000, 20, enabled);          // 发牌：短促高频
}

void ConsoleUtil::soundCollect(bool enabled) {
    beep(520, 60, enabled);           // 收牌：中低频一记
}

void ConsoleUtil::soundSuccess(bool enabled) {
    beep(700, 90, enabled);           // 成功：上行三音
    beep(900, 90, enabled);
    beep(1200, 180, enabled);
}

void ConsoleUtil::soundFail(bool enabled) {
    beep(420, 120, enabled);          // 失败：下行两音
    beep(280, 200, enabled);
}

void ConsoleUtil::printCard(const std::string& text, int suit, bool enabled) {
    setSuitColor(suit, enabled);
    std::cout << text;
    resetColor(enabled);
}

void ConsoleUtil::printCardAnimated(const std::string& text, int suit,
                                    bool enabled, bool animate, int delayMs) {
    printCard(text, suit, enabled);
    std::cout.flush();
    if (animate) sleepMs(delayMs);
}

void ConsoleUtil::printDealLine(const std::string& cardsText, bool animate,
                                int delayMs) {
    if (!animate) {
        std::cout << cardsText << "\n";
        return;
    }
    // 逐字符输出并按空白分隔模拟逐张发牌
    std::ostringstream token;
    for (size_t i = 0; i < cardsText.size(); ++i) {
        char c = cardsText[i];
        token << c;
        if (c == ' ' || i + 1 == cardsText.size()) {
            std::cout << token.str();
            std::cout.flush();
            token.str("");
            sleepMs(delayMs);
        }
    }
    std::cout << "\n";
}

void ConsoleUtil::printProgress(const std::string& text, bool animate,
                                int cycles, int delayMs) {
    std::cout << "  " << text;
    if (!animate) {
        std::cout << "\n";
        return;
    }
    for (int i = 0; i < cycles; ++i) {
        std::cout << "." << std::flush;
        sleepMs(delayMs);
    }
    std::cout << "\n";
}

void ConsoleUtil::printHighlight(const std::string& text, bool enabled) {
    if (!enabled) {
        std::cout << text;
        return;
    }
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD old = 0;
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(h, &info)) old = info.wAttributes;
    SetConsoleTextAttribute(h, FOREGROUND_GREEN | FOREGROUND_BLUE |
                               FOREGROUND_INTENSITY);
    std::cout << text;
    SetConsoleTextAttribute(h, old);
#else
    std::cout << "\033[96m" << text << "\033[0m";
#endif
}
