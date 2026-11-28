@echo off
chcp 65001 >nul
setlocal

rem 用法：push_with_token.bat <YOUR_GITHUB_PERSONAL_ACCESS_TOKEN>
rem 令牌需要 repo（或 contents:write）权限。令牌仅在本次命令中使用，不会写入仓库文件。

if "%~1"=="" (
    echo 用法: push_with_token.bat ^<GitHub_PAT^>
    echo 请先到 https://github.com/settings/tokens 生成带 repo 权限的令牌。
    exit /b 1
)

set "TOKEN=%~1"
set "REPO_URL=https://%TOKEN%@github.com/123chenyunzhu/21-magic-card.git"

cd /d "%~dp0"
git remote set-url origin "%REPO_URL%"
git push -u origin main
set "RC=%ERRORLEVEL%"

rem 推送后把远端地址恢复为不含令牌的公开地址
git remote set-url origin https://github.com/123chenyunzhu/21-magic-card.git

if "%RC%"=="0" (
    echo PUSH_OK
) else (
    echo PUSH_FAILED code=%RC%
)
endlocal & exit /b %RC%
