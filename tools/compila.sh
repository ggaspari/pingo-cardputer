#!/bin/bash
# tools/compila.sh        firmware do Cardputer (original e ADV) em dist/pingo-cardputer.bin, para gravar em 0x0
# tools/compila.sh emu    variante para o QEMU em build-emu/ (veja tools/testa_qemu.py)
# Precisa do ESP-IDF 5.5: IDF_PATH, ou ~/esp/esp-idf
set -e
cd "$(dirname "$0")/.."
. "${IDF_PATH:-$HOME/esp/esp-idf}/export.sh" > /dev/null 2>&1
if [ "$1" = emu ]; then
    idf.py -B build-emu -D SDKCONFIG=build-emu/sdkconfig -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.emu" -D PINGO_EMULADOR=1 build
    (cd build-emu && esptool.py --chip esp32s3 merge_bin -o flash.bin --fill-flash-size 8MB @flash_args)
else
    idf.py -B build -D SDKCONFIG=build/sdkconfig build
    mkdir -p dist
    (cd build && esptool.py --chip esp32s3 merge_bin -o ../dist/pingo-cardputer.bin @flash_args)
    ls -l dist
fi
