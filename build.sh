#!/bin/sh
# Builds matrx3-<keymap>.uf2, for example: build.sh azerty (vial by default).
# Needs a vial-qmk checkout, see README.md.
set -e
here=$(cd "$(dirname "$0")" && pwd)
keymap=${1:-vial}
[ $# -eq 0 ] || shift
qmk=${VIAL_QMK:-$HOME/dev/keyboards/vial-qmk}
ln -sfn "$here/matrx3" "$qmk/keyboards/matrx3"
cd "$qmk"
PATH=/opt/homebrew/opt/arm-none-eabi-gcc@8/bin:$PATH make "matrx3:$keymap" "$@"
cp "matrx3_$keymap.uf2" "$here/matrx3-$keymap.uf2"
