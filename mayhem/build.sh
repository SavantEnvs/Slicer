#!/usr/bin/env bash
# mayhem/build.sh — builds Slicer's non-GUI MRML libraries (ITKFactoryRegistration, vtkTeem,
# vtkITK, vtkSegmentationCore, MRMLCore) via mayhem/CMakeLists.txt twice:
#   1) build-fuzz: sanitized + coverage-instrumented, with the libFuzzer harnesses and their
#      -standalone reproducers, copied to mayhem/bin/;
#   2) build-test: normal flags, with the known-answer oracle mayhem/test.sh runs.
# Dependencies: Debian's VTK/ITK/teem (apt, pinned via SOURCE_DATE_EPOCH) plus vtkAddon and
# Slicer's ITK NrrdImageIO, prebuilt by the Dockerfile under /opt/toolchains/deps.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
# Sanitized ITK/VTK template TUs need ~2-3 GB each; cap the default so a rebuild fits in a
# 12 GB container (the image build itself is not memory-capped).
_j=$(nproc); [ "$_j" -gt 4 ] && _j=4
: "${MAYHEM_JOBS:=$_j}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export CC CXX

M="$SRC/mayhem"
VTKADDON_DIR=/opt/toolchains/deps/vtkAddon-deed420b/vtkAddon/lib/cmake/vtkAddon
ITKIONRRD_SLICER_DIR=/opt/toolchains/deps/ITKIONRRD-slicer-1788875b

# Coverage instrumentation for the library code the harnesses reach (the engine itself
# is linked into the harness executables only).
COV=""
case "$LIB_FUZZING_ENGINE" in *fuzzer*) COV="-fsanitize=fuzzer-no-link" ;; esac
FLAGS="$SANITIZER_FLAGS $COV $DEBUG_FLAGS"

$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$M/standalone_main.o"

cmake -S "$M" -B "$M/build-fuzz" -G Ninja \
  -DCMAKE_BUILD_TYPE=None \
  -DCMAKE_C_FLAGS="-O1 $FLAGS" -DCMAKE_CXX_FLAGS="-O1 $FLAGS" \
  -DvtkAddon_DIR="$VTKADDON_DIR" -DITKIONRRD_SLICER_DIR="$ITKIONRRD_SLICER_DIR" \
  -DSLICER_FUZZ_HARNESSES=ON -DSLICER_ORACLE=OFF \
  -DFUZZ_LSAN_OFF="$M/lsan_off.cc" \
  -DFUZZ_ENGINE_FLAGS="$LIB_FUZZING_ENGINE" -DFUZZ_STANDALONE_OBJ="$M/standalone_main.o"
cmake --build "$M/build-fuzz" -j"$MAYHEM_JOBS"

mkdir -p "$M/bin"
for h in mrml_scene_fuzzer table_storage_fuzzer fcsv_storage_fuzzer color_table_fuzzer \
         segmentation_storage_fuzzer transform_storage_fuzzer transform_sequence_fuzzer \
         procedural_color_fuzzer; do
  cp -f "$M/build-fuzz/harnesses/$h" "$M/build-fuzz/harnesses/$h-standalone" "$M/bin/"
done

# Oracle build: normal flags, no sanitizers, no fuzzing instrumentation.
cmake -S "$M" -B "$M/build-test" -G Ninja \
  -DCMAKE_BUILD_TYPE=None \
  -DCMAKE_C_FLAGS="-O1 $COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="-O1 $COVERAGE_FLAGS" \
  -DvtkAddon_DIR="$VTKADDON_DIR" -DITKIONRRD_SLICER_DIR="$ITKIONRRD_SLICER_DIR" \
  -DSLICER_FUZZ_HARNESSES=OFF -DSLICER_ORACLE=ON
cmake --build "$M/build-test" -j"$MAYHEM_JOBS" --target mrml_oracle
cp -f "$M/build-test/mrml_oracle" "$M/bin/"
