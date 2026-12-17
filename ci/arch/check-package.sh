#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the package from this checkout's last commit as an unprivileged
# user, as makepkg requires, and checks it: it installs, its hooks record a
# verdict the launcher can read, its helper chooses the screen for an
# ordinary account, namcap finds nothing beyond namcap-accepted, it holds
# exactly the files in expected-files, and removing it leaves nothing
# behind. Run as root in a clean Arch container with the build
# dependencies installed.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)

id builder >/dev/null 2>&1 || useradd -m builder
work=$(runuser -u builder -- mktemp -d)
cp "$here/PKGBUILD" "$here/logout-screen-plus.install" "$work/"
git -C "$repo" archive --format=tar --prefix=logout-screen-plus/ -o "$work/logout-screen-plus.tar" HEAD
chown -R builder: "$work"
(cd "$work" && runuser -u builder -- env HOME=/home/builder makepkg --noconfirm --nocheck)

# The package itself, not the debug symbols makepkg splits off.
package=$(ls "$work"/logout-screen-plus-[0-9]*.pkg.tar.zst)

pacman -Qlpq "$package" | LC_ALL=C sort | diff -u "$here/expected-files" -

pacman -U --noconfirm "$package"
verdict=/var/lib/logout-screen-plus/verdict
test "$(stat -c %a /var/lib/logout-screen-plus)" = 755
test "$(stat -c %a "$verdict")" = 644
grep -qxF 'result=pass' "$verdict"
# The verdict is about the greeter Plasma starts, as the launcher reads it.
greeter=$(sed -n 's/^Exec=[[:space:]]*\([^[:space:]]*\).*/\1/p' /usr/share/dbus-1/services/org.kde.LogoutPrompt.service | head -n 1)
sha256=$(sha256sum "$greeter")
version=$(pacman -Q logout-screen-plus)
version=${version#* }
grep -qxF "greeter=$greeter" "$verdict"
grep -qxF "greeter_sha256=${sha256%% *}" "$verdict"
grep -qxF "version=${version%-*}" "$verdict"
# Without Plasma's service file, the launcher would still find the greeter.
folders=$(sed -n "s/^lsp_greeter_folders='\(.*\)'\$/\1/p" /usr/lib/logout-screen-plus/greeter)
case " $folders " in
*" ${greeter%/*} "*) ;;
*)
    echo "the launcher's greeter folders ($folders) miss ${greeter%/*}"
    exit 1
    ;;
esac
# The installed helper says yes for an ordinary account, in the
# XDG_DATA_DIRS environment.d gives a session.
data_dirs=$(runuser -u builder -- env -i HOME=/home/builder /usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator | sed -n 's/^XDG_DATA_DIRS=//p')
choice=$(runuser -u builder -- env -i HOME=/home/builder XDG_DATA_DIRS="$data_dirs" /usr/lib/logout-screen-plus/choose)
if [ "$choice" != "$(printf '%s\nuse' "$greeter")" ]; then
    echo "the helper, with XDG_DATA_DIRS=$data_dirs, answered:"
    echo "$choice"
    exit 1
fi

# Installed, so namcap finds the package's own library.
findings=$(namcap "$work/PKGBUILD" "$package" | grep -vxF -f "$here/namcap-accepted" || true)
if [ -n "$findings" ]; then
    echo "namcap:"
    echo "$findings"
    exit 1
fi

pacman -R --noconfirm logout-screen-plus
test ! -e /var/lib/logout-screen-plus
test ! -e /usr/lib/logout-screen-plus

echo "package checked: $(basename "$package")"
