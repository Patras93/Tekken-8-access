@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
if not exist test-output mkdir test-output
cl.exe /nologo /O2 /MT /GR- /DUNICODE /D_UNICODE tests\extended_text_tests.cpp /Fo:test-output\tests.obj /Fe:test-output\extended_text_tests.exe /link kernel32.lib
if errorlevel 1 exit /b 1
test-output\extended_text_tests.exe
