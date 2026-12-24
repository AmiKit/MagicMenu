#!/bin/sh
# Runs a tool of the AmigaOS 3 cross-compiler GCC 16.2.1b (AmigaDev amiga16.2-gf7cd37bc2, libnix) in its Docker image:
#   sh tools/gcc16.sh m68k-amigaos-gcc -c ...      (the Makefile does this)
# The image is pinned by digest, because tags move.
# The repository is mounted at its own path and the working directory kept, so relative and absolute paths
# work; $TOOLCHAIN (the MUI SDK, which the image lacks) is mounted read-only the same way.
# sudo -n: docker needs root, and no password is asked.
R=$(cd "$(dirname "$0")/.." && pwd)
T=${TOOLCHAIN:-$HOME/amiga-toolchain}
# docker -v would create a missing directory, owned by root
[ -d "$T" ] || { echo "gcc16.sh: no toolchain directory $T" >&2; exit 1; }
exec sudo -n docker run --rm -u "$(id -u):$(id -g)" -v "$R":"$R" -v "$T":"$T":ro -w "$PWD" \
	amigadev/crosstools@sha256:bb1009774fb702deb6cb599335aa16f6322b3b8b2d19735cf495baa911643d5b "$@"
