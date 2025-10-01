@echo off
setlocal enabledelayedexpansion

REM Build script with options
set BUILD_TYPE=release
set VERBOSE=0
set CLEAN=0

REM Parse command line arguments
:parse_args
if "%1"=="" goto build_start
if "%1"=="debug" set BUILD_TYPE=debug
if "%1"=="release" set BUILD_TYPE=release
if "%1"=="clean" set CLEAN=1
if "%1"=="verbose" set VERBOSE=1
if "%1"=="-v" set VERBOSE=1
if "%1"=="-h" goto show_help
if "%1"=="help" goto show_help
shift
goto parse_args

:show_help
echo Usage: build.bat [options]
echo Options:
echo   debug     - Build with debug symbols
echo   release   - Build optimized (default)
echo   clean     - Clean before building
echo   verbose   - Verbose output
echo   help      - Show this help
exit /b 0

:build_start
echo Building Zenith Virtual Machine (%BUILD_TYPE% mode)...

REM Clean if requested
if %CLEAN%==1 (
    echo Cleaning previous builds...
    if exist *.o del *.o
    if exist *.exe del *.exe
)

REM Set compiler flags based on build type
if "%BUILD_TYPE%"=="debug" (
    set CFLAGS=-Wall -Wextra -std=c99 -g -O0 -DDEBUG
) else (
    set CFLAGS=-Wall -Wextra -std=c99 -O2 -DNDEBUG
)

if %VERBOSE%==1 echo Compiler flags: !CFLAGS!

REM Compile source files
set SOURCE_FILES=vm.c main.c assembler.c assembler_main.c
for %%f in (%SOURCE_FILES%) do (
    if %VERBOSE%==1 echo Compiling %%f with flags: !CFLAGS!
    gcc !CFLAGS! -c %%f
    if errorlevel 1 (
        echo Failed to compile %%f
        exit /b 1
    )
    if %VERBOSE%==1 echo Successfully compiled %%f
)

REM Link executables
echo Linking executables...
gcc vm.o main.o assembler.o -o vm.exe
if errorlevel 1 goto link_error

gcc vm.o assembler.o assembler_main.o -o assembler.exe
if errorlevel 1 goto link_error

echo Build successful!
echo Created: vm.exe and assembler.exe
if "%BUILD_TYPE%"=="debug" echo Debug symbols included
goto end

:link_error
echo Linking failed!
exit /b 1

:end
if %VERBOSE%==1 (
    echo Build completed at %TIME%
    dir *.exe
)