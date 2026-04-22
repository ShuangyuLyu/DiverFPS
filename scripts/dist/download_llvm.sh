#!/bin/bash

# This script downloads LLVM
set -x
set -e
set -o pipefail
: ${LLVM_BUILD_DIR?"LLVM_BUILD_DIR must be specified"}

# Set values if not already set externally
TMP_DIR="${TMP_DIR:-/tmp}"
LLVM_TAR_NAME="${LLVM_TAR_NAME:-clang+llvm-6.0.1-x86_64-linux-gnu-ubuntu-16.04}"
LLVM_TAR_URL="${LLVM_TAR_URL:-https://releases.llvm.org/6.0.1/${LLVM_TAR_NAME}.tar.xz}"

if [ -e ${LLVM_BUILD_DIR} ]; then
  echo "LLVM build dir ${LLVM_BUILD_DIR} already exists, not downloading LLVM"
  exit 0
fi

cd ${TMP_DIR}
curl -sLO ${LLVM_TAR_URL}
tar xf ${LLVM_TAR_NAME}.tar.xz
mv ${LLVM_TAR_NAME} ${LLVM_BUILD_DIR}
rm -f ${LLVM_TAR_NAME}.tar.xz
