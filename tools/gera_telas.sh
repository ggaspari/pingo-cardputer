#!/bin/bash
# Refaz as telas do README (docs/telas) com o código de desenho do firmware. Precisa de gcc e Pillow.
set -e
cd "$(dirname "$0")/.."; tests/roda.sh; mkdir -p docs/telas
python3 -c "
from PIL import Image
for o, d in (('2-digitando','digitando'), ('3-falando','falando'), ('6-ingles','ingles'), ('4-ajuda','ajuda'),
             ('10-digitando-ingles','ingles-digitando'), ('7-ajuda-ingles','ingles-ajuda')):
    Image.open(f'tests/out/{o}.png').resize((720, 405), Image.NEAREST).save(f'docs/telas/{d}.png', optimize=True)"
