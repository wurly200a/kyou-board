# phase05 Step 0 の調査用: QEMU の UART0 から 1 行ずつ読めるか(ADR-0005 の UART 注入)
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(probe-uart-qemu)
