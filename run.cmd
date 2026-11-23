@echo off
setlocal
pushd "%~dp0"
if not exist "build\pizza.exe" (
    echo Missing build\pizza.exe. Compile the program first.
    pause
    popd
    exit /b 1
)
"build\pizza.exe"
set "pizzaExitCode=%errorlevel%"
popd
exit /b %pizzaExitCode%
