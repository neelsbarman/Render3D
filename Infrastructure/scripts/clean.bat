@echo off
rem Deletes everything that the builds created: bin, obj, Engine\build, Frontend\dist and Python caches.
rem Keeps the source code, the finished engine versions in Engine\builds and the installed packages.
rem
rem   Infrastructure\scripts\clean.bat
rem
rem Close the engine, the agent, the backend and the dashboard first.

setlocal
set "failed="
cd /d "%~dp0..\.."

rem Never delete anything if this file was copied to another place.
if not exist "Engine\CMakeLists.txt" (
    echo This file must stay in Infrastructure\scripts of the RenderCore project.
    pause
    exit /b 1
)

call :remove "Engine\build"
call :remove "Frontend\dist"
for /d %%p in (Backend\* Agent\*) do (
    call :remove "%%p\bin"
    call :remove "%%p\obj"
)
call :remove "QA\.pytest_cache"
for /d %%p in (QA\*) do call :remove "%%p\__pycache__"

if defined failed (
    echo.
    echo Some files are still in use. Close the programs and run this file again.
    pause
    exit /b 1
)
echo Everything is clean.
exit /b 0

:remove
if not exist "%~1\" exit /b 0
echo Deleting %~1
rd /s /q "%~1"
if exist "%~1\" set "failed=1"
exit /b 0
