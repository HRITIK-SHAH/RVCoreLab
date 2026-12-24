#!/bin/sh
SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
cd "$SCRIPT_DIR/../platform/dts"

dtc -O dtb -o rv64_nommu_linux.dtb rv64_nommu_linux.dts
dtc -O dtb -o rv32_nommu_linux.dtb rv32_nommu_linux.dts
dtc -O dtb -o rv32_sv32_linux.dtb rv32_sv32_linux.dts
