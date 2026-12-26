@echo off
rem Plays the packed game by itself and leaves pictures and a log. packed_tour.txt says what to look at; a fresh folder each time, so shaders start cold as on a new PC
call "%~dp0_where.bat"
del "%PROJ%\Saved\packed_result.txt" 2>nul
rmdir /s /q "%PROJ%\Saved\PackedNew" 2>nul
set "TOUR=dunes-intro,dunes@,dunes!,dunes-case,dunes$"
if exist "%PROJ%\Setup\packed_tour.txt" set /p TOUR=<"%PROJ%\Setup\packed_tour.txt"
start "" /wait "%PROJ%\ForFriend\Windows\BlockStrike.exe" -windowed -ResX=1600 -ResY=900 -BSShots -BSMaps=%TOUR% -nosplash -userdir="%PROJ%\Saved\PackedNew"
echo code %ERRORLEVEL% > "%PROJ%\Saved\packed_result.txt"
