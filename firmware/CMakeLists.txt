# ESP-IDF プロジェクト(ESP32)。ハードウェア非依存のロジックは ../core をコンポーネントとして使う。
# 同じファームウェアを QEMU と実機の両方で動かす(REQ-102, REQ-103)。
cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../VERSION" PROJECT_VER LIMIT_COUNT 1)
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../core")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(kyou-board)
