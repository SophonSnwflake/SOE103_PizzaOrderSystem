@echo off
setlocal
REM Always use the repository root and an explicit, persistent data location.
pushd "%~dp0"
if errorlevel 1 exit /b 1
if not exist "build\bin\pizza.exe" goto missing_executable
if exist "data\pizza.db" goto run
REM Never hide a legacy database by silently starting an empty database.
if exist "pizza.db" goto legacy_database
if exist "build\pizza.db" goto legacy_database
if not exist "data\" mkdir "data"
if not exist "data\" goto data_error
:run
"build\bin\pizza.exe" "data\pizza.db"
set "pizzaExitCode=%errorlevel%"
popd
exit /b %pizzaExitCode%

:missing_executable
echo Missing build\bin\pizza.exe. Build with .\build.ps1 first.
popd
exit /b 1

:legacy_database
echo A legacy database exists, but data\pizza.db does not.
if exist "pizza.db" echo Found: pizza.db
if exist "build\pizza.db" echo Found: build\pizza.db
echo Close all program instances, create the data directory, and COPY the database
echo you intend to use to data\pizza.db. Keep the original as a backup.
echo If both legacy files exist, inspect them and choose explicitly; neither is preferred.
echo No database was created, moved, overwritten, or deleted by this launcher.
popd
exit /b 1

:data_error
echo Could not create the data directory. Check the path and write permissions.
popd
exit /b 1
