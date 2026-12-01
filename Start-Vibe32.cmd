@echo off
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0UsbBridge.ps1"
if errorlevel 1 pause