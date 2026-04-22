#!/bin/bash
# This script builds DIVERFPS
set -x
set -e
set -o pipefail
: ${LLVM_BUILD_DIR?"LLVM_BUILD_DIR must be specified"}
: ${Z3_BUILD_DIR?"Z3_BUILD_DIR must be specified"}

# Setup source dir
SCRIPT_DIR=$(dirname "$(readlink -f "$0")")
DIVERFPS_ROOT_DIR=$(realpath "${SCRIPT_DIR}/../..")
DIVERFPS_SRC_DIR="${DIVERFPS_SRC_DIR:-${DIVERFPS_ROOT_DIR}}"
DIVERFPS_BUILD_DIR="${DIVERFPS_BUILD_DIR:-${DIVERFPS_ROOT_DIR}/build}"

# Set values if not already set externally
DIVERFPS_BUILD_TYPE="${DIVERFPS_BUILD_TYPE:-Release}"
DIVERFPS_CMAKE_GENERATOR="${DIVERFPS_CMAKE_GENERATOR:-Ninja}"
DIVERFPS_ENABLE_ASSERTIONS="${DIVERFPS_ENABLE_ASSERTIONS:-ON}"

# Setup build dir
mkdir -p "${DIVERFPS_BUILD_DIR}"
cd "${DIVERFPS_BUILD_DIR}"

# Configure
cmake \
  -G "${DIVERFPS_CMAKE_GENERATOR}" \
  -DCMAKE_BUILD_TYPE=${DIVERFPS_BUILD_TYPE} \
  -DLLVM_DIR=${LLVM_BUILD_DIR}/lib/cmake/llvm \
  -DZ3_DIR=${Z3_BUILD_DIR} \
  -DENABLE_DIVERFPS_ASSERTS=${DIVERFPS_ENABLE_ASSERTIONS} \
  "${DIVERFPS_SRC_DIR}"

# Build
if [ "${DIVERFPS_CMAKE_GENERATOR}" = "Ninja" ]; then
  ninja
else
  make -j$(nproc)
fi
