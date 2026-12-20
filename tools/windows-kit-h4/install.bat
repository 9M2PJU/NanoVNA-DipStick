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
  echo   If you did, your antivirus may have removed it: see README.txt.
  goto :end
)

rem A backspace character. "set /p" drops spaces at the start of what it prints,
rem so the Working line starts with a dot that the backspace then covers.
set "BS="
for /f %%A in ('"prompt $H&for %%B in (1) do rem"') do set "BS=%%A"

rem A dfu-util left running by an earlier try still holds the H4: stop it.
taskkill /f /im dfu-util.exe >nul 2>&1

rem ---- Which file -----------------------------------------------------------
rem From DipStick 2.0 the H4 file is a .dfu: the firmware is in two parts, with
rem the stock firmware's factory calibration between them, and a .dfu lets
rem dfu-util write the two parts and leave what is between them alone.
set "FW="
for %%F in (NanoVNA-H4_*.dfu) do set "FW=%%F"
if not defined FW (
  echo   No DipStick file for the H4 ^(NanoVNA-H4_....dfu^) found in this folder.
  goto :end
)
echo   File: %FW%
echo.

rem Files of this run that are only needed while it runs.
set "T_LIST=%TEMP%\dipstick_list.txt"
set "T_LOG=%TEMP%\dipstick_log.txt"
set "T_CAL1=%TEMP%\dipstick_cal_before.bin"
set "T_CAL2=%TEMP%\dipstick_cal_after.bin"
set "T_PART=%TEMP%\dipstick_part.bin"
set "T_LEAVE=%TEMP%\dipstick_leave.bin"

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
set "DU_ARGS=-l"
set "DU_LOG=%T_LIST%"
set "DU_LIMIT=30"
set "DU_MARK="
set "DU_QUIET=1"
call :run
set "DU_QUIET="
findstr /c:"0483:df11" "%T_LIST%" >nul 2>&1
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
rem Only the lines about this unit count: another USB device with an update mode of its
rem own (an audio interface, say) can be listed as "Cannot open" while the H4 is fine.
findstr /c:"0483:df11" "%T_LIST%" | findstr /i /c:"Cannot open" /c:"LIBUSB_ERROR" >nul
if not errorlevel 1 (
  echo.
  echo   The H4 was found, but Windows won't let this program talk to it.
  echo   It needs the WinUSB driver: see "If the H4 is not found" in README.txt.
  goto :end
)
rem ---- Is it really an H4? ---------------------------------------------------
rem The H4 and the 2.8 inch H look the same in update mode. dfu-util shows the
rem chip's flash layout: the H4 says 128*0002Kg, the 2.8 inch H 064*0002Kg.
findstr /c:"/0x08000000/064*" "%T_LIST%" >nul
if not errorlevel 1 (
  echo.
  echo   This looks like a 2.8 inch NanoVNA-H, not a 4 inch NanoVNA-H4.
  echo   This file is for the H4 only and is too big for the 2.8 inch H.
  echo   Nothing was changed. The 2.8 inch H has its own kit, DipStick Lite.
  goto :end
)
findstr /c:"/0x08000000/128*" "%T_LIST%" >nul
if errorlevel 1 (
  echo.
  echo   This does not look like the usual NanoVNA-H4. DipStick may not work on it.
  echo   What it reported:
  findstr /c:"0483:df11" "%T_LIST%"
  echo.
  choice /c YN /m "  Carry on anyway"
  if errorlevel 2 goto :end
)
echo   Found it.
echo.

rem ---- A name for the backup -------------------------------------------------
rem The digits of today's date and time, whatever way this computer writes them.
set "RAW=%DATE%%TIME%"
set "TS="
:ts_loop
if not defined RAW goto :ts_done
set "C=!RAW:~0,1!"
set "RAW=!RAW:~1!"
for %%D in (0 1 2 3 4 5 6 7 8 9) do if "!C!"=="%%D" set "TS=!TS!%%D"
goto :ts_loop
:ts_done
if not defined TS set "TS=%RANDOM%%RANDOM%"
set "BACKUP=h4-backup-%TS%.bin"
if exist "%BACKUP%" set "BACKUP=h4-backup-%TS%-%RANDOM%.bin"

rem ---- Backup ---------------------------------------------------------------
echo   Step 1 of 3: backing up what is on the H4 now to %BACKUP%
echo   It takes up to a minute; the dots show it is still working.
set "DU_ARGS=-d 0483:df11 -a 0 -s 0x08000000:262144 -U "%BACKUP%""
set "DU_LOG=%T_LOG%"
set "DU_LIMIT=180"
set "DU_MARK="
call :run
set "BSIZE=0"
if exist "%BACKUP%" for %%A in ("%BACKUP%") do set "BSIZE=%%~zA"
if not "%BSIZE%"=="262144" (
  echo.
  echo   The backup did not complete, so nothing was installed. Your H4 is unchanged.
  if "%RUN%"=="stopped" echo   It stopped partway and did not go on, so it was ended after %DU_LIMIT% seconds.
  if exist "%BACKUP%" del "%BACKUP%" >nul 2>&1
  echo   What dfu-util said:
  type "%T_LOG%"
  goto :retry_help
)
echo   Backup done ^(262,144 bytes^). Keep this file: it is how you go back,
echo   and it holds your old calibrations too.

rem The place where the stock firmware keeps its factory calibration, as it is
rem now. DipStick's installer never writes there; step 3 checks that it didn't.
set "CAL_OK=1"
if exist "%T_CAL1%" del "%T_CAL1%" >nul 2>&1
set "DU_ARGS=-d 0483:df11 -a 0 -s 0x08023800:18432 -U "%T_CAL1%""
set "DU_LIMIT=60"
set "DU_QUIET=1"
call :run
set "DU_QUIET="
set "CSIZE=0"
if exist "%T_CAL1%" for %%A in ("%T_CAL1%") do set "CSIZE=%%~zA"
if not "%CSIZE%"=="18432" set "CAL_OK="
echo.

rem ---- Install --------------------------------------------------------------
echo   Step 2 of 3: installing %FW%
echo   Don't unplug the H4 until this says it is done. It takes up to a minute;
echo   the dots show it is still working.
set "DU_ARGS=-d 0483:df11 -a 0 -D "%FW%""
set "DU_LOG=%T_LOG%"
set "DU_LIMIT=240"
set "DU_MARK="
call :run
findstr /i /c:"done parsing DfuSe file" "%T_LOG%" >nul 2>&1
if errorlevel 1 (
  echo.
  echo   The install did not finish.
  if "%RUN%"=="stopped" echo   It stopped partway and did not go on, so it was ended after %DU_LIMIT% seconds.
  echo.
  echo   This does not harm the H4. Update mode is built into the chip and
  echo   cannot be erased, so the H4 can always be flashed again. The screen
  echo   may stay white or dark until it is.
  echo   What dfu-util said:
  type "%T_LOG%"
  goto :retry_help
)
echo   Installed.
echo.

rem ---- Check ----------------------------------------------------------------
rem Each part of DipStick is read back and compared with the copy of it in this
rem folder (check-ADDRESS.dat), and the stock firmware's factory calibration
rem area is compared with what it was before the install.
rem CHECK: 0 all as it should be, 1 the stock calibration area changed,
rem 2 a part of DipStick reads back wrong, 9 could not be checked.
echo   Step 3 of 3: checking what was written
set /p "=.%BS%  Working " <nul
set "DU_QUIET=1"
set "CHECK=0"
set "NPARTS=0"
for %%F in (check-*.dat) do (
  set /a NPARTS+=1
  set "P!NPARTS!=%%F"
)
if "%NPARTS%"=="0" set "CHECK=9"
set "I=0"
:part_loop
if "%I%"=="%NPARTS%" goto :part_done
set /a I+=1
set "PF=!P%I%!"
for %%A in ("%PF%") do set "PSIZE=%%~zA"
set "PADDR=0x!PF:~6,8!"
if exist "%T_PART%" del "%T_PART%" >nul 2>&1
set "DU_ARGS=-d 0483:df11 -a 0 -s %PADDR%:%PSIZE% -U "%T_PART%""
set "DU_LOG=%T_LOG%"
set "DU_LIMIT=120"
set "DU_MARK="
call :run
set /p "=." <nul
set "RSIZE=0"
if exist "%T_PART%" for %%A in ("%T_PART%") do set "RSIZE=%%~zA"
if not "%RSIZE%"=="%PSIZE%" (
  if "%CHECK%"=="0" set "CHECK=9"
  goto :part_loop
)
fc /b "%T_PART%" "%PF%" >nul 2>&1
if errorlevel 1 set "CHECK=2"
goto :part_loop
:part_done

if not defined CAL_OK (
  if "%CHECK%"=="0" set "CHECK=9"
  goto :cal_done
)
if exist "%T_CAL2%" del "%T_CAL2%" >nul 2>&1
set "DU_ARGS=-d 0483:df11 -a 0 -s 0x08023800:18432 -U "%T_CAL2%""
set "DU_LIMIT=60"
call :run
set /p "=." <nul
set "CSIZE=0"
if exist "%T_CAL2%" for %%A in ("%T_CAL2%") do set "CSIZE=%%~zA"
if not "%CSIZE%"=="18432" (
  if "%CHECK%"=="0" set "CHECK=9"
  goto :cal_done
)
fc /b "%T_CAL1%" "%T_CAL2%" >nul 2>&1
if errorlevel 1 (
  set "CHECK=1"
  copy /y "%T_CAL2%" "h4-calarea-after-%TS%.bin" >nul 2>&1
)
:cal_done
echo.
set "DU_QUIET="

rem ---- Restart --------------------------------------------------------------
rem Ask the H4 to leave update mode and start DipStick. On some computers
rem dfu-util never notices that the H4 has gone and would wait for good, so it
rem is ended a few seconds after it has sent the request.
if exist "%T_LEAVE%" del "%T_LEAVE%" >nul 2>&1
set "DU_ARGS=-d 0483:df11 -a 0 -s 0x08000000:2048:leave -U "%T_LEAVE%""
set "DU_LOG=%T_LOG%"
set "DU_LIMIT=30"
set "DU_MARK=Submitting leave request"
set "DU_GRACE=6"
set "DU_QUIET=1"
call :run
set "DU_QUIET="
set "DU_MARK="
set "LEFT=1"
findstr /c:"Submitting leave request" "%T_LOG%" >nul 2>&1
if errorlevel 1 set "LEFT="
echo.

if "%CHECK%"=="0" (
  echo   Checked: both parts of DipStick read back correctly, and the stock
  echo   firmware's factory calibration area is exactly as it was.
)
if "%CHECK%"=="1" (
  echo.
  echo   WARNING: the area that holds the stock firmware's factory calibration
  echo   changed during the install. That should never happen.
  echo   Your backup %BACKUP% still holds it: keep that file safe.
  echo   Please report this, with %BACKUP% and
  echo   h4-calarea-after-%TS%.bin kept as they are.
  goto :help
)
if "%CHECK%"=="2" (
  echo.
  echo   WARNING: DipStick did not read back as it is in %FW%.
  echo   Put the H4 back in update mode and run install.bat once more.
  echo   If it happens again, please report it.
  goto :help
)
if "%CHECK%"=="9" (
  echo   The check could not be run. DipStick is installed; this only
  echo   means the result was not read back and compared.
)

echo.
echo  ==========================================================
echo   Done. DipStick is installed.
echo  ==========================================================
echo.
if defined LEFT (
  echo   The H4 restarts by itself. If the screen stays dark, unplug it and
  echo   switch it off and on.
) else (
  echo   The H4 did not restart by itself. Unplug it, then switch it off and on.
)
echo.
echo   Updating from an earlier DipStick? You are done: your settings,
echo   calibrations and saved results are kept.
echo.
echo   First time on DipStick? Three things to do once:
echo     1. Settings ^> Generator chip: check it matches your H4
echo        ^(the back label ends in MS for MS5351; the FAQ explains^).
echo     2. Settings ^> Touch cal, with the stylus or a fingernail.
echo     3. Menu ^> Calibrate: do HF ALL and VHF/UHF with the parts that
echo        came with the H4.
echo.
echo   Your backup is %BACKUP% in this folder.
echo   To go back to what was on the H4 before, run restore.bat.
goto :end

:retry_help
echo.
echo   To try again:
echo     1. Unplug the H4 and switch it off.
echo     2. Hold the jog button in and switch it on ^(update mode^).
echo     3. Plug it in and run install.bat once more.
echo.
echo   If it stops partway again, change one thing and try once more:
echo     - plug the H4 in through a USB hub. Some newer computers find the
echo       H4 but then lose the transfer partway, and a hub between the
echo       computer and the H4 usually fixes that;
echo     - or use another USB port ^(one on the computer itself, a black
echo       USB 2.0 one if it has any^) and another, shorter cable.

:help
echo.
echo   Need help? Open an issue at
echo     https://github.com/HamRadioDude/NanoVNA-DipStick/issues
echo   with your hardware version and the text above (copy and paste it).

:end
echo.
pause
endlocal
goto :eof

rem ---- :run -----------------------------------------------------------------
rem Runs dfu-util with %DU_ARGS%, with what it says going to %DU_LOG%. It runs
rem in the background, so this window can show that it is still working and so
rem it can't wait for ever: dfu-util itself has no time limit, and on some
rem computers a transfer stops partway and never goes on (issues #286, #293).
rem It is ended after %DU_LIMIT% seconds, or %DU_GRACE% seconds after the text
rem %DU_MARK% appeared in the log, if DU_MARK is set.
rem With DU_QUIET set no dots are shown. Sets RUN to done or stopped.
:run
set "RUN=done"
set /a "R_T=0, R_MT=-1"
if not defined DU_GRACE set "DU_GRACE=10"
if exist "%DU_LOG%" del "%DU_LOG%" >nul 2>&1
start "" /b dfu-util.exe %DU_ARGS% > "%DU_LOG%" 2>&1
if not defined DU_QUIET set /p "=.%BS%  Working " <nul
:run_wait
>nul ping -n 2 127.0.0.1
set /a R_T+=1
tasklist /nh /fi "imagename eq dfu-util.exe" 2>nul | find /i "dfu-util.exe" >nul
if errorlevel 1 goto :run_end
if not defined DU_QUIET set /p "=." <nul
if not defined DU_MARK goto :run_limit
if !R_MT! geq 0 goto :run_grace
findstr /c:"%DU_MARK%" "%DU_LOG%" >nul 2>&1
if errorlevel 1 goto :run_limit
set /a R_MT=R_T
:run_grace
set /a "R_AFTER=R_T-R_MT"
if !R_AFTER! geq %DU_GRACE% goto :run_kill
:run_limit
if !R_T! geq %DU_LIMIT% goto :run_kill
goto :run_wait
:run_kill
set "RUN=stopped"
taskkill /f /im dfu-util.exe >nul 2>&1
>nul ping -n 3 127.0.0.1
:run_end
if not defined DU_QUIET echo.
exit /b
