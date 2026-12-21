@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT for /f "tokens=2,*" %%a in ('reg query "HKCU\Software\Epic Games\Unreal Engine\Builds" /v 5.9 2^>nul') do set "UE_ROOT=%%b"
if not defined UE_ROOT set "UE_ROOT=F:\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" (
 echo Set UE_ROOT to the Unreal Engine 5.9 folder.
 pause
 exit /b 1
)
if not exist "Binaries\Win64\UnrealEditor-Dam.dll" (
 call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" DamEditor Win64 Development -Project="%~dp0Dam.uproject" -WaitMutex
 if errorlevel 1 (
  pause
  exit /b 1
 )
)
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Dam.uproject" -game -dx11 -windowed -ResX=1280 -ResY=720
