@echo off
setlocal enabledelayedexpansion

echo Testing Zenith Virtual Machine...

REM Check if executables exist
if not exist zenith.exe (
    echo Error: zenith.exe not found. Run build.bat first.
    exit /b 1
)

if not exist zenith-asm.exe (
    echo Error: zenith-asm.exe not found. Run build.bat first.
    exit /b 1
)

REM Test programs and expected outputs
set TEST_COUNT=0
set PASS_COUNT=0

REM Test 1: Arithmetic
echo.
echo [Test 1] Arithmetic test...
set /a TEST_COUNT+=1
.\zenith-asm.exe test_arithmetic.asm >nul 2>&1
if errorlevel 1 (
    echo FAIL: Assembly failed
    goto test2
)

REM Run VM and capture output, filter out header lines
.\zenith.exe test_arithmetic.vm > temp_output.txt 2>&1
for /f "skip=2 tokens=*" %%i in (temp_output.txt) do (
    set OUTPUT=%%i
    goto check_arithmetic
)

:check_arithmetic
if "!OUTPUT!"=="25" (
    echo PASS: Expected 25, got !OUTPUT!
    set /a PASS_COUNT+=1
) else (
    echo FAIL: Expected 25, got '!OUTPUT!'
)

:test2
REM Test 2: Simple program
echo [Test 2] Simple test...
set /a TEST_COUNT+=1
.\zenith-asm.exe simple.asm >nul 2>&1
if errorlevel 1 (
    echo FAIL: Assembly failed
    goto test3
)

.\zenith.exe simple.vm >nul 2>&1
if errorlevel 1 (
    echo FAIL: VM execution failed
) else (
    echo PASS: Simple program executed successfully
    set /a PASS_COUNT+=1
)

:test3
REM Test 3: Memory operations
echo [Test 3] Memory operations test...
set /a TEST_COUNT+=1
.\zenith-asm.exe test_memory.asm >nul 2>&1
if errorlevel 1 (
    echo FAIL: Assembly failed
    goto results
)

REM Run VM and capture output, filter out header lines
.\zenith.exe test_memory.vm > temp_output.txt 2>&1
for /f "skip=2 tokens=*" %%i in (temp_output.txt) do (
    set OUTPUT=%%i
    goto check_memory
)

:check_memory
if "!OUTPUT!"=="142" (
    echo PASS: Expected 142, got !OUTPUT!
    set /a PASS_COUNT+=1
) else (
    echo FAIL: Expected 142, got '!OUTPUT!'
)

:results
REM Clean up temp file
if exist temp_output.txt del temp_output.txt

echo.
echo Test Results: !PASS_COUNT!/!TEST_COUNT! tests passed

if !PASS_COUNT! equ !TEST_COUNT! (
    echo All tests PASSED!
    exit /b 0
) else (
    echo Some tests FAILED!
    exit /b 1
)