@echo off
rem Writes the C++ of RetroFuturaGUI's predefined prefabs (source\Prefabs\<Name>\generated\) and of its own flavors and
rem Aesthetics (source\Styling\generated\) from their .bechaml files with Roux, which checks the markup on the way. Run it
rem after changing one of those .bechaml files, or after roux schema changed
rem Schema.json. Roux is the folder ROUX names, else the one next to RetroFuturaGUI (..\Roux), as in a project that has
rem both as submodules. It is built first if it isn't yet
setlocal
set "LIBRARY=%~dp0"
if "%LIBRARY:~-1%"=="\" set "LIBRARY=%LIBRARY:~0,-1%"
if not defined ROUX set "ROUX=%LIBRARY%\..\Roux"

if not exist "%ROUX%\package.json" (
    echo Roux isn't at %ROUX%. Set ROUX to its folder.
    exit /b 1
)

if not exist "%ROUX%\cli\out\main.js" (
    echo Building Roux the first time...
    pushd "%ROUX%" || exit /b 1
    if not exist node_modules call npm install || (popd & exit /b 1)
    call npm run build || (popd & exit /b 1)
    popd
)

node "%ROUX%\cli\out\main.js" library "%LIBRARY%"
exit /b %errorlevel%
