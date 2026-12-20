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
rem A backspace character. "set /p" drops spaces at the start of what it prints,
rem so the Working line starts with a dot that the backspace then covers.
set "BS="
for /f %%A in ('"prompt $H&for %%B in (1) do rem"') do set "BS=%%A"

rem A dfu-util left running by an earlier try still holds the H4: stop it.
taskkill /f /im dfu-util.exe >nul 2>&1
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
echo.
echo   Putting %BACKUP% back. Don't unplug the H4 until this says it is done.
echo   It takes up to two minutes; the dots show it is still working.
set "DU_LOG=%TEMP%\dipstick_restore.txt"
set "DU_ARGS=-d 0483:df11 -a 0 -s 0x08000000:leave -D "%BACKUP%""
set "DU_LIMIT=300"
set "DU_MARK=File downloaded successfully"
set "DU_GRACE=10"
call :run
findstr /c:"File downloaded successfully" "%DU_LOG%" >nul 2>&1
if errorlevel 1 (
  echo.
  echo   It did not finish.
  if "%RUN%"=="stopped" echo   It stopped partway and did not go on, so it was ended after %DU_LIMIT% seconds.
  echo   This does not harm the H4: update mode is built into the chip.
  echo   What dfu-util said:
  type "%DU_LOG%"
  echo.
  echo   To try again: unplug the H4, switch it off, put it back in update
  echo   mode and run restore.bat once more. If it stops partway again, plug
  echo   the H4 in through a USB hub, or use another USB port and cable.
  echo   Help: https://github.com/HamRadioDude/NanoVNA-DipStick/issues
  goto :end
)
echo.
echo   Done. Your H4 is back as it was before.
if "%RUN%"=="stopped" (
  echo   It did not restart by itself. Unplug it, then switch it off and on.
) else (
  echo   It restarts by itself. If the screen stays dark, unplug it and
  echo   switch it off and on.
)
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
