# 知らせの帯と「済み」のあとの画面の案(phase11a Step 0)。製品のビルドにはつながない。
#   -D FONT_C=<probe-gohan-font が作った l1.c>。案の文には今のフォントにない字があるので、kyou_font_12 の代わりに使う
cmake_minimum_required(VERSION 3.16)
project(probe_notice_screen C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(ROOT ${CMAKE_CURRENT_LIST_DIR}/../../..)
add_subdirectory(${ROOT}/src/core core)
add_subdirectory(${ROOT}/src/ui ui)
add_executable(notice-screen main.cpp ${ROOT}/src/host/png.cpp ${FONT_C})
set_source_files_properties(${FONT_C} PROPERTIES COMPILE_DEFINITIONS "font_l1=kyou_font_12")
target_include_directories(notice-screen PRIVATE ${ROOT}/src/host)
target_compile_definitions(notice-screen PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)
target_link_libraries(notice-screen PRIVATE kyou_core kyou_ui)
