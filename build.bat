@echo off
chcp 65001 >nul
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "C:\Users\Lenovo\WorkBuddy\2026-11-28-11-22-12\CardMagic"

echo [1/2] 编译主程序 CardMagic.exe ...
cl /EHsc /utf-8 /nologo /Fe:CardMagic.exe main.cpp Card.cpp Deck.cpp
if errorlevel 1 (
    echo BUILD FAILED: CardMagic.exe
    exit /b 1
)

echo [2/2] 编译测试程序 test_algorithm.exe ...
cl /EHsc /utf-8 /nologo /Fe:test_algorithm.exe test_algorithm.cpp Card.cpp Deck.cpp
if errorlevel 1 (
    echo BUILD FAILED: test_algorithm.exe
    exit /b 1
)

echo BUILD_OK
