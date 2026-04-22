ARG UBUNTU_VERSION=20.04
FROM ubuntu:${UBUNTU_VERSION}

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && \
    apt-get -y --no-install-recommends install \
        binutils \
        cmake \
        curl \
        ca-certificates \
        gcc-multilib \
        git \
        g++-multilib \
        libgmp-dev \
        libgomp1 \
        libomp5 \
        libomp-dev \
        make \
        ninja-build \
        python3 \
        python3-setuptools \
        ccache && \
    apt-get clean && \
    ln -s /usr/bin/python3 /usr/bin/python

ENV CCACHE_DIR=/home/user/.ccache
RUN mkdir -p $CCACHE_DIR
