#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the package from this checkout's last commit as an unprivileged user,
# as makepkg requires, and copies it to the path given. Run as root in a clean
# Arch container with the build dependencies installed.
set -eu
output=$1
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)

id builder >/dev/null 2>&1 || useradd -m builder
work=$(runuser -u builder -- mktemp -d)
cp "$here/PKGBUILD" "$here/logout-screen-plus.install" "$work/"
git -C "$repo" archive --format=tar --prefix=logout-screen-plus/ -o "$work/logout-screen-plus.tar" HEAD
chown -R builder: "$work"
(cd "$work" && runuser -u builder -- env HOME=/home/builder makepkg --noconfirm --nocheck)

# The package itself, not the debug symbols makepkg splits off.
cp "$work"/logout-screen-plus-[0-9]*.pkg.tar.zst "$output"
