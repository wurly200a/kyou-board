# ホスト(Linux)用のビルド: 実行ファイル kyou-host と単体テスト host_tests(GoogleTest, ADR-0007)
# kyou-host は SDL のウィンドウに画面(../ui、LVGL)を出す。kyou-snapshot は画面を PNG に書く
# SDL2 の開発用パッケージはホスト用のビルダーにある(ADR-0014)
cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../VERSION" KYOU_VERSION LIMIT_COUNT 1)
project(kyou_host VERSION ${KYOU_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(../core core)
add_subdirectory(../ui ui)

# 収集ルールのデータ(src/rules/default.rules)をソースに埋め込む(ADR-0026。ファームウェアは EMBED_TXTFILES)。
# ファイルが変わったら CMake をやり直して作り直す
set(KYOU_RULES_FILE "${CMAKE_CURRENT_LIST_DIR}/../rules/default.rules")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${KYOU_RULES_FILE}")
file(READ "${KYOU_RULES_FILE}" KYOU_RULES_TEXT)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/rules_data.cpp"
  "// 生成物(src/host/CMakeLists.txt)。src/rules/default.rules の中身\n"
  "#include \"kyou/rules_data.hpp\"\n"
  "namespace kyou {\n"
  "std::string_view default_rules_text() { return R\"kyou(${KYOU_RULES_TEXT})kyou\"; }\n"
  "}  // namespace kyou\n")
add_library(kyou_host_rules STATIC "${CMAKE_CURRENT_BINARY_DIR}/rules_data.cpp")
target_link_libraries(kyou_host_rules PUBLIC kyou_core)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
add_library(kyou_host_sdl STATIC display_sdl.cpp)
target_include_directories(kyou_host_sdl PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(kyou_host_sdl PUBLIC kyou_core kyou_ui PkgConfig::SDL2)
target_compile_options(kyou_host_sdl PRIVATE -Wall -Wextra)

add_executable(kyou-host main.cpp)
target_link_libraries(kyou-host PRIVATE kyou_core kyou_host_sdl kyou_host_rules)
target_compile_definitions(kyou-host PRIVATE KYOU_VERSION="${KYOU_VERSION}")
target_compile_options(kyou-host PRIVATE -Wall -Wextra)

# 画面スナップショット(REQ-111。scripts/run.sh snapshot)
add_executable(kyou-snapshot snapshot.cpp png.cpp)
target_include_directories(kyou-snapshot PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(kyou-snapshot PRIVATE kyou_ui kyou_host_rules)
target_compile_definitions(kyou-snapshot PRIVATE KYOU_VERSION="${KYOU_VERSION}")
target_compile_options(kyou-snapshot PRIVATE -Wall -Wextra)

enable_testing()
find_package(GTest REQUIRED)
include(GoogleTest)
add_executable(host_tests
  tests/test_collection.cpp
  tests/test_app.cpp
  tests/test_area_table.cpp
  tests/test_clock.cpp
  tests/test_collection_parse.cpp
  tests/test_dns_reply.cpp
  tests/test_feature_settings.cpp
  tests/test_font.cpp
  tests/test_reminder.cpp
  tests/test_reminder_notify.cpp
  tests/test_garbage_page.cpp
  tests/test_garbage_settings.cpp
  tests/test_hello.cpp
  tests/test_info_board.cpp
  tests/test_input.cpp
  tests/test_login.cpp
  tests/test_meals.cpp
  tests/test_meals_board.cpp
  tests/test_notice.cpp
  tests/test_overdue.cpp
  tests/test_page.cpp
  tests/test_reset_hold.cpp
  tests/test_settings_page.cpp
  tests/test_setup_screens.cpp
  tests/test_screen_off.cpp
  tests/test_ui.cpp
  tests/test_png.cpp
  tests/test_sdl.cpp
  tests/test_storage.cpp
  tests/test_wifi_page.cpp
  tests/test_wifi_setup.cpp
  png.cpp
)
target_include_directories(host_tests PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(host_tests PRIVATE kyou_core kyou_ui kyou_host_sdl kyou_host_rules GTest::gtest_main)
# 収集ルールのデータ(REQ-004。テストがリポジトリのファイルを読む)
target_compile_definitions(host_tests PRIVATE KYOU_RULES_DIR="${CMAKE_CURRENT_LIST_DIR}/../rules")
# 画面のフォントの字の一覧(テストが読む。ADR-0025)
target_compile_definitions(host_tests PRIVATE KYOU_UI_FONTS_DIR="${CMAKE_CURRENT_LIST_DIR}/../ui/fonts")
target_compile_options(host_tests PRIVATE -Wall -Wextra)
gtest_discover_tests(host_tests)
