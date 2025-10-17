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

:: 1. ZeroMQ
cmake -S "%ZMQ_SRC%" -B "%ZMQ_SRC%/build" -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="%ROOT%/3rd/install/zeroMQ" ^
  -DBUILD_SHARED=OFF -DWITH_PERF_TOOL=OFF
cmake --build "%ZMQ_SRC%/build" --config %CFG% --parallel %JOBS%
cmake --install "%ZMQ_SRC%/build" --config %CFG%

:: 2. c-questdb-client
cmake -S "%QDB_SRC%" -B "%QDB_SRC%/build" -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="%ROOT%/3rd/install/questdb_client"
cmake --build "%QDB_SRC%/build" --config %CFG% --parallel %JOBS%
cmake --install "%QDB_SRC%/build" --config %CFG%

:: 3. libpqxx
cmake -S "%PQ_SRC%" -B "%PQ_SRC%/build" -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_INSTALL_PREFIX="%ROOT%/3rd/install/libpqxx" ^
  -DBUILD_SHARED=OFF -DSKIP_BUILD_TEST=ON -DSKIP_PKG_CONFIG=ON
cmake --build "%PQ_SRC%/build" --config %CFG% --parallel %JOBS%
cmake --install "%PQ_SRC%/build" --config %CFG%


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