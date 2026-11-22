# Completed/Step1 〜 Step5 の完成形を、ステップごとに別々のアプリケーションとしてまとめてビルドするための CMake プロジェクト
# 記事で使うリポジトリ直下の CMakeLists.txt とは独立している（Source ディレクトリの内容には影響しない）
#
#   使い方はリポジトリ直下の build_completed.sh（macOS / Linux）または build_completed.bat（Windows）を参照

cmake_minimum_required(VERSION 3.22)

project(juce_hands-on_2026_completed VERSION 1.0.0)

enable_language(CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    add_compile_options(/utf-8)
endif()

# リポジトリのルート（このファイルの1つ上のディレクトリ）
get_filename_component(HANDSON_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# JUCE はこのディレクトリの外にあるので、ビルド用ディレクトリを明示して取り込む
# JUCE の構成は1回だけ行い、5つのステップで共有する
add_subdirectory("${HANDSON_ROOT}/External/JUCE" "${CMAKE_BINARY_DIR}/JUCE")

# ビルドするステップの一覧。-DHANDSON_STEPS="Step3;Step5" のように指定すると、一部だけをビルドできる
set(HANDSON_STEPS "Step1;Step2;Step3;Step4;Step5" CACHE STRING "ビルドするステップの一覧")

foreach(step IN LISTS HANDSON_STEPS)
    set(step_dir "${CMAKE_CURRENT_SOURCE_DIR}/${step}")

    if(NOT EXISTS "${step_dir}/MainComponent.cpp")
        message(FATAL_ERROR "${step_dir}/MainComponent.cpp が見つかりません")
    endif()

    # Source/Main.cpp は #include "MainComponent.h" で同じディレクトリのヘッダーを優先して読み込む
    # そのままでは Source/MainComponent.h が使われてしまうので、ステップごとにビルド用ディレクトリへコピーし、
    # インクルードパスに Completed/StepN を加えることで、各ステップのヘッダーを読み込ませる
    set(main_cpp "${CMAKE_CURRENT_BINARY_DIR}/${step}/Main.cpp")
    configure_file("${HANDSON_ROOT}/Source/Main.cpp" "${main_cpp}" COPYONLY)

    juce_add_gui_app(${step}
        PRODUCT_NAME "HandsOn ${step}")

    juce_generate_juce_header(${step})

    target_sources(${step}
        PRIVATE
            "${main_cpp}"
            "${step_dir}/MainComponent.h"
            "${step_dir}/MainComponent.cpp")

    target_include_directories(${step}
        PRIVATE
            "${step_dir}")

    target_compile_definitions(${step}
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:${step},JUCE_PRODUCT_NAME>"
            JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:${step},JUCE_VERSION>")

    target_link_libraries(${step}
        PRIVATE
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endforeach()
