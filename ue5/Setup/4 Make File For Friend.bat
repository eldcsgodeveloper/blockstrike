@echo off
title Scarline - file for a friend
call "%~dp0_where.bat"
if not defined UE pause & exit /b 1
set "OUT=%PROJ%\ForFriend"
if exist "%PROJ%\Setup\keep_old.txt" (
  echo Keeping the last version for the update test...
  robocopy "%OUT%\Windows" "%PROJ%\UpdateTest" /MIR /XF *.pdb Manifest_*.txt >nul
  del "%PROJ%\Setup\keep_old.txt"
)
echo Packaging the game. The first time can take an hour, so leave it running.
call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJ%\BlockStrikeUE.uproject" -noP4 -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -archive -archivedirectory="%OUT%" -unattended > "%PROJ%\Saved\package_log.txt" 2>&1
if errorlevel 1 (
  echo.
  echo It didn't finish. Tell Claude "packaging failed": the log is saved.
  if not defined BSCHAIN pause
  exit /b 1
)
copy /y "%OUT%\Windows\BlockStrike.exe" "%OUT%\Windows\Scarline.exe" >nul
echo Adding the Epic keys and working out the update...
if not exist "%OUT%\Windows\BlockStrikeUE\Content\Online" mkdir "%OUT%\Windows\BlockStrikeUE\Content\Online"
copy /y "%PROJ%\Content\Online\EpicKeys.ini" "%OUT%\Windows\BlockStrikeUE\Content\Online\epic.key" >nul
rmdir /s /q "%OUT%\Windows\Update" 2>nul
del "%PROJ%\Saved\release.txt" 2>nul
"%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJ%\BlockStrikeUE.uproject" -run=BSRelease -unattended -nosplash -abslog="%PROJ%\Saved\release_log.txt" >nul 2>&1
findstr /c:"Failed to compile Material" "%PROJ%\Saved\package_log.txt" > "%PROJ%\Saved\bad_materials.txt" && echo Some materials failed. Tell Claude "bad materials".
if not exist "%PROJ%\Saved\release.txt" echo The update could not be made. Tell Claude "release failed".
echo Zipping...
del "%OUT%\BlockStrike.zip" "%OUT%\Scarline.zip" 2>nul
pushd "%OUT%"
tar -a -c -f Scarline.zip --exclude "*.pdb" --exclude "Manifest_*.txt" Windows
popd
echo.
echo Done: %OUT%\Scarline.zip
if defined BSCHAIN exit /b 0
explorer "%OUT%"
pause
