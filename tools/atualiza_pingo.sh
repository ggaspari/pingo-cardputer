#!/bin/bash
# Copia de novo o motor e os pesos do repositório original para third_party/pingo. Uso: tools/atualiza_pingo.sh [ref]
set -e
cd "$(dirname "$0")/.."; T=third_party/pingo; S=$(mktemp -d); trap 'rm -rf "$S"' EXIT
git clone -q --depth 1 ${1:+--branch "$1"} https://github.com/SemFence/pingo-ptbr-edge.git "$S/p"; S2="$S/p"
for l in pt-br en; do
    rm -rf "${T:?}/$l"; mkdir -p "$T/$l/esp32"; cp -r "$S2/$l/esp32/c" "$T/$l/esp32/"
    cp -r "$S2/$l/"{c,common,weights,LICENSE,LICENSE-WEIGHTS.md,LICENSES,THIRD_PARTY.md} "$T/$l/"
done
cp "$S2/"{LICENSE.md,LICENSE-CODE.md,NOTICE,THIRD_PARTY.md,CITATION.cff} "$T/"; rm -rf "$T/LICENSES"; cp -r "$S2/LICENSES" "$T/"
c=$(git -C "$S2" rev-parse HEAD); sed -i "s/^commit [0-9a-f]* ([^)]*)/commit $c ($(git -C "$S2" log -1 --format=%cd --date=format:%d\/%m\/%Y))/" "$T/ORIGEM.md"
git status --short "$T"
