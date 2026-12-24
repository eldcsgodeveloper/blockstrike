@echo off
title Block Strike UE5 - update test
rem Makes this version, makes the next one from Setup\Next, waits until Claude has put it on GitHub, then lets the older copy update itself.
call "%~dp0_where.bat"
set BSCHAIN=1
del "%PROJ%\Setup\published.txt" 2>nul
echo === The older version
call "%PROJ%\Setup\2 Build Game.bat" || goto bad
call "%PROJ%\Setup\4 Make File For Friend.bat" || goto bad
echo === The newer version
move /y "%PROJ%\Setup\Next\*.zip" "%PROJ%\Setup\Parts\" >nul || goto bad
echo 1> "%PROJ%\Setup\keep_old.txt"
call "%PROJ%\Setup\2 Build Game.bat" || goto bad
call "%PROJ%\Setup\4 Make File For Friend.bat" || goto bad
echo === Waiting for the update to be on GitHub
set N=0
:wait
if exist "%PROJ%\Setup\published.txt" goto run
set /a N+=1
if %N% gtr 720 goto bad
timeout /t 10 /nobreak >nul
goto wait
:run
start "" /d "%PROJ%\UpdateTest" "%PROJ%\UpdateTest\BlockStrike.exe" -BSUpdateNow
echo The test is running: the game opens, updates and opens again.
timeout /t 20
exit /b 0
:bad
echo Something failed. Tell Claude.
echo failed> "%PROJ%\Saved\chain.txt"
pause
