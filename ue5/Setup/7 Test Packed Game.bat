@echo off
rem Plays the packed game by itself for a minute and leaves pictures and a log
call "%~dp0_where.bat"
del "%PROJ%\Saved\packed_result.txt" 2>nul
start "" /wait "%PROJ%\ForFriend\Windows\BlockStrike.exe" -windowed -ResX=1600 -ResY=900 -BSShots -BSMaps=dunes_scars,harbor_night -nosplash -abslog="%PROJ%\Saved\packed_log.txt"
echo code %ERRORLEVEL% > "%PROJ%\Saved\packed_result.txt"
