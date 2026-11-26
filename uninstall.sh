#!/bin/bash
# Remove the Galaxy Book4 Pro speaker modules and restore the stock kernel modules. Run with sudo.
set -uo pipefail
NAME=galaxybook4-speaker
VER=1.0
[ "$(id -u)" = 0 ] || { echo "sudo로 실행하세요: sudo $0"; exit 1; }
dkms remove -m $NAME -v $VER --all
rm -rf /usr/src/$NAME-$VER
rm -f /etc/modules-load.d/$NAME.conf /etc/modprobe.d/$NAME.conf
depmod -a
echo "제거 완료. 재부팅하면 원래 커널 모듈로 돌아갑니다."
