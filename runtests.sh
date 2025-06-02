#!/bin/bash

SRC_DIR=~/groupproject/armv8_46/src
EMULATE_SRC=$SRC_DIR/emulate
DEST_DIR=~/Documents/armv8_testsuite/solution
TESTSUITE_DIR=~/Documents/armv8_testsuite

cd "$SRC_DIR" || exit 1
make clean
make
mv -f "$EMULATE_SRC" "$DEST_DIR/"
cd "$TESTSUITE_DIR" || exit 1
make server

