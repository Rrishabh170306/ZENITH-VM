@echo off
echo Cleaning Zenith VM project...

REM Remove build artifacts
if exist *.o (
    echo Removing object files...
    del *.o
)

REM Remove bytecode files (they can be regenerated)
if exist *.vm (
    echo Removing bytecode files...
    del *.vm
)

REM Remove executables (optional - uncomment if you want to remove them too)
REM if exist *.exe (
REM     echo Removing executables...
REM     del *.exe
REM )

echo.
echo Cleanup complete!
echo.
echo Kept files:
echo - Source code (*.c, *.h)
echo - Assembly programs (*.asm)
echo - Build scripts (*.bat, Makefile)
echo - Documentation (README.md)
echo.
echo To rebuild: run build.bat