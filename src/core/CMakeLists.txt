# core: ハードウェアに依存しない C++ のロジック。
#   - ESP-IDF からはコンポーネントとして(src/firmware/ の EXTRA_COMPONENT_DIRS)
#   - ホストからは普通の CMake ライブラリとして(src/host/ の add_subdirectory)
set(KYOU_CORE_SRCS
  src/app.cpp
  src/clock.cpp
  src/collection.cpp
  src/collection_parse.cpp
  src/garbage.cpp
  src/hello.cpp
  src/input.cpp
  src/notice.cpp
  src/page.cpp
  src/reminder.cpp
  src/saved_state.cpp
)

if(ESP_PLATFORM)
  idf_component_register(SRCS ${KYOU_CORE_SRCS} INCLUDE_DIRS include)
else()
  add_library(kyou_core STATIC ${KYOU_CORE_SRCS})
  target_include_directories(kyou_core PUBLIC include)
  target_compile_features(kyou_core PUBLIC cxx_std_20)
endif()
