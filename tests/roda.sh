#!/bin/bash
# Testes de PC (gcc). As telas ficam em tests/out/*.png se houver Pillow.
set -e
cd "$(dirname "$0")"; mkdir -p out
gcc -std=gnu11 -Wall -Wextra -Wno-comment -Wno-missing-field-initializers -g -fsanitize=address,undefined -I../main -o out/test_app test_app.c ../main/{app,teclas,tela}.c
out/test_app out
python3 -c "
import glob,os
from PIL import Image
for f in glob.glob('out/*.ppm'): Image.open(f).save(f[:-3]+'png'); os.remove(f)" 2>/dev/null || true
