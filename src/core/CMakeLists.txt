# core: ハードウェアに依存しない C++ のロジック。
#   - ESP-IDF からはコンポーネントとして(src/firmware/ の EXTRA_COMPONENT_DIRS)
#   - ホストからは普通の CMake ライブラリとして(src/host/ の add_subdirectory)
set(KYOU_CORE_SRCS
  src/app.cpp
  src/clock.cpp
  src/area_table.cpp
  src/collection.cpp
  src/collection_parse.cpp
  src/dns_reply.cpp
  src/feature_settings.cpp
  src/garbage.cpp
  src/garbage_page.cpp
  src/garbage_settings.cpp
  src/hello.cpp
  src/info_board.cpp
  src/input.cpp
  src/login.cpp
  src/meals.cpp
  src/meals_board.cpp
  src/notice.cpp
  src/page.cpp
  src/reminder.cpp
  src/reset_hold.cpp
  src/settings_file.cpp
  src/settings_page.cpp
  src/setup_screens.cpp
  src/saved_state.cpp
  src/weather.cpp
  src/weather_board.cpp
  src/wifi_page.cpp
  src/wifi_setup.cpp
)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${KYOU_CORE_SRCS} INCLUDE_DIRS include PRIV_REQUIRES json)
else()
  add_library(kyou_core STATIC ${KYOU_CORE_SRCS})
  target_include_directories(kyou_core PUBLIC include)
  target_compile_features(kyou_core PUBLIC cxx_std_20)
  # JSON(cJSON): ファームウェアと同じ、ESP-IDF に入っているソースを使う(ビルダーのコンテナの IDF_PATH。phase11b)
  set(_cjson "$ENV{IDF_PATH}/components/json/cJSON")
  if(NOT EXISTS "${_cjson}/cJSON.c")
    message(FATAL_ERROR "cJSON がない(${_cjson})。ビルダーのコンテナの中でビルドする(scripts/run.sh)")
  endif()
  enable_language(C)
  add_library(kyou_cjson STATIC "${_cjson}/cJSON.c")
  target_include_directories(kyou_cjson PUBLIC "${_cjson}")
  target_link_libraries(kyou_core PRIVATE kyou_cjson)
endif()
