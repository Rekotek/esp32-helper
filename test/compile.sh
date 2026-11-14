#!/bin/sh
# Compiles every sketch in docs/snippets for ESP32-S3 SuperMini.
# Needs arduino-cli with core esp32:esp32@3.3.12 and the course libraries (see .github/workflows/sketches.yml).
set -u
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=4M,PSRAM=enabled"
fail=0
for dir in docs/snippets/*/; do
  name=$(basename "$dir")
  if arduino-cli compile --fqbn "$FQBN" --warnings default --build-path "build/$name" "$dir" > "build-$name.log" 2>&1; then
    echo "ok    $name"
    rm -f "build-$name.log"
  else
    echo "FAIL  $name"
    sed -n '1,40p' "build-$name.log"
    fail=1
  fi
done
exit $fail
