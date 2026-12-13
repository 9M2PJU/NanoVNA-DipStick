@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title DipStick for the H4: go back to your backup
echo.
echo   This puts the backup made by install.bat back on your 4" NanoVNA-H4,
echo   exactly as it was before.
echo.
if not exist "dfu-util.exe" (
  echo   dfu-util.exe is missing from this folder.
  goto :end
)
set "N=0"
for %%F in (h4-backup-*.bin) do (
  set /a N+=1
  set "B!N!=%%F"
  echo     !N!  %%F
)
if "%N%"=="0" (
  echo   No backup ^(h4-backup-....bin^) found in this folder.
  goto :end
)
echo.
set "PICK=1"
if not "%N%"=="1" set /p "PICK=  Which backup? Type its number and press Enter: "
set "BACKUP=!B%PICK%!"
if not defined BACKUP (
  echo   No backup with that number.
  goto :end
)
for %%A in ("%BACKUP%") do set "BSIZE=%%~zA"
if not "%BSIZE%"=="262144" (
  echo   %BACKUP% is not a whole backup ^(%BSIZE% bytes, not 262,144^). Not using it.
  goto :end
)
echo.
echo   Put the H4 in update mode: switch it off, hold the jog button in,
echo   switch it on, and plug it in.
echo.
pause
dfu-util.exe -d 0483:df11 -a 0 -s 0x08000000:leave -D "%BACKUP%" > "%TEMP%\dipstick_restore.txt" 2>&1
findstr /c:"File downloaded successfully" "%TEMP%\dipstick_restore.txt" >nul
if errorlevel 1 (
  echo.
  echo   It did not finish. What dfu-util said:
  type "%TEMP%\dipstick_restore.txt"
  echo.
  echo   Check the H4 is in update mode and try again. Help:
  echo     https://github.com/HamRadioDude/NanoVNA-DipStick/issues
  goto :end
)
echo.
echo   Done. Your H4 is back as it was before. It restarts by itself.
:end
echo.
pause
endlocal
