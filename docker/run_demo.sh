#!/bin/bash
# Headless demo: upstream program on its test image, then the evaluation.
# OUT_DIR: where the AoLP images are written (default: a temporary directory)
# REPS:    runs per N in the Fig. 5 test (default 5)
set -u
CODE=/opt/PolaCalibration/Code
OUT_DIR=${OUT_DIR:-$(mktemp -d)}
fail=0

echo "[demo] 1/2 upstream program (unmodified), windows written as PNG in ${OUT_DIR}"
start=$(date +%s.%N)
HEADLESS_OUT="${OUT_DIR}" LD_PRELOAD="${CODE}/build/libheadless_highgui.so" \
    "${CODE}/build/polarimetric_calibration" || fail=1
echo "[demo] upstream program: $(echo "$(date +%s.%N) - ${start}" | bc) s"

echo "[demo] 2/2 evaluation on data/experiment_1 (8 mm lens)"
"${CODE}/build/evaluate" "${CODE}/data" experiment_1 /opt/PolaCalibration/docker/supp_fig3_8mm.csv "${REPS:-5}" || fail=1

if [ "${fail}" -eq 0 ]; then
    echo "[demo] RESULT: PASS"
else
    echo "[demo] RESULT: FAIL"
fi
exit "${fail}"
