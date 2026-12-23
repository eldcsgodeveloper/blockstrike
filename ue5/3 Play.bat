@echo off
call "%~dp0Setup\_where.bat"
if not defined UE pause & exit /b 1
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%\BlockStrikeUE.uproject" -game -fullscreen -nosplash
