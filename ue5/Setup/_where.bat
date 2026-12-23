@echo off
set "UE="
for %%D in ("%USERPROFILE%\Epic Games\UE_5.9" "C:\Program Files\Epic Games\UE_5.9" "D:\Epic Games\UE_5.9" "D:\Program Files\Epic Games\UE_5.9") do if exist "%%~D\Engine\Build\BatchFiles\Build.bat" set "UE=%%~D"
for %%P in ("%~dp0..") do set "PROJ=%%~fP"
if not defined UE echo Unreal Engine 5.9 was not found.
if not exist "%PROJ%\Saved" mkdir "%PROJ%\Saved"
