@echo off
title Block Strike UE5 - file for a friend
call "%~dp0_where.bat"
if not defined UE pause & exit /b 1
set "OUT=%PROJ%\ForFriend"
echo Packaging the game. The first time can take an hour, so leave it running.
call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJ%\BlockStrikeUE.uproject" -noP4 -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -archive -archivedirectory="%OUT%" -unattended > "%PROJ%\Saved\package_log.txt" 2>&1
if errorlevel 1 (
  echo.
  echo It didn't finish. Tell Claude "packaging failed": the log is saved.
  pause & exit /b 1
)
echo Zipping...
del "%OUT%\BlockStrike.zip" 2>nul
pushd "%OUT%"
tar -a -c -f BlockStrike.zip --exclude "*.pdb" --exclude "Manifest_*.txt" Windows
popd
echo.
echo Done: %OUT%\BlockStrike.zip
explorer "%OUT%"
pause
