#include "ConsoleUtil.h"

#include <cerrno>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <direct.h>
#include <io.h>                      // _access
#pragma comment(lib, "user32.lib")   // MessageBeep 兜底提示音
#pragma comment(lib, "winmm.lib")    // PlaySound 播放 WAV
#else
#include <sys/stat.h>
#endif

namespace {

bool isRedSuit(int suit) {
    return suit == 1 || suit == 3;  // 红桃、方块
}

#ifdef _WIN32

const double kPi = 3.14159265358979323846;

// 合成一个简单的 16bit/单声道 WAV：按给定频率序列逐音符生成正弦波，
// 每个音符首尾各 6ms 淡入淡出，避免爆音。
bool writeToneWav(const char* path, const std::vector<int>& freqs, int msPerNote) {
    const int sampleRate = 22050;
    const int channels = 1;
    const int bits = 16;
    const int fade = sampleRate * 6 / 1000;

    std::vector<short> data;
    for (size_t n = 0; n < freqs.size(); ++n) {
        int count = sampleRate * msPerNote / 1000;
        for (int i = 0; i < count; ++i) {
            double env = 1.0;
            if (i < fade) env = double(i) / fade;
            else if (i > count - fade) env = double(count - i) / fade;
            double v = std::sin(2.0 * kPi * freqs[n] * i / sampleRate) * 0.30 * env;
            data.push_back(static_cast<short>(v * 32767));
        }
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) return false;

    unsigned int dataSize = static_cast<unsigned int>(data.size() * sizeof(short));
    unsigned int riffSize = 36 + dataSize;
    unsigned int fmtSize = 16;
    unsigned int byteRate = static_cast<unsigned int>(sampleRate * channels * bits / 8);
    unsigned short pcm = 1;
    unsigned short ch = static_cast<unsigned short>(channels);
    unsigned int sr = static_cast<unsigned int>(sampleRate);
    unsigned short blockAlign = static_cast<unsigned short>(channels * bits / 8);
    unsigned short bps = static_cast<unsigned short>(bits);

    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&riffSize), 4);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    out.write(reinterpret_cast<const char*>(&fmtSize), 4);
    out.write(reinterpret_cast<const char*>(&pcm), 2);
    out.write(reinterpret_cast<const char*>(&ch), 2);
    out.write(reinterpret_cast<const char*>(&sr), 4);
    out.write(reinterpret_cast<const char*>(&byteRate), 4);
    out.write(reinterpret_cast<const char*>(&blockAlign), 2);
    out.write(reinterpret_cast<const char*>(&bps), 2);
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&dataSize), 4);
    if (dataSize > 0) out.write(reinterpret_cast<const char*>(&data[0]), dataSize);
    return out.good();
}

std::string exeDir() {
    char buf[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return std::string();
    std::string path(buf, n);
    size_t pos = path.find_last_of("\\/");
    return pos == std::string::npos ? std::string() : path.substr(0, pos);
}

// 音效目录：优先 exe 同级的 sounds/，不可写时退回当前工作目录，
// 这样从别的目录启动 exe 也不会因为相对路径找不到 WAV。
std::string soundDir() {
    static std::string cached;
    static bool resolved = false;
    if (resolved) return cached;
    resolved = true;
    std::vector<std::string> candidates;
    std::string base = exeDir();
    if (!base.empty()) candidates.push_back(base + "/sounds");
    candidates.push_back("sounds");
    for (size_t i = 0; i < candidates.size(); ++i) {
        const std::string& dir = candidates[i];
        if (_access(dir.c_str(), 0) == 0 ||
            _mkdir(dir.c_str()) == 0 || errno == EEXIST) {
            cached = dir;
            break;
        }
    }
    return cached;
}

std::string soundFile(const char* name) {
    std::string dir = soundDir();
    if (dir.empty()) return std::string();
    return dir + "/" + name;
}

// 音效资源只在第一次播放时生成一次，生成失败则退回 Beep
bool ensureSoundFiles() {
    static int state = 0;   // 0=未尝试 1=可用 -1=不可用
    if (state != 0) return state > 0;
    if (soundDir().empty()) {
        state = -1;
        return false;
    }
    bool ok = writeToneWav(soundFile("deal.wav").c_str(), std::vector<int>(1, 1000), 40) &&
              writeToneWav(soundFile("collect.wav").c_str(), std::vector<int>(1, 520), 70) &&
              writeToneWav(soundFile("success.wav").c_str(), std::vector<int>{660, 880, 1320}, 110) &&
              writeToneWav(soundFile("fail.wav").c_str(), std::vector<int>{440, 300}, 140);
    state = ok ? 1 : -1;
    return ok;
}

bool playWav(const char* name) {
    if (!ensureSoundFiles()) return false;
    std::string file = soundFile(name);
    if (file.empty()) return false;
    return PlaySoundA(file.c_str(), NULL, SND_FILENAME | SND_SYNC);
}

#endif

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
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("deal.wav")) return;          // 优先播放真实 WAV（路径已按 exe 定位）
#endif
    beep(1000, 30, enabled);                   // 兜底：系统合成音
}

void ConsoleUtil::soundCollect(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("collect.wav")) return;
#endif
    beep(520, 70, enabled);
}

void ConsoleUtil::soundSuccess(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("success.wav")) return;
#endif
    beep(660, 110, enabled);
    beep(880, 110, enabled);
    beep(1320, 110, enabled);
}

void ConsoleUtil::soundFail(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("fail.wav")) return;
#endif
    beep(440, 140, enabled);
    beep(300, 140, enabled);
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

std::string ConsoleUtil::trimLine(const std::string& text) {
    // 管道或重定向喂入时，行尾可能残留 \r；菜单/暂停/是否猜中都要按去掉空白的值比较
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t' ||
                           text[begin] == '\r' || text[begin] == '\n')) {
        ++begin;
    }
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                           text[end - 1] == '\r' || text[end - 1] == '\n')) {
        --end;
    }
    return text.substr(begin, end - begin);
}
