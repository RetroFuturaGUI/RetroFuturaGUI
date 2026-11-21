@echo off
rem Writes the C++ of RetroFuturaGUI's predefined prefabs, source\Prefabs\<Name>\generated\, from their <Name>.bechaml files
rem with Roux, which checks the markup on the way. Run it after changing a prefab's .bechaml, or after roux schema changed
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

node "%ROUX%\cli\out\main.js" prefabs --library "%LIBRARY%"
exit /b %errorlevel%
