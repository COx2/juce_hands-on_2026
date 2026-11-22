@echo off
REM Completed/Step1 〜 Step5 の完成形をまとめてビルドする（Windows）
REM
REM   build_completed.bat                    Debug で全ステップをビルドする
REM   build_completed.bat Release            Release でビルドする
REM   build_completed.bat Debug Step3 Step5  指定したステップだけをビルドする
REM
REM 生成先: build-completed\<ステップ名>_artefacts\<構成>\
REM 既定では Visual Studio 2026 用のプロジェクトを生成する（CMake 4.2 以上が必要）。
REM Visual Studio 2022 を使う場合は、実行前に set HANDSON_GENERATOR=Visual Studio 17 2022 を実行する

setlocal EnableDelayedExpansion
chcp 65001 > nul

set "ROOT=%~dp0"
set "ROOT=%ROOT:~0,-1%"
set "BUILD_DIR=%ROOT%\build-completed"

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

if "%HANDSON_GENERATOR%"=="" set "HANDSON_GENERATOR=Visual Studio 18 2026"

REM 2つ目以降の引数をステップ名として受け取る
set "STEPS="
shift
:collect
if "%~1"=="" goto collected
if defined STEPS (set "STEPS=!STEPS!;%~1") else (set "STEPS=%~1")
shift
goto collect
:collected
if not defined STEPS set "STEPS=Step1;Step2;Step3;Step4;Step5"

if not exist "%ROOT%\External\JUCE\CMakeLists.txt" (
    echo External\JUCE が見つかりません。git submodule update --init --recursive を実行してください
    exit /b 1
)

echo == configure (%CONFIG%: %STEPS%)
cmake -S "%ROOT%\Completed" -B "%BUILD_DIR%" -G "%HANDSON_GENERATOR%" "-DHANDSON_STEPS=%STEPS%"
if errorlevel 1 exit /b 1

set "FAILED="
for %%S in ("%STEPS:;=" "%") do (
    echo == build %%~S
    cmake --build "%BUILD_DIR%" --config %CONFIG% --target %%~S --parallel
    if errorlevel 1 set "FAILED=!FAILED! %%~S"
)

echo.
if defined FAILED (
    echo ビルドに失敗したステップ:%FAILED%
    exit /b 1
)
echo すべてのステップのビルドに成功しました: %STEPS%
echo 生成先: %BUILD_DIR%\^<ステップ名^>_artefacts\%CONFIG%\
exit /b 0
