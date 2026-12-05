@echo off
setlocal
cd /d "%~dp0"
where node >nul 2>&1
if errorlevel 1 (
  echo Node.js is required. Use the Node.js installation already on your PC.
  pause
  exit /b 1
)
node "%~dp0server.cjs"
if errorlevel 1 pause
