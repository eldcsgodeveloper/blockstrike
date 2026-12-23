@echo off
title Block Strike UE5 - online test
call "%~dp0_where.bat"
if not defined UE pause & exit /b 1
echo Two copies of the game open side by side, play each other for two minutes and close by themselves.
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%\BlockStrikeUE.uproject" -game -windowed -ResX=900 -ResY=506 -WinX=20 -WinY=60 -BSNet=host -nosplash -abslog="%PROJ%\Saved\net_host.txt"
timeout /t 12 /nobreak >nul
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%\BlockStrikeUE.uproject" -game -windowed -ResX=900 -ResY=506 -WinX=960 -WinY=60 -BSNet=join -nosplash -abslog="%PROJ%\Saved\net_join.txt"
