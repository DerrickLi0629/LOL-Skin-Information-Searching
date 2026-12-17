@echo off
setlocal
cd /d "%~dp0"
python -B build.py --mingw %*
if errorlevel 1 exit /b 1
echo Build complete.
