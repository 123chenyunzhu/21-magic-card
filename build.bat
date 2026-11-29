@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

set "VCVARS="
for %%P in (
    "%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
) do if exist "%%~P" set "VCVARS=%%~P"

if not defined VCVARS (
    echo [提示] 未找到 vcvars64.bat，请在 Visual Studio Developer Command Prompt 中运行。
    goto :manual
)
call "%VCVARS%" >nul

:manual
set "SRCS=main.cpp Card.cpp CardCodec.cpp SafeFileName.cpp Prompt.cpp Deck.cpp ClassicTrick.cpp ForcedCardTrick.cpp SaveManager.cpp Game.cpp GameSettings.cpp ScoreManager.cpp ConsoleUtil.cpp ReplayManager.cpp RoundLoop.cpp TableView.cpp"
set "TESTSRCS=test_algorithm.cpp Card.cpp CardCodec.cpp SafeFileName.cpp Prompt.cpp Deck.cpp ClassicTrick.cpp ForcedCardTrick.cpp SaveManager.cpp GameSettings.cpp ScoreManager.cpp ConsoleUtil.cpp ReplayManager.cpp RoundLoop.cpp TableView.cpp"

echo [1/2] 编译 CardMagic.exe ...
cl /EHsc /MT /utf-8 /nologo /Fe:CardMagic.exe %SRCS%
if errorlevel 1 (echo BUILD FAILED: CardMagic.exe & exit /b 1)

echo [2/2] 编译 test_algorithm.exe ...
cl /EHsc /MT /utf-8 /nologo /Fe:test_algorithm.exe %TESTSRCS%
if errorlevel 1 (echo BUILD FAILED: test_algorithm.exe & exit /b 1)

echo BUILD_OK
endlocal

