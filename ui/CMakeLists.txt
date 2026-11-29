# ui: LVGL v9 による画面と、表示の HAL(DisplaySink)への接続。3 ターゲットで同じコード(ADR-0003、ADR-0013)。
#   - ホストからは普通の CMake ライブラリ kyou_ui(host/ の add_subdirectory)
#   - ESP-IDF からのコンポーネント化は phase03 Step 4 で行う(それまではファームウェアから参照しない)
#
# LVGL の版。ファームウェアの idf_component.yml(Step 4)と同じ版にする。
set(KYOU_LVGL_VERSION "9.6.0")
set(KYOU_LVGL_SHA256 "b20ee3acc1bba13c62d854f9ebd62e4c51e0b443b1e0225892e86442defa84df")

set(KYOU_UI_SRCS src/lvgl_display.cpp src/screens.cpp)

if(ESP_PLATFORM)
  message(FATAL_ERROR "ui: ESP-IDF のコンポーネント化は phase03 Step 4 で行う")
endif()

# 設定は ui/lv_conf.h の 1 つ(ホストとファームウェアで共有する)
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
target_compile_features(kyou_ui PUBLIC cxx_std_17)
target_link_libraries(kyou_ui PUBLIC lvgl)
target_compile_options(kyou_ui PRIVATE -Wall -Wextra)
