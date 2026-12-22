:@echo off
: -*- tab-width: 4 -*-

cd %~dp0

for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
	call "%%i\VC\Auxiliary\Build\vcvars32.bat"
)

set path=c:\cygwin64\bin;c:\cygwin\bin;C:\strawberry\c\bin;C:\strawberry\perl\site\bin;C:\strawberry\perl\bin;C:\ProgramData\chocolatey\lib\zip\tools;%PATH%

msbuild vsd_filter.sln /p:Configuration=Release /p:Platform=Win32 /t:vsd_filter
if errorlevel 1 exit /b %errorlevel%
msbuild vsd_filter.sln /p:Configuration=Release /p:Platform=Win32 /t:vsd_filter_avs
if errorlevel 1 exit /b %errorlevel%
msbuild vsd_filter.sln /p:Configuration=Release /p:Platform=x64 /t:vsd_filter_avs
if errorlevel 1 exit /b %errorlevel%

set LANG=ja_JP.UTF-8

:release

setlocal EnableDelayedExpansion

for /f "tokens=3" %%r in ( src\rev_num.h ) do (
	set rev=%%r
)

rmdir /s/q release_work
mkdir release_work

pushd release_work
	mkdir aviutl
	mkdir avisynth_x86
	mkdir avisynth_x64
	
	: dll コピー
	copy ..\vsd_filter\Win32\Release\vsd_filter.dll aviutl\vsd_filter_gps.auf
	copy ..\vsd_filter_avs\Win32\Release\vsd_filter_avs.dll avisynth_x86
	copy ..\vsd_filter_avs\x64\Release\vsd_filter_avs.dll avisynth_x64
	
	pushd aviutl
		: plugin コピー，ファイル整理
		xcopy /e/i/y ..\..\vsd_plugins vsd_plugins
		
		pushd vsd_plugins
			rmdir /s/q gallery
			move _user_config.js.sample _user_config.js
		popd
	popd
	
	robocopy aviutl\vsd_plugins avisynth_x86\vsd_plugins /s
	robocopy aviutl\vsd_plugins avisynth_x64\vsd_plugins /s
	
	: ライセンスファイルコピー
	copy ..\..\LICENSE .
	robocopy .. LICENSES *LICENSE* gpl.txt /S /XD release_work
	
	: zip 作成
	7z a -tzip -mx=9 ../vsd_filter_%rev%.zip *
	if errorlevel 1 exit /b %errorlevel%
popd

if not exist c:\cygwin exit /b 0

if "%APPVEYOR%"=="" pause

rmdir /s/q release_work
