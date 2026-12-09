@echo off
setlocal

if "%~1"=="" (
    echo Usage:
    echo   run.bat ^<fichier.c^> [P] [args...]
    echo   run.bat test
    exit /b 1
)

where cl >nul 2>&1 || call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul

if /i "%~1"=="test" goto :test_all

set "MPI_INC=%MSMPI_INC%"
if "%MPI_INC%"=="" set "MPI_INC=C:\Program Files (x86)\Microsoft SDKs\MPI\Include"
if "%MPI_INC:~-1%"=="\" set "MPI_INC=%MPI_INC:~0,-1%"

set "MPI_LIB=%MSMPI_LIB64%"
if "%MPI_LIB%"=="" set "MPI_LIB=C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64"
if "%MPI_LIB:~-1%"=="\" set "MPI_LIB=%MPI_LIB:~0,-1%"

set "SRC=%~1"
set "EXE=%~dpn1.exe"
set "OBJ=%~dpn1.obj"
set "P=%~2"
if "%P%"=="" set "P=4"

cl /nologo /O2 /W3 /I "%MPI_INC%" "%SRC%" /Fo:"%OBJ%" /Fe:"%EXE%" /link "%MPI_LIB%\msmpi.lib" || exit /b 1
del "%OBJ%" >nul 2>&1

shift
shift
set "ARGS="
:collect_args
if "%~1"=="" goto :exec
set "ARGS=%ARGS% %1"
shift
goto :collect_args

:exec
mpiexec -n %P% "%EXE%"%ARGS%
exit /b %errorlevel%

:test_all
call "%~f0" "00-cours-et-installation\hello_mpi.c" 4 || exit /b 1
call "%~f0" "01-ex-send-recv\ex_send_recv.c" 3 || exit /b 1
call "%~f0" "02-tp-scatterv-gatherv\tpScatter.c" 4 10 2 || exit /b 1
call "%~f0" "03-tp-pmv\cas1_lignes\pmv_lignes.c" 4 17 || exit /b 1
call "%~f0" "03-tp-pmv\cas2_colonnes\pmv_colonnes.c" 4 17 || exit /b 1
echo.
echo [OK] Tous les programmes ont compile et execute avec succes.

