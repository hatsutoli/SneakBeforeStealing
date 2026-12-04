@echo off
setlocal
rem Run from an x64 Visual Studio developer command prompt.
rem Pin COMMONLIB_SOURCE to alandtse NG commit 7a60f4de794095d7b0f8928d1b930a52e9a7da83.
rem COMMONLIB_PREBUILT_LIB must be a matching SE+AE Release /MD static build.
if not defined COMMONLIB_SOURCE exit /b 2
if not defined COMMONLIB_PREBUILT_LIB exit /b 2
if not defined DEPENDENCY_PREFIX exit /b 2
pushd "%~dp0"
if not exist build-msvc mkdir build-msvc
set "SBS_SOURCE=src/main.cpp"
set "SBS_TARGET=SneakBeforeStealing"
set "SBS_LINK_KIND=/DLL"
if /I "%~1"=="test" goto test_settings
goto build
:test_settings
set "SBS_SOURCE=tests.cpp"
set "SBS_TARGET=SBSRegressionTests"
set "SBS_LINK_KIND=/SUBSYSTEM:CONSOLE"
:build
cl /nologo /c /std:c++latest /MD /O2 /EHsc /Zc:preprocessor /permissive- /utf-8 /Zi /DENABLE_SKYRIM_SE=1 /DENABLE_SKYRIM_AE=1 /DHAS_SKYRIM_MULTI_TARGETING=1 /DSPDLOG_COMPILED_LIB /DSPDLOG_FMT_EXTERNAL /DWINVER=0x0601 /D_WIN32_WINNT=0x0601 /DUSING_XINPUT /I"%COMMONLIB_SOURCE%/include" /I"%DEPENDENCY_PREFIX%/include" /I"%DEPENDENCY_PREFIX%/include/directxtk" /Fo"build-msvc/%SBS_TARGET%.obj" /Fd"build-msvc/%SBS_TARGET%-compile.pdb" "%SBS_SOURCE%"
if errorlevel 1 exit /b 1
set "SBS_EXTENSION=dll"
if /I "%~1"=="test" set "SBS_EXTENSION=exe"
link /NOLOGO %SBS_LINK_KIND% /MACHINE:X64 /DEBUG /INCREMENTAL:NO /OUT:"build-msvc/%SBS_TARGET%.%SBS_EXTENSION%" /PDB:"build-msvc/%SBS_TARGET%.pdb" "build-msvc/%SBS_TARGET%.obj" "%COMMONLIB_PREBUILT_LIB%" "%DEPENDENCY_PREFIX%/lib/spdlog.lib" "%DEPENDENCY_PREFIX%/lib/fmt.lib" "%DEPENDENCY_PREFIX%/lib/DirectXTK.lib" advapi32.lib bcrypt.lib d3d11.lib d3dcompiler.lib dbghelp.lib dxgi.lib ole32.lib version.lib kernel32.lib user32.lib gdi32.lib shell32.lib oleaut32.lib uuid.lib comdlg32.lib
if errorlevel 1 exit /b 1
if /I "%~1"=="test" build-msvc\SBSRegressionTests.exe
if errorlevel 1 exit /b 1
popd
