@echo off
setlocal enabledelayedexpansion

set "make_dir=%~dp0"
set "TARGET_Platform=%~1"
set "TARGET_Configulation=%~2"

if "%TARGET_Platform%"=="" (
	echo [ERROR] Platform is required ^(Win32 or x64^).
	exit /b 1
)
if "%TARGET_Configulation%"=="" (
	echo [ERROR] Configuration is required ^(Debug or Release^).
	exit /b 1
)

rem --- Configuration ³‹K‰»iRelase -> Release ‹zŽûj ---
set "CFG="
if /I "%TARGET_Configulation%"=="Debug" (
	set "CFG=Debug"
) else if /I "%TARGET_Configulation%"=="Release" (
	set "CFG=Release"
) else if /I "%TARGET_Configulation%"=="Relase" (
	set "CFG=Release"
) else (
	echo [ERROR] Unknown Configuration: %TARGET_Configulation%
	exit /b 1
)

if /I not "%TARGET_Platform%"=="Win32" if /I not "%TARGET_Platform%"=="x64" (
	echo [ERROR] Unknown Platform: %TARGET_Platform%
	exit /b 1
)

pushd "%make_dir%..\src" || exit /b 1

rem ****************************************************************************
rem *** build vsd_filter file
set "PATH=c:\cygwin64\bin;c:\cygwin\bin;C:\strawberry\c\bin;C:\strawberry\perl\site\bin;C:\strawberry\perl\bin;%PATH%"

if exist "c:\cygwin64\bin\" (
	echo cygwin64 detected
	"c:\cygwin64\bin\make.exe"
	if errorlevel 1 goto :fail
) else if exist "c:\cygwin\bin\" (
	echo cygwin detected
	"c:\cygwin\bin\make.exe"
	if errorlevel 1 goto :fail
) else (
	echo cygwin not detected
	perl "%make_dir%make_js_func.pl" ScriptIF.h
	if errorlevel 1 goto :fail
	perl "%make_dir%set_git_version.pl" rev_num.h
	if errorlevel 1 goto :fail
)

rem ****************************************************************************
rem *** ensure VS & CMake environment
call :ensure_build_env
if errorlevel 1 goto :fail

rem ****************************************************************************
rem *** build quickjs-ng
call :build_quickjs
if errorlevel 1 goto :fail

rem ****************************************************************************
rem *** build Blend2D
call :build_blend2d
if errorlevel 1 goto :fail

popd
exit /b 0

:fail
popd 2>nul
exit /b 1

rem ****************************************************************************
rem *** ensure VS & CMake environment
:ensure_build_env
if not defined VSCMD_VER (
	set "VSINSTALL="
	for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
		set "VSINSTALL=%%i"
	)
	if not defined VSINSTALL (
		echo [ERROR] Visual Studio not found.
		exit /b 1
	)
	if exist "!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat" (
		call "!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat" >nul
		if errorlevel 1 exit /b 1
	)
)

where cmake >nul 2>nul
if errorlevel 1 (
	set "CMAKE_CANDIDATE="
	for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -find Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe 2^>nul`) do (
		set "CMAKE_CANDIDATE=%%~dpi"
	)
	if defined CMAKE_CANDIDATE (
		set "PATH=!CMAKE_CANDIDATE!;!PATH!"
	)
)

where cmake >nul 2>nul
if errorlevel 1 (
	echo [ERROR] cmake not found in PATH or Visual Studio installation.
	exit /b 1
)
exit /b 0

rem ****************************************************************************
rem *** build quickjs-ng
:build_quickjs
pushd "%make_dir%..\quickjs" || exit /b 1
set "QJS_OUT=build_%TARGET_Platform%\%CFG%\qjs-libc.lib"
if not exist "%QJS_OUT%" (
	echo === Building quickjs %TARGET_Platform% %CFG% ===
	cmake -S . -B "build_%TARGET_Platform%" ^
		-G "Visual Studio 17 2022" ^
		-A "%TARGET_Platform%" ^
		-DCMAKE_MSVC_RUNTIME_LIBRARY="MultiThreaded$<$<CONFIG:Debug>:Debug>DLL" ^
		-DCMAKE_C_FLAGS="/wd4819" ^
		-DCMAKE_CXX_FLAGS="/wd4819"
	if errorlevel 1 (
		popd
		exit /b 1
	)
	cmake --build "build_%TARGET_Platform%" --config "%CFG%" --parallel
	if errorlevel 1 (
		popd
		exit /b 1
	)
)
popd
exit /b 0

rem ****************************************************************************
rem *** build Blend2D
:build_blend2d
pushd "%make_dir%..\blend2d" || exit /b 1

set "B2D_BUILD_DIR=build_%TARGET_Platform%\%CFG%"
set "B2D_OUT_DIR=%make_dir%..\blend2d\build_%TARGET_Platform%\%CFG%"
set "B2D_LIB=%B2D_OUT_DIR%\blend2d.lib"

if not exist "%B2D_LIB%" (
	echo === Building Blend2D %TARGET_Platform% %CFG% ===
	echo Platform : %TARGET_Platform%
	echo Config   : %CFG%
	echo BuildDir : %B2D_BUILD_DIR%
	echo OutDir   : %B2D_OUT_DIR%

	cmake -S . -B "%B2D_BUILD_DIR%" ^
		-G "Visual Studio 17 2022" ^
		-A "%TARGET_Platform%" ^
		-DBLEND2D_STATIC=ON ^
		-DCMAKE_MSVC_RUNTIME_LIBRARY="MultiThreaded$<$<CONFIG:Debug>:Debug>DLL" ^
		-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_DEBUG="%B2D_OUT_DIR%" ^
		-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE="%B2D_OUT_DIR%" ^
		-DCMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG="%B2D_OUT_DIR%" ^
		-DCMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE="%B2D_OUT_DIR%" ^
		-DCMAKE_C_FLAGS="/wd4819" ^
		-DCMAKE_CXX_FLAGS="/wd4819"
	if errorlevel 1 (
		popd
		exit /b 1
	)

	cmake --build "%B2D_BUILD_DIR%" --config "%CFG%" --parallel
	if errorlevel 1 (
		popd
		exit /b 1
	)
)

popd
exit /b 0

