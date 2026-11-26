#!/bin/bash
# Install the Galaxy Book4 Pro speaker modules with DKMS. Run with sudo.
set -euo pipefail
NAME=galaxybook4-speaker
VER=1.0
HERE="$(cd "$(dirname "$0")" && pwd)"
[ "$(id -u)" = 0 ] || { echo "sudo로 실행하세요: sudo $0"; exit 1; }

if dkms status -m $NAME -v $VER 2>/dev/null | grep -q .; then
    dkms remove -m $NAME -v $VER --all || true
fi
rm -rf /usr/src/$NAME-$VER
cp -r "$HERE/src" /usr/src/$NAME-$VER
dkms add -m $NAME -v $VER
dkms build -m $NAME -v $VER
dkms install -m $NAME -v $VER

# Load the helper on every boot, after serial-multi-instantiate is available.
echo "max98390-smi-shim" > /etc/modules-load.d/$NAME.conf
cat > /etc/modprobe.d/$NAME.conf <<'CONF'
# Hand the MAX98390 ACPI node to serial-multi-instantiate before the amp driver binds.
softdep snd-hda-scodec-max98390-i2c pre: max98390-smi-shim
CONF
depmod -a
echo "설치 완료. 재부팅하세요."
