@echo off
rem Plays the packed game by itself for a minute and leaves pictures and a log
call "%~dp0_where.bat"
del "%PROJ%\Saved\packed_result.txt" 2>nul
start "" /wait "%PROJ%\ForFriend\Windows\BlockStrike.exe" -windowed -ResX=1600 -ResY=900 -BSShots -BSMaps=dunes-intro,harbor_night -nosplash -userdir="%PROJ%\Saved\Packed"
echo code %ERRORLEVEL% > "%PROJ%\Saved\packed_result.txt"
