@echo off
rem Needs Visual Studio or its Build Tools, with the C++ workload
rem   build.bat          builds everything
rem   build.bat check    another build, that stops at each wrong memory access, and runs all tests with it
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio Build Tools not found & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if "%1"=="check" goto check
cmake -S "%~dp0." -B "%~dp0build" -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build "%~dp0build" || exit /b 1
exit /b 0

:check
cmake -S "%~dp0." -B "%~dp0build_check" -G Ninja -DCMAKE_BUILD_TYPE=Release -DSANITIZE=ON || exit /b 1
cmake --build "%~dp0build_check" || exit /b 1
if not exist "%~dp0build_check\pictures" mkdir "%~dp0build_check\pictures"
cd /d "%~dp0.."
"%~dp0build_check\module_tests.exe" || exit /b 1
"%~dp0build_check\update_tests.exe" || exit /b 1
"%~dp0build_check\usb_tests.exe" || exit /b 1
"%~dp0build_check\connection_tests.exe" || exit /b 1
"%~dp0build_check\control_tests.exe" || exit /b 1
"%~dp0build_check\simulator.exe" --test "%~dp0build_check\pictures" || exit /b 1
"%~dp0build_check\simulator.exe" --personas 1 || exit /b 1
