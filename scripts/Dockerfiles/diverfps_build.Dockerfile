ARG BASE_IMAGE
FROM ${BASE_IMAGE} AS builder

# Install lit
RUN apt-get update && apt-get install -y python3-pip && \
  pip install lit==0.5.0

ENV \
  DIVERFPS_ROOT=/DiverFPS
# Make directory for DiverFPS source tree
COPY ../.. "${DIVERFPS_ROOT}"

RUN ln -s /usr/bin/ccache /usr/local/bin/gcc && \
  ln -s /usr/bin/ccache /usr/local/bin/g++ && \
  ln -s /usr/bin/ccache /usr/local/bin/cc && \
  ln -s /usr/bin/ccache /usr/local/bin/c++

# Build Z3
ENV \
  Z3_SRC_DIR=/root/z3/src \
  Z3_BUILD_DIR=/root/z3/build \
  Z3_STATIC_BUILD=1
RUN ${DIVERFPS_ROOT}/scripts/dist/build_z3.sh

# Download LLVM
ENV \
  LLVM_BUILD_DIR=/root/llvm
RUN ${DIVERFPS_ROOT}/scripts/dist/download_llvm.sh

# Build DiverFPS
RUN ${DIVERFPS_ROOT}/scripts/dist/build_diverfps.sh

FROM ubuntu:20.04 AS releaser
# Install dependences
RUN apt-get update && \
    apt-get install -y python3 python3-pip zip parallel fdupes sqlite3 file && \
    apt-get clean
RUN pip3 install --no-cache-dir \
    filelock==3.2.1 PyYAML==5.3.1 lit==0.5.0

# Copy LLVM
COPY --from=builder /root/llvm /root/llvm
# Copy build files
COPY --from=builder /DiverFPS/build/bin /DiverFPS/build/bin
COPY --from=builder /DiverFPS/build/runtime /DiverFPS/build/runtime
COPY --from=builder /DiverFPS/benchmarks /DiverFPS/benchmarks
COPY --from=builder /DiverFPS/conf /DiverFPS/conf
COPY --from=builder /DiverFPS/example.smt2 /DiverFPS/run.sh /DiverFPS/
WORKDIR /DiverFPS
ENTRYPOINT [ "/DiverFPS/run.sh" ]
