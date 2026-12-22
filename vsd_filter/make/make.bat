:@echo off

set make_dir=%~dp0
set QJS_Platform=%1
set QJS_Configulation=%2

pushd ..\src

: ****************************************************************************
: *** build vsd_filter file

set path=c:\cygwin64\bin;c:\cygwin\bin;C:\strawberry\c\bin;C:\strawberry\perl\site\bin;C:\strawberry\perl\bin;%PATH%

if exist c:\cygwin64\bin\ (
	echo cygwin64 detected
	c:\cygwin64\bin\make.exe
) else if exist c:\cygwin\bin\ (
	echo cygwin detected
	c:\cygwin\bin\make.exe
) else (
	echo cygwin not detected
	
	perl %make_dir%\make_js_func.pl ScriptIF.cpp
	perl %make_dir%\set_git_version.pl rev_num.h
)

: ****************************************************************************
: *** build quickjs-ng

cd ..\quickjs
if exist build_%QJS_Platform%\%QJS_Configulation%\qjs-libc.lib exit /b 0

echo === Building quickjs %QJS_Platform% %QJS_Configulation% ===

setlocal EnableDelayedExpansion

set "GENERATOR=Visual Studio 17 2022"

if not defined VSCMD_VER (
	for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"

	if not defined VSINSTALL (
		echo Visual Studio not found.
		exit /b 1
	)

	call "!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat"
	if errorlevel 1 exit /b 1
)

rem Debug=/MDd, Release=/MD
cmake -S . -B build_%QJS_Platform% ^
	-G "%GENERATOR%" ^
	-A %QJS_Platform% ^
	-DCMAKE_MSVC_RUNTIME_LIBRARY="MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
if errorlevel 1 exit /b 1

cmake --build build_%QJS_Platform% --config %QJS_Configulation% --parallel
if errorlevel 1 exit /b 1

endlocal
popd
