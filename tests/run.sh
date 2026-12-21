#!/bin/bash
# Runs inside the container (see docker/test.ps1): builds the component against
# the ESPHome stubs and runs the host tests. /src is the read-only checkout.
set -euo pipefail
rm -rf /work && mkdir -p /work/include && cp -a /src/components /src/tests /work/
cd /work
for h in core/component core/defines core/log core/helpers components/uart/uart \
         components/sensor/sensor components/text_sensor/text_sensor components/binary_sensor/binary_sensor; do
  mkdir -p "include/esphome/$(dirname "$h")"
  echo '#include "esphome_stub.h"' > "include/esphome/$h.h"
done
g++ -std=gnu++20 -g -Wall -fsanitize=address,undefined -fno-sanitize-recover=undefined \
  -Iinclude -Itests/stubs -Icomponents \
  tests/test_pytes_e_box.cpp components/pytes_e_box/*.cpp components/pytes_e_box/sensor/*.cpp \
  components/pytes_e_box/text_sensor/*.cpp -o run_tests
./run_tests
