@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem ============================================================
rem Tekken 8 Access v1.8.106-preview - SINGLE dinput8.dll
rem Auto-detect Visual Studio / Build Tools and configure x64 MSVC
rem ============================================================

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSINSTALL="

rem If cl.exe already works, use the current environment.
where cl.exe >nul 2>nul
if not errorlevel 1 goto :have_msvc

rem First choice: vswhere.
if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
)

if defined VSINSTALL (
    if exist "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" (
        echo Found Visual Studio:
        echo   %VSINSTALL%
        echo Configuring MSVC x64...
        call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
        goto :check_msvc
    )
)

rem Fallbacks for typical Visual Studio 2026 locations.
for %%E in (Community Professional Enterprise BuildTools) do (
    if exist "%ProgramFiles%\Microsoft Visual Studio\18\%%E\Common7\Tools\VsDevCmd.bat" (
        echo Found Visual Studio 18 %%E.
        call "%ProgramFiles%\Microsoft Visual Studio\18\%%E\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
        goto :check_msvc
    )
    if exist "%ProgramFiles%\Microsoft Visual Studio\2026\%%E\Common7\Tools\VsDevCmd.bat" (
        echo Found Visual Studio 2026 %%E.
        call "%ProgramFiles%\Microsoft Visual Studio\2026\%%E\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
        goto :check_msvc
    )
    if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\18\%%E\Common7\Tools\VsDevCmd.bat" (
        echo Found Visual Studio 18 %%E.
        call "%ProgramFiles(x86)%\Microsoft Visual Studio\18\%%E\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
        goto :check_msvc
    )
    if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2026\%%E\Common7\Tools\VsDevCmd.bat" (
        echo Found Visual Studio 2026 %%E.
        call "%ProgramFiles(x86)%\Microsoft Visual Studio\2026\%%E\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
        goto :check_msvc
    )
)

echo.
echo ERROR: Visual Studio C++ x64 tools were not found.
echo Install Desktop development with C++, MSVC x64/x86 build tools and Windows SDK.
pause
exit /b 1

:check_msvc
where cl.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: Visual Studio was found, but cl.exe is still unavailable.
    pause
    exit /b 1
)

:have_msvc
where link.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: link.exe not found.
    pause
    exit /b 1
)
where rc.exe >nul 2>nul
if errorlevel 1 (
    echo ERROR: rc.exe not found. Install Windows SDK in Visual Studio Installer.
    pause
    exit /b 1
)

if exist obj rmdir /s /q obj
if exist bin rmdir /s /q bin
if exist release rmdir /s /q release
mkdir obj
mkdir bin

set "CFLAGS=/nologo /c /O2 /MT /GS- /GR- /DUNICODE /D_UNICODE"

echo.
echo ============================================================
echo Tekken 8 Access v1.8.106-preview - SINGLE dinput8.dll
echo ============================================================
echo.

echo [1/5] Compiling dinput8 proxy...
cl.exe %CFLAGS% src\dinput8.cpp /Fo:obj\dinput8.obj
if errorlevel 1 goto :fail

echo [2/5] Compiling accessibility bridge...
cl.exe %CFLAGS% src\Tekken8Accessibility.cpp /Fo:obj\Tekken8Accessibility.obj
if errorlevel 1 goto :fail

echo [3/5] Compiling integrated UI reader...
cl.exe %CFLAGS% src\Tekken8UIReader.cpp /Fo:obj\Tekken8UIReader.obj
if errorlevel 1 goto :fail

echo [4/5] Embedding game localization table...
rc.exe /nologo /fo obj\Tekken8AccessResources.res Tekken8AccessResources.rc
if errorlevel 1 goto :fail

echo [5/5] Linking ONE dinput8.dll...
link.exe /NOLOGO /DLL /DEF:dinput8.def /OUT:bin\dinput8.dll obj\dinput8.obj obj\Tekken8Accessibility.obj obj\Tekken8UIReader.obj obj\Tekken8AccessResources.res kernel32.lib
if errorlevel 1 goto :fail

echo.
echo Verifying DirectInput8 export...
where dumpbin.exe >nul 2>nul
if not errorlevel 1 (
    dumpbin.exe /exports bin\dinput8.dll | findstr /c:"DirectInput8Create" >nul
    if errorlevel 1 (
        echo ERROR: DirectInput8Create export is missing.
        goto :fail
    )
)

echo.
echo Verifying single-DLL layout...
if exist bin\Tekken8Accessibility.dll goto :badlayout
if exist bin\Tekken8UIReader.dll goto :badlayout
mkdir release
copy /y bin\dinput8.dll release\dinput8.dll >nul
if errorlevel 1 goto :fail
set "RELEASECOUNT=0"
for /f %%N in ('dir /b /a-d release 2^>nul ^| find /c /v ""') do set "RELEASECOUNT=%%N"
if not "%RELEASECOUNT%"=="1" (
    echo ERROR: release must contain exactly one mod file.
    goto :fail
)

echo.
echo ============================================================
echo SUCCESS - POLARIS EXACT EVENTS
echo ============================================================
echo.
echo Copy this mod file:
echo   %CD%\release\dinput8.dll
echo.
echo NVDA Controller Client or Tolk may remain separate.
echo Tekken8Accessibility.dat is embedded in dinput8.dll; no external .dat is required.
echo No Tekken8Accessibility.ini is required.
echo No separate Tekken8Accessibility.dll.
echo No separate Tekken8UIReader.dll.
echo No global UObject/FName scanning is used; downloaded ghosts resolve only the validated current widget class.
echo.
pause
exit /b 0

:badlayout
echo.
echo ERROR: separate mod DLL detected. Release layout is invalid.
pause
exit /b 3

:fail
echo.
echo ============================================================
echo BUILD FAILED
echo ============================================================
echo.
pause
exit /b 1
