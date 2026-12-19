#!/bin/sh
# SPDX-FileCopyrightText: 2026 GateIron, LLC
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the package from this checkout's last commit as an unprivileged
# user, as makepkg requires, and checks it: it installs, its hooks record a
# verdict the launcher can read, its helper chooses the screen for an
# ordinary account, namcap finds nothing beyond namcap-accepted, it holds
# exactly the files in expected-files, and removing it gives Ctrl+Alt+Del
# back to Plasma's screen at once and leaves nothing behind. Run as root in
# a clean Arch container with the build dependencies installed. Given a
# path, it copies the checked package there.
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

# Ctrl+Alt+Del on a session bus already running, as a person's is: this
# screen while the package is installed, and Plasma's straight after it is
# removed, with no new session. The bus here is dbus-daemon, which re-reads
# its service folders when one changes; Arch sessions run dbus-broker, which
# needs systemd to start services and so cannot run here, and was seen to do
# the same on a desktop. As in realgreetertest, method calls reach the bus
# and the greeter only, so the greeter starts nothing else (the desktop
# portal mounted a FUSE filesystem in the runtime folder).
runtime=$(runuser -u builder -- mktemp -d)
printf '%s\n' '<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN" "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">' \
    '<busconfig><type>session</type><listen>unix:tmpdir=/tmp</listen><standard_session_servicedirs/>' \
    '<policy context="default"><allow own="*"/><allow send_destination="*"/><allow receive_sender="*"/>' \
    '<deny send_type="method_call"/>' \
    '<allow send_type="method_call" send_destination="org.freedesktop.DBus"/>' \
    '<allow send_type="method_call" send_destination="org.kde.LogoutPrompt"/></policy></busconfig>' \
    >"$runtime/bus.conf"
# Not --fork, which sends the bus's output, and the greeter's with it, to
# /dev/null. setpriv, not runuser, so that $! is the bus itself.
env -i PATH="$PATH" LANG=C.UTF-8 HOME=/home/builder XDG_RUNTIME_DIR="$runtime" \
    XDG_DATA_DIRS="$data_dirs" QT_QPA_PLATFORM=offscreen \
    setpriv --reuid=builder --regid=builder --init-groups \
    dbus-daemon --config-file="$runtime/bus.conf" --nofork --print-address=1 \
    >"$runtime/address" 2>"$runtime/bus.log" &
bus_pid=$!
# Whatever fails from here, no bus or greeter is left running.
trap 'kill "$bus_pid" 2>/dev/null || true; pkill -KILL -u builder -f ksmserver-logout-greeter || true' EXIT
tries=0
until [ -s "$runtime/address" ] || [ "$tries" -ge 100 ]; do
    tries=$((tries + 1))
    sleep 0.1
done
address=$(head -n 1 "$runtime/address")

# Opens the logout screen on that bus and says whose it was: Plasma's
# greeter either way, with this screen's shell package set when the
# launcher started it.
shown() {
    runuser -u builder -- dbus-send --bus="$address" --print-reply --reply-timeout=30000 \
        --dest=org.kde.LogoutPrompt /LogoutPrompt org.kde.LogoutPrompt.promptAll >/dev/null || return 1
    pid=$(runuser -u builder -- dbus-send --bus="$address" --print-reply --dest=org.freedesktop.DBus / \
        org.freedesktop.DBus.GetConnectionUnixProcessID string:org.kde.LogoutPrompt | sed -n 's/.*uint32 //p')
    [ -n "$pid" ] || return 1
    # As the account the greeter runs as: root in a container may not have
    # the capability to read another account's processes.
    exe=$(runuser -u builder -- readlink "/proc/$pid/exe")
    if [ "$exe" != "$greeter" ]; then
        echo "$exe"
    elif runuser -u builder -- cat "/proc/$pid/environ" | tr '\0' '\n' | grep -qxF PLASMA_DEFAULT_SHELL=com.gateiron.logoutscreenplus; then
        echo ours
    else
        echo plasmas
    fi
    kill "$pid"
    tries=0
    while kill -0 "$pid" 2>/dev/null && [ "$tries" -lt 70 ]; do
        if [ "$tries" -eq 50 ]; then
            kill -KILL "$pid"
        fi
        tries=$((tries + 1))
        sleep 0.1
    done
}
echo "Opening the logout screen with the package installed..."
before=$(shown) || before=no
echo "...$before"

pacman -R --noconfirm logout-screen-plus
echo "Opening the logout screen with the package removed..."
# Given a moment to notice, should it need one.
tries=0
until after=$(shown) || [ "$tries" -ge 10 ]; do
    tries=$((tries + 1))
    sleep 0.5
done
echo "...${after:-no screen}"
if [ "$before" != ours ] || [ "$after" != plasmas ]; then
    echo "Ctrl+Alt+Del showed: installed, ${before} (expected ours); removed, ${after:-no screen} (expected plasmas). The bus said:"
    cat "$runtime/bus.log"
    exit 1
fi
test ! -e /var/lib/logout-screen-plus
test ! -e /usr/lib/logout-screen-plus

echo "package checked: $(basename "$package")"
if [ $# -gt 0 ]; then
    cp "$package" "$1"
fi
