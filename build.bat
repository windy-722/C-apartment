@echo off
chcp 65001 >nul
gcc -std=c11 -Wall -Wextra -O2 -o sms.exe main.c storage.c student.c ui.c query.c report.c
if errorlevel 1 (
  echo BUILD FAILED
  pause
  exit /b 1
)
echo BUILD OK. Starting...
sms.exe

