@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

rem 用 MinGW-w64 / Dev-C++ 自带的 g++ 编译；Windows 音效需要显式链接 user32

where g++ >nul 2>nul
if errorlevel 1 (
    echo [提示] 未找到 g++，请安装 MinGW-w64，或改用 build.bat（MSVC）。
    exit /b 1
)

set "SRCS=main.cpp Card.cpp CardCodec.cpp SafeFileName.cpp Prompt.cpp Deck.cpp ClassicTrick.cpp ForcedCardTrick.cpp SaveManager.cpp Game.cpp GameSettings.cpp ScoreManager.cpp ConsoleUtil.cpp ReplayManager.cpp RoundLoop.cpp TableView.cpp"
set "TESTSRCS=test_algorithm.cpp Card.cpp CardCodec.cpp SafeFileName.cpp Prompt.cpp Deck.cpp ClassicTrick.cpp ForcedCardTrick.cpp SaveManager.cpp GameSettings.cpp ScoreManager.cpp ConsoleUtil.cpp ReplayManager.cpp RoundLoop.cpp TableView.cpp"

echo [1/2] 编译 CardMagic.exe ...
g++ -std=c++11 -O2 -o CardMagic.exe %SRCS% -luser32 -lwinmm
if errorlevel 1 (echo BUILD FAILED: CardMagic.exe & exit /b 1)

echo [2/2] 编译 test_algorithm.exe ...
g++ -std=c++11 -O2 -o test_algorithm.exe %TESTSRCS% -luser32 -lwinmm
if errorlevel 1 (echo BUILD FAILED: test_algorithm.exe & exit /b 1)

echo BUILD_OK
endlocal
