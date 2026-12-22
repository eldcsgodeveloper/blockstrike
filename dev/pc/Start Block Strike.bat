@echo off
rem Starts Block Strike and keeps this window open if anything goes wrong.
cd /d "%~dp0"
echo Starting Block Strike...
"%~dp0BlockStrike.exe" 2> "%~dp0launch-error.txt"
set CODE=%ERRORLEVEL%
if not "%CODE%"=="0" (
  echo.
  echo Block Strike stopped with code %CODE%.
  type "%~dp0launch-error.txt"
  >> "%~dp0launch-error.txt" echo Exit code %CODE%
  echo.
  echo The details are saved in launch-error.txt and BlockStrike-log.txt in this folder.
  pause
)
