@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title DipStick installer for the NanoVNA-H4
color 0F

echo.
echo  ==========================================================
echo   DipStick installer for the 4" NanoVNA-H4
echo  ==========================================================
echo.
echo   This puts DipStick on your NanoVNA-H4. It makes a backup
echo   of what is on it now first, so you can go back.
echo.
echo   For the 4" NanoVNA-H4 only. Not for the 2.8" NanoVNA-H.
echo.
echo   Free software with no warranty. You install it at your own risk.
echo.

if not exist "dfu-util.exe" (
  echo   dfu-util.exe is missing from this folder.
  echo   Unzip the whole kit into one folder and run install.bat from there.
  goto :end
)

rem ---- Which file -----------------------------------------------------------
set "FW="
for %%F in (NanoVNA-H4_*.bin) do set "FW=%%F"
if not defined FW (
  echo   No DipStick file for the H4 found in this folder.
  goto :end
)
echo   File: %FW%
echo.

rem ---- Update mode ----------------------------------------------------------
:connect
echo  ----------------------------------------------------------
echo   1. Switch the H4 off.
echo   2. Hold the jog button in ^(push it like a button^) and switch the H4 on.
echo      The screen stays dark ^(or blank white^). That is update mode.
echo   3. Plug the H4 into this computer with a USB cable that carries data.
echo  ----------------------------------------------------------
echo.
pause
echo.
echo   Looking for the H4...
dfu-util.exe -l > "%TEMP%\dipstick_list.txt" 2>&1
findstr /c:"0483:df11" "%TEMP%\dipstick_list.txt" >nul
if errorlevel 1 (
  echo.
  echo   The H4 was not found. Check, then try again:
  echo     - the screen is dark ^(update mode^): switch it off, hold the jog in, switch on
  echo     - the cable carries data ^(try another cable and another USB port^)
  echo.
  echo   If it still isn't found, Windows may need a driver for it. See
  echo   "If the H4 is not found" in README.txt ^(it uses a free tool called Zadig^).
  echo.
  choice /c YN /m "  Try again"
  if errorlevel 2 goto :end
  echo.
  goto :connect
)
findstr /i /c:"Cannot open" /c:"LIBUSB_ERROR" "%TEMP%\dipstick_list.txt" >nul
if not errorlevel 1 (
  echo.
  echo   The H4 was found, but Windows won't let this program talk to it.
  echo   It needs the WinUSB driver: see "If the H4 is not found" in README.txt.
  goto :end
)
rem ---- Is it really an H4? ---------------------------------------------------
rem The H4 and the 2.8 inch H look the same in update mode. dfu-util shows the
rem chip's flash layout: the H4 says 128*0002Kg, the 2.8 inch H 064*0002Kg.
findstr /c:"/0x08000000/064*" "%TEMP%\dipstick_list.txt" >nul
if not errorlevel 1 (
  echo.
  echo   This looks like a 2.8 inch NanoVNA-H, not a 4 inch NanoVNA-H4.
  echo   This file is for the H4 only and is too big for the 2.8 inch H.
  echo   Nothing was changed. The 2.8 inch H has its own kit, DipStick Lite.
  goto :end
)
findstr /c:"/0x08000000/128*" "%TEMP%\dipstick_list.txt" >nul
if errorlevel 1 (
  echo.
  echo   This does not look like the usual NanoVNA-H4. DipStick may not work on it.
  echo   What it reported:
  findstr /c:"0483:df11" "%TEMP%\dipstick_list.txt"
  echo.
  choice /c YN /m "  Carry on anyway"
  if errorlevel 2 goto :end
)
echo   Found it.
echo.

rem ---- Backup ---------------------------------------------------------------
for /f %%T in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "TS=%%T"
if not defined TS set "TS=%RANDOM%"
set "BACKUP=h4-backup-%TS%.bin"
echo   Step 1 of 2: backing up what is on the H4 now to %BACKUP%
dfu-util.exe -d 0483:df11 -a 0 -s 0x08000000:262144 -U "%BACKUP%" > "%TEMP%\dipstick_backup.txt" 2>&1
set "BSIZE=0"
if exist "%BACKUP%" for %%A in ("%BACKUP%") do set "BSIZE=%%~zA"
if not "%BSIZE%"=="262144" (
  echo.
  echo   The backup did not complete, so nothing was installed. Your H4 is unchanged.
  echo   What dfu-util said:
  type "%TEMP%\dipstick_backup.txt"
  goto :help
)
echo   Backup done ^(262,144 bytes^). Keep this file: it is how you go back,
echo   and it holds your old calibrations too.
echo.

rem ---- Install --------------------------------------------------------------
echo   Step 2 of 2: installing %FW%
echo   Don't unplug the H4 until this says it is done.
dfu-util.exe -d 0483:df11 -a 0 -s 0x08000000:leave -D "%FW%" > "%TEMP%\dipstick_flash.txt" 2>&1
findstr /c:"File downloaded successfully" "%TEMP%\dipstick_flash.txt" >nul
if errorlevel 1 (
  echo.
  echo   The install did not finish. The H4 can always be flashed again:
  echo   put it back in update mode and run install.bat once more.
  echo   What dfu-util said:
  type "%TEMP%\dipstick_flash.txt"
  goto :help
)

echo.
echo  ==========================================================
echo   Done. DipStick is installed.
echo  ==========================================================
echo.
echo   The H4 restarts by itself. If the screen stays dark, unplug it and
echo   switch it off and on.
echo.
echo   Next:
echo     1. Settings ^> Generator chip: check it matches your H4
echo        ^(the back label ends in MS for MS5351; the FAQ explains^).
echo     2. Settings ^> Touch cal, with the stylus or a fingernail.
echo     3. First time on DipStick? Menu ^> Calibrate: do HF ALL and VHF/UHF
echo        with the parts that came with the H4. If you are updating
echo        DipStick, your calibrations are kept.
echo.
echo   Your backup is %BACKUP% in this folder.
echo   To go back to what was on the H4 before, run restore.bat.
goto :end

:help
echo.
echo   Need help? Open an issue at
echo     https://github.com/HamRadioDude/NanoVNA-DipStick/issues
echo   with your hardware version and the text above (copy and paste it).

:end
echo.
pause
endlocal
