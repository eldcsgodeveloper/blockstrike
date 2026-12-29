@echo off
title Block Strike UE5 - build
call "%~dp0_where.bat"
if not defined UE pause & exit /b 1
del "%PROJ%\Saved\build_result.txt" 2>nul
set "TARF=-xf"
if defined BSCHAIN set "TARF=-xmf"
for %%Z in ("%PROJ%\Setup\Parts\*.zip") do (
  echo Unpacking %%~nZ...
  tar %TARF% "%%~fZ" -C "%PROJ%" && del "%%~fZ"
)
echo [1/3] Compiling the game code. The first time takes several minutes.
call "%UE%\Engine\Build\BatchFiles\Build.bat" BlockStrikeEditor Win64 Development -Project="%PROJ%\BlockStrikeUE.uproject" -WaitMutex -NoUBA -UBANoDetour -UBARootDir="%PROJ%\Saved\UBA" > "%PROJ%\Saved\build_log.txt" 2>&1
if errorlevel 1 (
  echo compile failed> "%PROJ%\Saved\build_result.txt"
  echo.
  echo It didn't compile. Tell Claude "build failed": the log is saved where Claude can read it.
  if not defined BSCHAIN timeout /t 6
  exit /b 1
)
if exist "%PROJ%\Setup\rebuild_map.txt" goto map
if exist "%PROJ%\Content\BS\Maps\Arena.umap" goto shots
:map
echo [2/3] Building the map. Unreal opens, works for a while and closes by itself.
"%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%\BlockStrikeUE.uproject" -ExecutePythonScript="%PROJ%\Setup\build_map.py" -nosplash -unattended -log -abslog="%PROJ%\Saved\import_log.txt"
del "%PROJ%\Setup\rebuild_map.txt" 2>nul
:shots
if defined BSCHAIN echo done> "%PROJ%\Saved\build_result.txt" & exit /b 0
set "TOUR=harbor_night"
if exist "%PROJ%\Setup\tour.txt" set /p TOUR=<"%PROJ%\Setup\tour.txt"
echo [3/3] Taking test pictures for Claude. The game opens and closes by itself.
"%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%\BlockStrikeUE.uproject" -game -windowed -ResX=1600 -ResY=900 -BSShots -BSMaps=%TOUR% -nosplash -abslog="%PROJ%\Saved\shots_log.txt"
echo done> "%PROJ%\Saved\build_result.txt"
echo.
echo Done. Tell Claude "built". To play, use 3 Play.
timeout /t 8
