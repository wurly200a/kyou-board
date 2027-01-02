# ui: LVGL v9 による画面と、表示の HAL(DisplaySink)への接続。3 ターゲットで同じコード(ADR-0003、ADR-0013)。
#   - ホストからは普通の CMake ライブラリ kyou_ui(src/host/ の add_subdirectory)
#   - ESP-IDF からはコンポーネント(src/firmware/ の EXTRA_COMPONENT_DIRS)。LVGL は component manager(idf_component.yml)
#
# LVGL の版。ファームウェアの idf_component.yml(Step 4)と同じ版にする。
set(KYOU_LVGL_VERSION "9.6.0")
set(KYOU_LVGL_SHA256 "b20ee3acc1bba13c62d854f9ebd62e4c51e0b443b1e0225892e86442defa84df")

# 1 項目 1 行(docs/workflow.md §5)
set(KYOU_UI_SRCS
  src/lvgl_display.cpp
  src/screens.cpp
  src/reminder_screen.cpp
  src/info_screen.cpp
  src/meals_screen.cpp
  src/reset_screen.cpp
  src/setup_screen.cpp
  src/weather_screen.cpp
  src/icons.cpp
  src/text.cpp
  fonts/kyou_font_12.c
)

if(ESP_PLATFORM)
  # idf_component.yml の LVGL の版がホストと同じか(「~9.6.0」の形で書く)
  file(READ "${CMAKE_CURRENT_LIST_DIR}/idf_component.yml" _manifest)
  if(NOT _manifest MATCHES "lvgl/lvgl: \"~${KYOU_LVGL_VERSION}\"")
    message(FATAL_ERROR "src/ui/idf_component.yml の lvgl/lvgl は \"~${KYOU_LVGL_VERSION}\" にする(ホストと同じ版)")
  endif()
  # lv_conf.h(src/ui/)は src/firmware/CMakeLists.txt が全体の include パスに足す(LVGL のコンポーネントからも読むため)
  idf_component_register(SRCS ${KYOU_UI_SRCS} INCLUDE_DIRS include REQUIRES lvgl__lvgl core)
  return()
endif()

# 設定は src/ui/lv_conf.h の 1 つ(ホストとファームウェアで共有する)
set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/lv_conf.h" CACHE PATH "" FORCE)
# LVGL の examples・demos・ThorVG はビルドしない(既定は ON。LVGL 9.6 の env_support/cmake/main.cmake)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
include(FetchContent)
# git の clone(515MB)ではなく、タグの tarball(111MB)を取る(phase03 Step 0 の調査 2)
FetchContent_Declare(lvgl
  URL "https://github.com/lvgl/lvgl/archive/refs/tags/v${KYOU_LVGL_VERSION}.tar.gz"
  URL_HASH "SHA256=${KYOU_LVGL_SHA256}"
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(lvgl)

add_library(kyou_ui STATIC ${KYOU_UI_SRCS})
target_include_directories(kyou_ui PUBLIC include)
target_compile_features(kyou_ui PUBLIC cxx_std_20)
target_link_libraries(kyou_ui PUBLIC lvgl kyou_core)
target_compile_options(kyou_ui PRIVATE -Wall -Wextra)
