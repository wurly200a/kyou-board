# phase07 Step 0 の調査用: QEMU の open_eth で DHCP と NTP が通るか、Wi-Fi と open_eth を入れたときのサイズ
#   PROBE_NTP_SERVER: NTP のサーバ(既定 pool.ntp.org。10.0.2.2 は QEMU から見たコンテナ)
#   PROBE_MINIMAL=1: ネットワークを使わない(サイズの比較の基準)
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(probe-net-qemu)
