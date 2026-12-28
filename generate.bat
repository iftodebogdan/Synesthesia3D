@echo off
rem Writes the solution for Visual Studio. Run it again after adding, moving or deleting files.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0sharpmake\generate.ps1" "%~dp0Synesthesia3DSolution.sharpmake.cs" %*
if errorlevel 1 (
    pause
    exit /b 1
)
