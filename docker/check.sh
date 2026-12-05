#!/bin/bash
# Runs inside the container. /src is the read-only checkout, work happens on a copy.
set -euo pipefail
rm -rf /work && mkdir -p /work && cp -a /src/components /src/examples /work/
cd /work/examples
# Variant of the LV1 config that uses the default E-Box driver.
sed 's/type: pytes_lv1/type: pytes_e_box/; s/name: pytes-lv1-monitor/name: pytes-ebox-monitor/' pytes_lv1.yaml > ebox_check.yaml
export ESPHOME_DATA_DIR=/cache/data PLATFORMIO_CORE_DIR=/cache/pio
rc=0
for f in ${@:-ebox_check.yaml pytes_lv1.yaml pylontech.yaml example-driver.yaml}; do
  echo "=== compile $f ==="
  esphome compile "$f" || rc=1
done
exit $rc
