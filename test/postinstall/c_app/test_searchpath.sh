#!/bin/sh
. ../common.sh

PROGRAM_SEARCHPATH="$(./c_app -s)"
EXPECTED_SEARCHPATH="$(pkg-config proj --variable=datadir)"

echo "PROGRAM_SEARCHPATH = $PROGRAM_SEARCHPATH"
echo "EXPECTED_SEARCHPATH = $EXPECTED_SEARCHPATH"
test_searchpath "${PROGRAM_SEARCHPATH}" "${EXPECTED_SEARCHPATH}"
