#!/bin/sh
#
#  Build and test fcode-utils in a Debian container for another
#  architecture, e.g. to catch endianness or word-size bugs:
#
#      testsuite/docker-test.sh linux/s390x      # 64-bit big-endian
#      testsuite/docker-test.sh linux/386        # 32-bit little-endian
#
#  Foreign architectures need qemu-user binfmt support (Docker Desktop has
#  it built in; elsewhere see https://github.com/tonistiigi/binfmt).
#  The source tree is copied, so the build does not touch your checkout.

set -e

if [ $# -lt 1 ]; then
	echo "usage: $0 PLATFORM [IMAGE]" >&2
	exit 1
fi
PLATFORM=$1
IMAGE=${2:-debian:trixie-slim}
TOPDIR=$(cd "$(dirname "$0")/.." && pwd)

# The tests must not run as root (they depend on unreadable files).
exec docker run --rm --platform "$PLATFORM" -v "$TOPDIR:/src:ro" "$IMAGE" sh -ec '
	apt-get update -qq
	apt-get install -y -qq --no-install-recommends gcc libc6-dev make >/dev/null
	useradd -m tester
	cp -R /src /home/tester/src
	chown -R tester /home/tester/src
	su tester -c "cd ~/src && make clean >/dev/null && make && make check"
'
