#!/bin/bash
# Downloads and unpacks the Android build toolchain into this folder.
# Each download is pinned by SHA-256. The values were taken from the files after they matched the SHA-1s that Google's repository manifest and Maven
# Central publish (build-tools 00e13013..., platform 1f2e9478..., openxr bb72fea1..., ndk 2970926d...).
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p dl sdk/build-tools sdk/platforms
B=https://dl.google.com/android/repository

get() { # url sha256 file
  if [ -f "dl/$3" ] && [ "$(shasum -a 256 "dl/$3" | cut -d' ' -f1)" = "$2" ]; then echo "have $3"; return; fi
  curl -L --fail -C - -o "dl/$3" "$1"
  [ "$(shasum -a 256 "dl/$3" | cut -d' ' -f1)" = "$2" ] || { echo "CHECKSUM MISMATCH $3"; exit 1; }
}

unzip_top() { # zip dest_dir  (zip has one top-level dir; move it to dest_dir)
  [ -d "$2" ] && return
  local t; t=$(mktemp -d ./tmp.XXXXXX)
  unzip -q "$1" -d "$t"
  mv "$t"/* "$2"
  rmdir "$t"
}

get $B/build-tools_r34-macosx.zip 76bf668fe037b1a69197e298ddae5633d4d7f0f41af7ed17e537c80c1ed8a6f3 build-tools_r34-macosx.zip
get $B/platform-34-ext7_r03.zip 16fdb74c55e59ae3ef52def135aec713508467bd56d7dabcd8c9be31fa8b20f3 platform-34-ext7_r03.zip
get https://repo1.maven.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.63/openxr_loader_for_android-1.1.63.aar \
    622419d2f6741c3443a3beb4779af0764318edd01830de967f24c741ebcded73 openxr_loader_for_android-1.1.63.aar
get $B/android-ndk-r27d-darwin.zip e69092f9d2bfa5d1199039980a14eb91c03cc971ab5c6968fc08a8e6b84e7bb7 android-ndk-r27d-darwin.zip

unzip_top dl/build-tools_r34-macosx.zip sdk/build-tools/34.0.0
unzip_top dl/platform-34-ext7_r03.zip sdk/platforms/android-34
unzip_top dl/android-ndk-r27d-darwin.zip ndk
if [ ! -d openxr ]; then
  mkdir openxr && unzip -q dl/openxr_loader_for_android-1.1.63.aar -d openxr
fi
echo DONE
