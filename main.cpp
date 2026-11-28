// C++ 扑克牌魔术系统 —— 阶段二主控入口
#include "Game.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 源码与输出均为 UTF-8；把 Windows 控制台切到 UTF-8 代码页，避免双击运行时中文乱码
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    Game game;
    game.run();
    return 0;
}
