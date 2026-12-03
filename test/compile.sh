#!/bin/sh
# Compiles every sketch in docs/snippets for ESP32-S3 SuperMini.
# Needs arduino-cli with core esp32:esp32@3.3.12 and the course libraries (see .github/workflows/sketches.yml).
set -u
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=4M,PSRAM=enabled"
# CAM N16R8 board (module 14): 16MB flash, octal PSRAM, 3MB app partition
FQBN_CAM="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
fail=0
for dir in docs/snippets/*/; do
  name=$(basename "$dir")
  fqbn=$FQBN
  case $name in
    lesson32_*|lesson33_motion|lesson33_alarm|lesson33_key) fqbn=$FQBN_CAM ;;
  esac
  if arduino-cli compile --fqbn "$fqbn" --warnings default --build-path "build/$name" "$dir" > "build-$name.log" 2>&1; then
    echo "ok    $name"
    rm -f "build-$name.log"
  else
    echo "FAIL  $name"
    sed -n '1,40p' "build-$name.log"
    fail=1
  fi
done
exit $fail
