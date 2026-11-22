@echo off
REM リポジトリ直下の CMakeLists.txt（記事で解説しているプロジェクト）をビルドする（Windows）
REM
REM   build.bat            Debug でビルドする
REM   build.bat Release    Release でビルドする
REM
REM 生成先: build\NewProject_artefacts\<構成>\
REM 既定では Visual Studio 2026 用のプロジェクトを生成する（CMake 4.2 以上が必要）。
REM Visual Studio 2022 を使う場合は、実行前に set HANDSON_GENERATOR=Visual Studio 17 2022 を実行する

setlocal
chcp 65001 > nul

set "ROOT=%~dp0"
set "ROOT=%ROOT:~0,-1%"
set "BUILD_DIR=%ROOT%\build"

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

if "%HANDSON_GENERATOR%"=="" set "HANDSON_GENERATOR=Visual Studio 18 2026"

if not exist "%ROOT%\External\JUCE\CMakeLists.txt" (
    echo External\JUCE が見つかりません。git submodule update --init --recursive を実行してください
    exit /b 1
)

echo == configure (%CONFIG%)
cmake -S "%ROOT%" -B "%BUILD_DIR%" -G "%HANDSON_GENERATOR%"
if errorlevel 1 exit /b 1

echo == build (%CONFIG%)
cmake --build "%BUILD_DIR%" --config %CONFIG% --target NewProject --parallel
if errorlevel 1 exit /b 1

echo.
echo ビルドに成功しました
echo 生成先: %BUILD_DIR%\NewProject_artefacts\%CONFIG%\
exit /b 0
