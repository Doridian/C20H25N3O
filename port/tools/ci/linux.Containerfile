# The AppImage job's environment (.github/workflows/build.yml, "Install
# tools": keep the two the same), to try the job here (docs/PORT.md,
# "Packages"):
#   podman build -t c20h25n3o-ci-linux -f port/tools/ci/linux.Containerfile port/tools/ci
# Ubuntu 22.04 for its glibc: an AppImage needs the one it was built against
# or a newer one.  From MechaJudgeLA's (the same author: NOTICES.md).
FROM docker.io/library/ubuntu:26.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y cmake ninja-build pkg-config \
        libsdl2-dev libepoxy-dev libx11-dev git file python3 curl lsb-release wget software-properties-common gnupg
RUN curl -sSLfo /llvm.sh https://apt.llvm.org/llvm.sh && bash /llvm.sh 18
ENV PATH=/usr/lib/llvm-18/bin:$PATH
