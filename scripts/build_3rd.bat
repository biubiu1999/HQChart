@echo off
setlocal enabledelayedexpansion
:: 必须提前打开 “x64 Native Tools Command Prompt for VS 2019/2022”

set "CFG=Debug"
set "JOBS=%NUMBER_OF_PROCESSORS%"

:: 计算根目录（scripts 的上一级）
set "ROOT=%~dp0.."
set "ROOT=%ROOT:\=/%"

:: 目录存在性检查
set "ZMQ_SRC=%ROOT%/3rd/zeroMQ"
set "PQ_SRC=%ROOT%/3rd/libpqxx"
set "QDB_SRC=%ROOT%/3rd/questdb_client"

if not exist "%ZMQ_SRC%" (
    echo [ERROR] zeroMQ source not found at %ZMQ_SRC%
    exit /b 1
)
if not exist "%PQ_SRC%" (
    echo [ERROR] libpqxx source not found at %PQ_SRC%
    exit /b 1
)
if not exist "%QDB_SRC%" (
    echo [ERROR] questdb_client source not found at %QDB_SRC%
    exit /b 1
)

echo ====== 清理旧缓存 ======
if exist "%ROOT%/install"      rd /s /q "%ROOT%/install"
if exist "%ZMQ_SRC%/build"      rd /s /q "%ZMQ_SRC%/build"
if exist "%PQ_SRC%/build"       rd /s /q "%PQ_SRC%/build"
if exist "%QDB_SRC%/build"      rd /s /q "%QDB_SRC%/build"
@REM if exist "%USERPROFILE%\.cargo\registry\index" rd /s /q "%USERPROFILE%\.cargo\registry\index"
@REM if exist "%USERPROFILE%\.cargo\registry\cache" rd /s /q "%USERPROFILE%\.cargo\registry\cache"

echo ====== 开始构建 ======

:: 1. ZeroMQ
cmake -S "%ZMQ_SRC%" -B "%ZMQ_SRC%/build" -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="%ROOT%/3rd/install/zeroMQ" ^
  -DBUILD_SHARED=OFF -DENABLE_WS=ON -DWITH_TLS="schannel"
if %errorlevel% neq 0 exit /b %errorlevel%

cmake --build "%ZMQ_SRC%/build" --config %CFG% --parallel %JOBS%
if %errorlevel% neq 0 exit /b %errorlevel%

cmake --install "%ZMQ_SRC%/build" --config %CFG%
if %errorlevel% neq 0 exit /b %errorlevel%

:: 2. c-questdb-client
cmake -S "%QDB_SRC%" -B "%QDB_SRC%/build" -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="%ROOT%/3rd/install/questdb_client"
if %errorlevel% neq 0 exit /b %errorlevel%

cmake --build "%QDB_SRC%/build" --config %CFG% --parallel %JOBS%
if %errorlevel% neq 0 exit /b %errorlevel%

:: >>> 手工 install 开始 工程makefile不带install <<<
set "OUT_INC=%ROOT%/3rd/install/questdb_client/include"
set "OUT_LIB=%ROOT%/3rd/install/questdb_client/lib"

rd /s /q "%OUT_INC%" 2>nul
rd /s /q "%OUT_LIB%" 2>nul
mkdir "%OUT_INC%" 2>nul
mkdir "%OUT_LIB%" 2>nul

:: 头文件（仓库里现成的 include 目录）
xcopy /Y "%QDB_SRC%\include\questdb\ingress\*.h"  "%OUT_INC%\"
xcopy /Y "%QDB_SRC%\include\questdb\ingress\*.hpp" "%OUT_INC%\"

:: 库文件（根据实际产物名）
copy /Y "%QDB_SRC%\build\questdb_client.lib"  "%OUT_LIB%\"
copy /Y "%QDB_SRC%\build\questdb_client.dll"  "%OUT_LIB%\" 2>nul
copy /Y "%QDB_SRC%\build\questdb_client.pdb"  "%OUT_LIB%\" 2>nul
:: >>> 手工 install 结束 <<<

:: 3. libpqxx
cmake -S "%PQ_SRC%" -B "%PQ_SRC%/build" -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="%ROOT%/3rd/install/libpqxx" -DSKIP_BUILD_TEST=ON ^
  -DPostgreSQL_ROOT="D:/Program Files/PostgreSQL"
if %errorlevel% neq 0 exit /b %errorlevel%

cmake --build "%PQ_SRC%/build" --config %CFG% --parallel %JOBS%
if %errorlevel% neq 0 exit /b %errorlevel%

cmake --install "%PQ_SRC%/build" --config %CFG%
if %errorlevel% neq 0 exit /b %errorlevel%

echo ====== VS 构建完成 ======
echo 请把下列路径加入 VS 工程：
echo   包含目录 :
echo      %ROOT%\3rd\install\zeroMQ\include
echo      %ROOT%\3rd\install\libpqxx\include
echo      %ROOT%\3rd\install\questdb_client\include
echo   库目录   :
echo      %ROOT%\3rd\install\zeroMQ\lib
echo      %ROOT%\3rd\install\libpqxx\lib
echo      %ROOT%\3rd\install\questdb_client\lib
pause