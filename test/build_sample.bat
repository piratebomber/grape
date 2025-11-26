@echo off
echo Building sample Windows executable for Grape testing...

gcc -o sample_program.exe sample_program.c

if %errorlevel% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo Build successful! sample_program.exe created.
echo You can now load this file in the Grape iOS app.
pause