#!/bin/bash
# setup_cross.sh: the compilers and emulators for the tests of trek/ on other processors (Ubuntu or WSL, no root needed):
#   i686 (32 bits, little-endian), powerpc (32, big), s390x (64, big); x86-64 uses the computer's own compiler.
# The packages of Ubuntu's archive are unpacked into $TREK_CROSS (default ~/trek_build/cross); nothing is installed on the system.
set -e
CROSS=${TREK_CROSS:-$HOME/trek_build/cross}
APT=$CROSS.apt
mkdir -p "$CROSS" "$APT/lists/partial" "$APT/cache/archives/partial" "$APT/debs"
OPTIONS="-o Dir::State::lists=$APT/lists -o Dir::Cache=$APT/cache -o Debug::NoLocking=1"
cd "$APT/debs"
apt-get $OPTIONS update > /dev/null
apt-get $OPTIONS install --print-uris -y --no-install-recommends \
    g++-powerpc-linux-gnu g++-s390x-linux-gnu g++-i686-linux-gnu qemu-user-static 2>/dev/null | grep "^'" | cut -d"'" -f2 > uris.txt
[ -s uris.txt ] || { echo "nothing to fetch: the packages are installed already"; exit 0; }
xargs -P 8 -n 6 wget -q -nc < uris.txt
for package in *.deb; do dpkg -x "$package" "$CROSS"; done
echo "$(ls *.deb | wc -l) packages unpacked into $CROSS"
