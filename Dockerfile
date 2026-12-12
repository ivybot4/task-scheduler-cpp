# Build for x86-64 on every host:
#   docker build --platform linux/amd64 -t task-scheduler-env:1 .
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        cmake \
        ninja-build \
        git \
        libgtest-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
