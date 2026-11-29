# ホスト(Linux)用のビルド: 実行ファイル kyou-host と単体テスト host_tests(GoogleTest, ADR-0007)
# 画面(../ui、LVGL)はまだ kyou-host から呼ばない。単体テストと画面スナップショット kyou-snapshot だけが使う
cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../VERSION" KYOU_VERSION LIMIT_COUNT 1)
project(kyou_host VERSION ${KYOU_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(../core core)
add_subdirectory(../ui ui)

add_executable(kyou-host main.cpp)
target_link_libraries(kyou-host PRIVATE kyou_core)
target_compile_definitions(kyou-host PRIVATE KYOU_VERSION="${KYOU_VERSION}")
target_compile_options(kyou-host PRIVATE -Wall -Wextra)

# 画面スナップショット(REQ-111。scripts/run.sh snapshot)
add_executable(kyou-snapshot snapshot.cpp png.cpp)
target_include_directories(kyou-snapshot PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(kyou-snapshot PRIVATE kyou_ui)
target_compile_definitions(kyou-snapshot PRIVATE KYOU_VERSION="${KYOU_VERSION}")
target_compile_options(kyou-snapshot PRIVATE -Wall -Wextra)

enable_testing()
find_package(GTest REQUIRED)
include(GoogleTest)
add_executable(host_tests tests/test_hello.cpp tests/test_ui.cpp tests/test_png.cpp png.cpp)
target_include_directories(host_tests PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(host_tests PRIVATE kyou_core kyou_ui GTest::gtest_main)
target_compile_options(host_tests PRIVATE -Wall -Wextra)
gtest_discover_tests(host_tests)
