#!/usr/bin/env bash
set -euo pipefail

apt-get update
apt-get install -y --no-install-recommends build-essential cmake curl unzip tar ca-certificates "$@"

if [ ! -x "${DEVKITPRO}/portlibs/3ds/bin/arm-none-eabi-pkg-config" ]; then
    dkp-pacman -Sy --noconfirm 3ds-pkg-config
fi

mkdir -p /tmp/cia-tools
curl -sSL "https://github.com/jakcron/Project_CTR/archive/refs/tags/makerom-v0.19.0.tar.gz" -o /tmp/cia-tools/makerom.tar.gz
tar -xzf /tmp/cia-tools/makerom.tar.gz -C /tmp/cia-tools
make -C /tmp/cia-tools/Project_CTR-makerom-v0.19.0/makerom deps -j"$(nproc)"
make -C /tmp/cia-tools/Project_CTR-makerom-v0.19.0/makerom -j"$(nproc)"
install -m 0755 /tmp/cia-tools/Project_CTR-makerom-v0.19.0/makerom/bin/makerom /usr/local/bin/makerom

curl -sSL "https://github.com/carstene1ns/3ds-bannertool/releases/download/1.2.3/bannertool-1.2.3.tar.gz" -o /tmp/cia-tools/bannertool.tar.gz
tar -xzf /tmp/cia-tools/bannertool.tar.gz -C /tmp/cia-tools
cmake -S /tmp/cia-tools/bannertool-1.2.3 -B /tmp/cia-tools/bannertool-build -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/cia-tools/bannertool-build --parallel
install -m 0755 /tmp/cia-tools/bannertool-build/bannertool /usr/local/bin/bannertool
rm -rf /tmp/cia-tools
