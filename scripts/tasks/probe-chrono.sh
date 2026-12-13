#!/usr/bin/env bash
# desc: C++20 の std::chrono の暦がホストの g++ と ESP-IDF の GCC で使えるか、同じ答えになるかを確かめる(phase06 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
out=captures/probe-chrono; mkdir -p "$out"; rm -f "$out"/*
in_builder '
set -e
src=scripts/probe/chrono/main; b=$PWD/build/probe/chrono; c=$PWD/'"$out"'
mkdir -p $b
echo "--- ESP-IDF default C++ std"
grep -rhoE "gnu\+\+[0-9a-z]+" $IDF_PATH/tools/cmake/build.cmake | sort -u
echo "--- host g++ -std=c++17 (expect failure)"
g++ -std=c++17 -c $src/calendar.cpp -o $b/c17.o 2>&1 | head -3 || true
echo "--- host g++ -std=c++20"
g++ -std=c++20 -Wall -Wextra -O2 $src/main.cpp $src/calendar.cpp -o $b/host
$b/host >$c/host.txt; grep -m1 "probe:" $c/host.txt
echo "--- firmware (idf.py build) and QEMU"
s=$(date +%s)
idf.py -C scripts/probe/chrono -B $b/fw -D SDKCONFIG=$b/fw/sdkconfig build >$c/build.log 2>&1 || { tail -30 $c/build.log; exit 1; }
echo "build: $(( $(date +%s) - s ))s"
xtensa-esp32-elf-size $b/fw/esp-idf/main/CMakeFiles/__idf_main.dir/calendar.cpp.obj
cd $b/fw && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null
( sleep 15 ) | timeout 30 qemu-system-xtensa -machine esp32 -display none -drive file=qemu_flash.bin,if=mtd,format=raw -serial mon:stdio >$c/qemu.log 2>&1 || true
grep "probe:" $c/qemu.log | tr -d "\r" >$c/qemu.txt || true
grep -m1 "probe:" $c/qemu.txt || echo "(no probe lines)"
echo "--- host vs QEMU (except the info line)"
if diff <(grep -v __cplusplus $c/host.txt) <(grep -v __cplusplus $c/qemu.txt); then echo "same"; else echo "DIFFERENT"; fi
echo "--- results"
cat $c/host.txt
'

echo "--- existing host code with C++20 (copy under build/probe/cxx20, the repo is not changed)"
in_host_builder '
set -e
d=build/probe/cxx20; rm -rf $d; mkdir -p $d; cp -r src VERSION $d/
sed -i "s/CMAKE_CXX_STANDARD 17/CMAKE_CXX_STANDARD 20/" $d/src/host/CMakeLists.txt
sed -i "s/cxx_std_17/cxx_std_20/" $d/src/core/CMakeLists.txt $d/src/ui/CMakeLists.txt 2>/dev/null || true
grep -rn "CXX_STANDARD\|cxx_std" $d/src/host/CMakeLists.txt $d/src/core/CMakeLists.txt $d/src/ui/CMakeLists.txt
cmake -S $d/src/host -B $d/build -G Ninja -DCMAKE_BUILD_TYPE=Debug >$d/configure.log 2>&1
cmake --build $d/build >$d/build.log 2>&1 || { tail -30 $d/build.log; exit 1; }
echo "warnings: $(grep -c "warning:" $d/build.log || true)"
ctest --test-dir $d/build 2>&1 | tail -3
'
