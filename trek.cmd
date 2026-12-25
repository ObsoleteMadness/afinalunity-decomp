@echo off
rem Builds the SDL version of src/ and starts it with the original game's data (original\stunity\cd).  "trek.cmd help" lists the options.
setlocal DisableDelayedExpansion
set "ROOT=%~dp0"
set "PY=%ROOT%.venv\Scripts\python.exe"
if not exist "%PY%" set "PY=python"
set "BITS=64"
set "BUILD="
set "GAME="

:next
if "%~1"=="" goto start
if /i "%~1"=="help" goto help
if /i "%~1"=="--help" goto help
if "%~1"=="/?" goto help
if /i "%~1"=="32" (set "BITS=32" & shift & goto next)
if /i "%~1"=="win32" (set "BITS=32" & shift & goto next)
if /i "%~1"=="64" (set "BITS=64" & shift & goto next)
if /i "%~1"=="win64" (set "BITS=64" & shift & goto next)
if /i "%~1"=="release" (set "BUILD=%BUILD% --release" & shift & goto next)
if /i "%~1"=="build" (set "BUILD=%BUILD% --build-only" & shift & goto next)
if /i "%~1"=="run" (set "BUILD=%BUILD% --run-only" & shift & goto next)
if /i "%~1"=="mono" (set "GAME=%GAME% --show-mono" & shift & goto next)
rem Everything else goes to the game.
set GAME=%GAME% %1
shift
goto next

:start
"%PY%" "%ROOT%tools\build_trek_sdl.py" --bits %BITS%%BUILD% -- %GAME%
exit /b %ERRORLEVEL%

:help
echo trek.cmd [win32 ^| win64] [release] [build ^| run] [mono] [game options]
echo.
echo   win64, win32   which build (win64 when left out)
echo   release        the optimised build, in a directory of its own
echo   build          build only, do not start the game
echo   run            start the last build without building
echo   mono           show the debug monitor in a second window (--show-mono)
echo.
echo   Anything else goes to the game: --show-mono, --speed N, --script FILE, --save DIRECTORY.
echo   Options and saved games are kept in build\sdl\save.
echo.
echo   trek.cmd                      build win64 and play
echo   trek.cmd win32 mono           build win32 and play with the debug monitor
echo   trek.cmd run --show-mono      play the last win64 build with the debug monitor
echo   trek.cmd release --speed 100 --script tools/playthrough/story.txt --save build/playthrough
echo                                 the game plays its whole story by itself (docs\playthrough.md)
exit /b 0
