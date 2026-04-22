#!/bin/bash
set -e
set -x
SCRIPT_DIR="$( cd ${BASH_SOURCE[0]%/*} ; echo $PWD )"
ROOT_DIR="$(cd "${SCRIPT_DIR}/../../" ; echo $PWD)"

BASE_TAG="diverfps_build_base:ubuntu2004"
FINAL_TAG="diverfps_build:ubuntu2004"

# Build base that we can use for other tools
DOCKER_BUILDKIT=1 docker build --platform linux/amd64 -t "${BASE_TAG}" - < "${SCRIPT_DIR}/diverfps_base_ubuntu.Dockerfile"

DOCKER_BUILD_FILE="${SCRIPT_DIR}/diverfps_build.Dockerfile"

BUILD_OPTS+=( \
  "--build-arg" \
  "BASE_IMAGE=${BASE_TAG}" \
)

if [ -n "${BUILD_CPU_SETS}" ]; then
  BUILD_OPTS+=( \
    "--cpuset-cpus" \
    "${BUILD_CPU_SETS}" \
  )
fi

DOCKER_BUILDKIT=1 docker build \
  -t "${FINAL_TAG}" \
  -f "${DOCKER_BUILD_FILE}" \
  --platform linux/amd64 \
  "${BUILD_OPTS[@]}" \
  "${ROOT_DIR}"

# Run tests. We do this separate from the build because
# we need SYS_PTRACE which we can't set via `docker build`.
# NOTE: SYS_PTRACE is required by LSan. We use it
# when using the asanified runtime.
# See: https://github.com/google/sanitizers/issues/764
docker run \
  --rm \
  --cap-add SYS_PTRACE \
  --platform linux/amd64 \
  "${FINAL_TAG}" \
  1 300 example.smt2 example
