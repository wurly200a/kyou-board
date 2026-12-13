# phase06 Step 0 の調査用: C++20 の std::chrono の暦が ESP-IDF の GCC で使えるか、実機(QEMU)で正しく計算できるか
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(probe-chrono)
