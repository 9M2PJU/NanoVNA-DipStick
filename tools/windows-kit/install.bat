@echo off
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title DipStick Lite installer
color 0F

echo.
echo  ==========================================================
echo   DipStick Lite installer for the 2.8" NanoVNA-H
echo  ==========================================================
echo.
echo   This puts DipStick Lite on your NanoVNA-H. It makes a backup
echo   of what is on it now first, so you can go back.
echo.
echo   For the 2.8" NanoVNA-H only. Not for the 4" H4.
echo.
echo   Free software with no warranty. You install it at your own risk.
echo.

if not exist "dfu-util.exe" (
  echo   dfu-util.exe is missing from this folder.
  echo   Unzip the whole kit into one folder and run install.bat from there.
  goto :end
)

rem ---- Which file -----------------------------------------------------------
set "FW_STD="
set "FW_SMITH="
for %%F in (NanoVNA-H_DipStick-Lite-*.bin) do (
  echo %%~nF | findstr /i /c:"-smith" >nul && set "FW_SMITH=%%F" || set "FW_STD=%%F"
)
if not defined FW_STD if not defined FW_SMITH (
  echo   No DipStick Lite file found in this folder.
  goto :end
)
set "FW=%FW_STD%"
if defined FW_STD if defined FW_SMITH (
  echo   Which version?
  echo     1  Standard           %FW_STD%
  echo     2  With Smith chart   %FW_SMITH%  ^(no SD card or PC link commands^)
  echo.
  choice /c 12 /n /m "  Press 1 or 2: "
  if errorlevel 2 (set "FW=%FW_SMITH%") else (set "FW=%FW_STD%")
)
if not defined FW set "FW=%FW_SMITH%"
echo.
echo   File: %FW%
echo.

rem ---- Update mode ----------------------------------------------------------
:connect
echo  ----------------------------------------------------------
echo   1. Switch the H off.
echo   2. Hold the jog button in ^(push it like a button^) and switch the H on.
echo      The screen stays dark ^(or blank white^). That is update mode.
echo   3. Plug the H into this computer with a USB cable that carries data.
echo  ----------------------------------------------------------
echo.
pause
echo.
echo   Looking for the H...
dfu-util.exe -l > "%TEMP%\dipstick_list.txt" 2>&1
findstr /c:"0483:df11" "%TEMP%\dipstick_list.txt" >nul
if errorlevel 1 (
  echo.
  echo   The H was not found. Check, then try again:
  echo     - the screen is dark ^(update mode^): switch it off, hold the jog in, switch on
  echo     - the cable carries data ^(try another cable and another USB port^)
  echo.
  echo   If it still isn't found, Windows may need a driver for it. See
  echo   "If the H is not found" in README.txt ^(it uses a free tool called Zadig^).
  echo.
  choice /c YN /m "  Try again"
  if errorlevel 2 goto :end
  echo.
  goto :connect
)
rem Only the lines about this unit count: another USB device with an update mode of its
rem own (an audio interface, say) can be listed as "Cannot open" while the H is fine.
findstr /c:"0483:df11" "%TEMP%\dipstick_list.txt" | findstr /i /c:"Cannot open" /c:"LIBUSB_ERROR" >nul
if not errorlevel 1 (
  echo.
  echo   The H was found, but Windows won't let this program talk to it.
  echo   It needs the WinUSB driver: see "If the H is not found" in README.txt.
  goto :end
)
rem ---- Is it really a 2.8" H? ------------------------------------------------
rem The H and the 4" H4 look the same in update mode. dfu-util shows the chip's
rem flash layout: the H says 064*0002Kg, the H4 128*0002Kg.
findstr /c:"/0x08000000/128*" "%TEMP%\dipstick_list.txt" >nul
if not errorlevel 1 (
  echo.
  echo   This looks like a 4 inch NanoVNA-H4, not a 2.8 inch NanoVNA-H.
  echo   DipStick Lite is for the 2.8 inch H only. On an H4 it gives a blank screen.
  echo   Nothing was changed. The H4 has its own DipStick file.
  goto :end
)
findstr /c:"/0x08000000/064*" "%TEMP%\dipstick_list.txt" >nul
if errorlevel 1 (
  echo.
  echo   This does not look like the usual 2.8 inch NanoVNA-H with a 128 KB chip.
  echo   DipStick Lite may not fit or may not work on it. What it reported:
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
set "BACKUP=h-backup-%TS%.bin"
echo   Step 1 of 2: backing up what is on the H now to %BACKUP%
dfu-util.exe -d 0483:df11 -a 0 -s 0x08000000:131072 -U "%BACKUP%" > "%TEMP%\dipstick_backup.txt" 2>&1
set "BSIZE=0"
if exist "%BACKUP%" for %%A in ("%BACKUP%") do set "BSIZE=%%~zA"
if not "%BSIZE%"=="131072" (
  echo.
  echo   The backup did not complete, so nothing was installed. Your H is unchanged.
  echo   What dfu-util said:
  type "%TEMP%\dipstick_backup.txt"
  goto :help
)
echo   Backup done ^(131,072 bytes^). Keep this file: it is how you go back.
echo.

rem ---- Install --------------------------------------------------------------
echo   Step 2 of 2: installing %FW%
echo   Don't unplug the H until this says it is done.
dfu-util.exe -d 0483:df11 -a 0 -s 0x08000000:leave -D "%FW%" > "%TEMP%\dipstick_flash.txt" 2>&1
findstr /c:"File downloaded successfully" "%TEMP%\dipstick_flash.txt" >nul
if errorlevel 1 (
  echo.
  echo   The install did not finish. The H can always be flashed again:
  echo   put it back in update mode and run install.bat once more.
  echo   What dfu-util said:
  type "%TEMP%\dipstick_flash.txt"
  goto :help
)

echo.
echo  ==========================================================
echo   Done. DipStick Lite is installed.
echo  ==========================================================
echo.
echo   The H restarts by itself. If the screen stays dark, unplug it and
echo   switch it off and on.
echo.
echo   Next:
echo     1. Settings ^> Generator: check it matches the chip in your H
echo        ^(the FAQ explains how to tell^).
echo     2. Menu ^> Calibrate: do HF ALL and VHF/UHF with the parts that
echo        came with the H. Readings aren't trustworthy until you do.
echo.
echo   Your backup is %BACKUP% in this folder.
echo   To go back to what was on the H before, run restore.bat.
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
