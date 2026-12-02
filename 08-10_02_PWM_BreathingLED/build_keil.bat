@echo off
chcp 936 >nul
setlocal
set "UV4=D:\keil\UV4\UV4.exe"
set "PROJ=%~dp0MDK-ARM\Lab3_PWM_Light.uvprojx"
set "LOG=%~dp0MDK-ARM\build.log"

if not exist "%UV4%" (
    echo [错误] 找不到 Keil UV4.exe，请确认路径：%UV4%
    pause
    exit /b 1
)

echo 正在编译 %PROJ%
start /wait "" "%UV4%" -j0 -b "%PROJ%" -o "%LOG%"

if not exist "%LOG%" (
    echo [错误] 没有生成编译日志，UV4 可能没正常启动
    pause
    exit /b 1
)

findstr /C:"Error(s)" "%LOG%"
echo.
echo 日志：%LOG%
pause
