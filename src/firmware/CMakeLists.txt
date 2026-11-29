# ESP-IDF プロジェクト(ESP32)。ハードウェア非依存のロジックは ../core をコンポーネントとして使う。
# 同じファームウェアを QEMU と実機の両方で動かす(REQ-102, REQ-103)。
cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../VERSION" PROJECT_VER LIMIT_COUNT 1)
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../core" "${CMAKE_CURRENT_LIST_DIR}/../ui")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# LVGL の設定はホストと共有の src/ui/lv_conf.h(CONFIG_LV_CONF_SKIP=n。ADR-0013)。LVGL のコンポーネントからも読めるよう全体に足す
idf_build_set_property(COMPILE_OPTIONS "-I${CMAKE_CURRENT_LIST_DIR}/../ui" APPEND)
project(kyou-board)
