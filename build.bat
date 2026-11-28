@echo off
chcp 65001 >nul
setlocal

rem 在 CardMagic 目录执行本脚本即可编译；需已安装 Visual Studio（含 C++ 工作负载）
cd /d "%~dp0"

rem 自动查找 vcvars64.bat（VS 2022/2026 常见安装路径）
set "VCVARS="
for %%P in (
    "%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
) do if exist "%%~P" set "VCVARS=%%~P"

if not defined VCVARS (
    echo [提示] 未自动找到 vcvars64.bat。
    echo [提示] 请打开 "Visual Studio Developer Command Prompt" 后重新运行本脚本。
    goto :manual
)

call "%VCVARS%" >nul

:manual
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
endlocal
