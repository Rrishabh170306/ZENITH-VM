@echo off
echo Building Zenith Virtual Machine...

REM Clean previous builds
if exist *.o del *.o
if exist zenith.exe del zenith.exe
if exist zenith-asm.exe del zenith-asm.exe

REM Compile object files
echo Compiling vm.c...
gcc -Wall -Wextra -std=c99 -g -O2 -c vm.c -o vm.o
if errorlevel 1 goto error

echo Compiling main.c...
gcc -Wall -Wextra -std=c99 -g -O2 -c main.c -o main.o
if errorlevel 1 goto error

echo Compiling assembler.c...
gcc -Wall -Wextra -std=c99 -g -O2 -c assembler.c -o assembler.o
if errorlevel 1 goto error

echo Compiling assembler_main.c...
gcc -Wall -Wextra -std=c99 -g -O2 -c assembler_main.c -o assembler_main.o
if errorlevel 1 goto error

REM Link executables
echo Linking Zenith VM executable...
gcc vm.o main.o assembler.o -o zenith.exe
if errorlevel 1 goto error

echo Linking Zenith assembler executable...
gcc vm.o assembler.o assembler_main.o -o zenith-asm.exe
if errorlevel 1 goto error

echo Build successful!
echo Created: zenith.exe and zenith-asm.exe
goto end

:error
echo Build failed!
exit /b 1

:end